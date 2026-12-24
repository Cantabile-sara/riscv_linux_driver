#include <linux/types.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/interrupt.h>
#include <linux/dma-mapping.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/list.h>
#include <linux/ktime.h>
#include <linux/poll.h>
#include <linux/wait.h>

#define VENDOR_ID   0x1234
#define DEVICE_ID   0xABCD

#define REG_STATUS      0x00
#define REG_CONTROL     0x04
#define REG_DMA_SRC     0x08
#define REG_DMA_DST     0x10
#define REG_DMA_LEN     0x18
#define REG_DMA_CMD     0x20
#define REG_INT_STATUS  0x24
#define REG_INT_ACK     0x28
#define REG_REQ_HART    0x2C
#define REG_LAST_ERROR  0x30
#define REG_REQ_HART_OV 0x34

#define ERR_NONE        0x00
#define ERR_LENGTH      0x01
#define ERR_PERMISSION  0x02

/*
 * Trusted memory region (需与 dts/quard_star_sbi.dts 和 QEMU 设备侧一致)
 * tmem0..tmem4 合并覆盖 0xBF800000 ~ 0xBFFFFFFF
 */
#define TRUSTED_MEM_START   0xBF800000ULL
#define TRUSTED_HART_ID     7
#define UNTRUSTED_HART_ID   0

/*
 * test_case 模块参数：
 *   -1 = 不执行自测（默认）
 *    0 = 普通路径：untrusted hart + normal memory -> 应成功
 *    1 = 反例：untrusted hart + trusted memory -> 应被拒绝
 *    2 = 正例：trusted hart + trusted memory -> 应成功
 */
static int test_case = -1;
module_param(test_case, int, 0644);
MODULE_PARM_DESC(test_case, "TEE DMA isolation test case (-1=off, 0=normal, 1=deny, 2=trusted)");

static int req_hart_override = -1;
module_param(req_hart_override, int, 0644);
MODULE_PARM_DESC(req_hart_override, "Override requester hart ID for test (-1=auto)");

#define QS_DMA_MAX_LEN (1 * 1024 * 1024)

#define QS_DMA_IOC_MAGIC 'q'
//请求结构体，用户态通过 ioctl 提交 DMA 请求时使用
struct qs_dma_req {
	__u64 src;
	__u64 dst;
	__u32 len;
	__u32 flags;
};
#define QS_DMA_IOCTL_SUBMIT   _IOW(QS_DMA_IOC_MAGIC, 1, struct qs_dma_req)
#define QS_DMA_IOCTL_GET_DMA  _IOR(QS_DMA_IOC_MAGIC, 2, __u64)  /* 返回 buffer 的 DMA 地址 */

/* ============================================================================
 * 性能统计结构
 * ============================================================================ */
struct qs_dma_perf_stats {
	u64 total_bytes;           /* 总传输字节数 */
	u64 total_requests;        /* 总请求数 */
	u64 total_errors;          /* 总错误数 */
	u64 min_latency_us;
	u64 max_latency_us;
	u64 sum_latency_us;        /* 用于计算平均值 */
	u64 irq_count;
};

/* ============================================================================
 * DMA请求结构
 * ============================================================================ */
struct qs_dma_request {
	struct qs_dma_req user_req;    /* 用户请求的参数 */
	struct list_head node;         /* 链表节点 */
	int status;                    /* 请求状态 */
	u64 submit_time_ns;            /* 提交时间 */
	u64 start_time_ns;             /* 开始执行时间 */
	u64 complete_time_ns;          /* 完成时间 */
	int result;                    /* 执行结果 */
	u32 hw_status;                 /* 硬件状态 */
};

#define QS_DMA_REQ_PENDING    0
#define QS_DMA_REQ_RUNNING    1
#define QS_DMA_REQ_COMPLETED  2
#define QS_DMA_REQ_FAILED     3

#define QS_DMA_BUF_SIZE QS_DMA_MAX_LEN

/* ============================================================================
 * 改造后的设备结构（单引擎队列架构）
 *
 * 改造思路：
 * - 保持单个DMA引擎
 * - 添加请求队列，支持异步处理
 * - 中断处理时自动启动下一个请求
 *
 * 为什么这样改造？
 * - 改动最小，易于理解
 * - 充分利用硬件的流水线能力
 * - 用户态接口基本不变
 * ============================================================================ */
struct qs_dma_dev {
    struct pci_dev *pdev;              /* 内核的PCI设备对象 */
    void __iomem *bar0;                /* BAR0 映射后的虚拟地址 */
    int irq_vec;
    struct miscdevice miscdev;

    /* 请求队列（新增） */
    struct list_head pending_queue;    /* 待处理请求队列 */
    spinlock_t queue_lock;             /* 保护队列的自旋锁 */

    /* 当前处理的请求（新增） */
    struct qs_dma_request *current_req;

    /* 硬件状态 */
    bool in_flight;                    /* 是否有请求在处理 */
    u32 last_status;

    /* mmap 用：驱动分配的 coherent DMA buffer */
    void *buf_virt;                    /* 内核虚拟地址 */
    dma_addr_t buf_dma;                /* DMA/物理地址，供设备使用 */
    size_t buf_size;                   /* 实际分配大小 */

    /* 性能统计（新增） */
    struct qs_dma_perf_stats stats;
    u64 total_irqs;

    /* poll 支持：用户态等待 DMA 完成 */
    wait_queue_head_t poll_wait;
};

/* ============================================================================
 * 辅助函数：从队列取出请求
 * ============================================================================ */
static struct qs_dma_request *qs_dma_dequeue_request(struct qs_dma_dev *dev)
{
	struct qs_dma_request *req;

	/* 调用方必须已经持有 queue_lock */
	if (list_empty(&dev->pending_queue))
		return NULL;

	req = list_first_entry(&dev->pending_queue, struct qs_dma_request, node);
	list_del(&req->node);

	return req;
}

/* ============================================================================
 * 辅助函数：启动请求
 * ============================================================================ */
static void qs_dma_start_request(struct qs_dma_dev *dev,
                                 struct qs_dma_request *req)
{
	dev->current_req = req;
	req->status = QS_DMA_REQ_RUNNING;
	req->start_time_ns = ktime_get_ns();
	dev->in_flight = true;

	pr_debug("quard-star-dma: started request (src=0x%llx, dst=0x%llx, len=%u)\n",
	         req->user_req.src, req->user_req.dst, req->user_req.len);
}

/* ============================================================================
 * 辅助函数：完成请求
 * ============================================================================ */
static void qs_dma_complete_request(struct qs_dma_dev *dev,
                                    struct qs_dma_request *req,
                                    int result, u32 hw_status)
{
	u64 latency_us;
	if (!req)
		return;

	req->complete_time_ns = ktime_get_ns();
	req->result = result;
	req->hw_status = hw_status;

	if (result == 0) {
		req->status = QS_DMA_REQ_COMPLETED;
	} else {
		req->status = QS_DMA_REQ_FAILED;
	}

	/* 计算延迟 */
	latency_us = (req->complete_time_ns - req->submit_time_ns) / 1000;

	/* 更新统计 */
	dev->stats.total_requests++;
	dev->stats.total_bytes += req->user_req.len;

	if (result == 0) {
		if (latency_us < dev->stats.min_latency_us || dev->stats.min_latency_us == 0)
			dev->stats.min_latency_us = latency_us;
		if (latency_us > dev->stats.max_latency_us)
			dev->stats.max_latency_us = latency_us;
		dev->stats.sum_latency_us += latency_us;
	} else {
		dev->stats.total_errors++;
	}

	pr_debug("quard-star-dma: completed request (latency=%llu us, result=%d)\n",
	         latency_us, result);
}

/* ============================================================================
 * 改造说明：中断处理函数
 *
 * 原来的设计：
 * - 单个中断处理函数，处理完成后直接 complete()
 * - 一次只能处理一个请求
 *
 * 改造思路：
 * - 保持原有逻辑不变（向后兼容）
 * - 但改为从队列中取出下一个请求并启动
 * - 这样实现了流水线处理
 *
 * 为什么这样改造？
 * - 充分利用硬件的并行能力
 * - 一个请求完成后立即处理下一个，不用等待用户态
 * ============================================================================ */
/*
    假设你的驱动运行在一个双核（CPU 0 和 CPU 1）系统上：

    初始状态：硬件正在处理最后一个 DMA 请求，dev->in_flight 为 true。

    CPU 0（触发中断）：

    硬件完成，CPU 0 进入 qs_dma_irq_handler。

    执行 dev->in_flight = false;。此时，这个修改可能只发生在 CPU 0 的 L1 Cache 或者 Store Buffer 中，还没有立刻同步到主内存或其他核心的缓存。

    CPU 1（用户调用 ioctl）：

    用户几乎在同一时刻调用了 ioctl。

    ioctl 获取了 mutex_lock（注意：这个 mutex 只能保证 CPU 1 此时没有其他 ioctl 竞争，但管不着 CPU 0 的中断）。

    CPU 1 读取 dev->in_flight。由于 CPU 0 的修改还没“广播”过来，CPU 1 读到的值依然是 true。
*/
static irqreturn_t qs_dma_irq_handler(int irq, void *data)
{
    struct qs_dma_dev *dev = data;
    struct qs_dma_request *req, *next_req;
    u32 istat, status;
    int result = 0;

    istat = ioread32(dev->bar0 + REG_INT_STATUS);
    if (!(istat & 0x1))
        return IRQ_NONE;


    spin_lock(&dev->queue_lock);
    //首先读取状态寄存器，获取当前请求的状态
    status = ioread32(dev->bar0 + REG_STATUS);
    /* ACK 清中断 */
    writel(0x1, dev->bar0 + REG_INT_ACK);

    dev->total_irqs++;

    /* 完成当前请求 */
    req = dev->current_req;
    if (req) {
        if (status != 0x2) {  /* STATUS_DONE */
            result = -EIO;
            pr_err("quard-star-dma: DMA failed, status=0x%x\n", status);
        }
        qs_dma_complete_request(dev, req, result, status);
        kfree(req);  /* 释放请求结构 */
    }

    /* 尝试启动下一个请求 */
    // 如果等待队列里还有请求，中断处理函数会直接启动下一个
    next_req = qs_dma_dequeue_request(dev);
    if (next_req) {
        /* 有待处理的请求，立即启动 */
        qs_dma_start_request(dev, next_req);

        /* 编程硬件寄存器 */
        writeq(next_req->user_req.src, dev->bar0 + REG_DMA_SRC);
        writeq(next_req->user_req.dst, dev->bar0 + REG_DMA_DST);
        writeq(next_req->user_req.len, dev->bar0 + REG_DMA_LEN);
        writel(1, dev->bar0 + REG_DMA_CMD);

        pr_debug("quard-star-dma: started next request\n");
    } else {
        dev->in_flight = false;
        dev->current_req = NULL;
        dev->last_status = status;
        wake_up(&dev->poll_wait); // 唤醒正在 poll() 的用户程序
    }

    spin_unlock(&dev->queue_lock);
    return IRQ_HANDLED;
}

static struct qs_dma_dev *qs_dma_from_file(struct file *filp)
{
	return filp->private_data;
}

static long qs_dma_unlocked_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct qs_dma_dev *dev = qs_dma_from_file(filp);
	struct qs_dma_req user_req;
	struct qs_dma_request *req;
	unsigned long flags;

    //获取DMA内存地址
    if(cmd == QS_DMA_IOCTL_GET_DMA) {
        __u64 dma_addr = (__u64)dev->buf_dma;
        if(copy_to_user((void __user *)arg, &dma_addr, sizeof(dma_addr)))
            return -EFAULT;
        return 0;
    }

	if (cmd != QS_DMA_IOCTL_SUBMIT)
		return -ENOTTY;

	/* 复制用户请求 */
	if (copy_from_user(&user_req, (void __user *)arg, sizeof(user_req)))
		return -EFAULT;

	/* 参数检查 */
	if (user_req.len == 0 || user_req.len > QS_DMA_MAX_LEN)
		return -EINVAL;

	/* 分配请求结构 */
	req = kzalloc(sizeof(*req), GFP_KERNEL);
	if (!req)
		return -ENOMEM;

	/* 复制请求参数 */
	memcpy(&req->user_req, &user_req, sizeof(user_req));
	req->status = QS_DMA_REQ_PENDING;
	req->submit_time_ns = ktime_get_ns();

	/* 添加到队列 */
    // pending_queue 是驱动维护的等待队列。所有 ioctl 提交的请求都会先进这个链表。
    //spin_lock(&dev->queue_lock);
	spin_lock_irqsave(&dev->queue_lock, flags);
	list_add_tail(&req->node, &dev->pending_queue);
    

	pr_debug("quard-star-dma: request enqueued (src=0x%llx, dst=0x%llx, len=%u)\n",
	         user_req.src, user_req.dst, user_req.len);

	/* 如果硬件空闲，立即启动第一个请求（调用者已持锁，内联出队逻辑） */
	if (!dev->in_flight && !list_empty(&dev->pending_queue)) {
		struct qs_dma_request *first_req;

        //取出第一个请求并从队列中删除，这里为什么需要传入qs_dma_request，因为node是挂钩，需要通过container_of找到qs_dma_request指针，然后再删除node
		first_req = list_first_entry(&dev->pending_queue, struct qs_dma_request, node);
		list_del(&first_req->node);

        //请求:做的是软件状态更新
		qs_dma_start_request(dev, first_req);

		/* 编程硬件寄存器 */
        //这里的dev->bar0映射到了实际的硬件寄存器
		writeq(first_req->user_req.src, dev->bar0 + REG_DMA_SRC);
		writeq(first_req->user_req.dst, dev->bar0 + REG_DMA_DST);
		writeq(first_req->user_req.len, dev->bar0 + REG_DMA_LEN);
		writel(1, dev->bar0 + REG_DMA_CMD);

		pr_debug("quard-star-dma: started request\n");
	}
	//spin_unlock_irqrestore(&dev->queue_lock, flags);
    //spin_unlock(&dev->queue_lock);
    spin_unlock_irqrestore(&dev->queue_lock, flags);
    
	/* 立即返回，不等待完成 */
	return 0;
}

// 原本的filp是绑定在misc设备上的，但是现在我们改成了绑定在文件系统上，
// 所以需要在这里进行绑定
static int qs_dma_open(struct inode *inode, struct file *filp)
{   
    //拿到misc设备结构体
    struct miscdevice *m = filp->private_data;
    filp->private_data = container_of(m, struct qs_dma_dev, miscdev);
    return 0;
}   

static int qs_dma_mmap(struct file *filp, struct vm_area_struct *vma)
{   
    //拿到设备结构体
    struct qs_dma_dev *dev = qs_dma_from_file(filp);

    // vma 是内核描述“用户态虚拟内存区域”的结构
    size_t size = vma->vm_end - vma->vm_start;
    if(!dev || !dev->buf_virt)
        return -EINVAL;

    //不允许带offset的mmap
    if(vma->vm_pgoff!=0)
        return -EINVAL;

    if(size > dev->buf_size)
        return -EINVAL;
    return dma_mmap_coherent(&dev->pdev->dev, vma, dev->buf_virt, dev->buf_dma, size);
    /*
        也就是说，这个“复杂”其实只是因为 Linux 设备模型分层了：
        你的私有驱动对象 qs_dma_dev
        PCI 层对象 pci_dev
        通用设备模型对象 device
    */
}

/* poll：当引擎空闲（无 in_flight 请求）时返回 POLLIN，表示可读 */
static __poll_t qs_dma_poll(struct file *filp, poll_table *wait)
{
	struct qs_dma_dev *dev = qs_dma_from_file(filp);
	__poll_t mask = 0;
	unsigned long flags;
    // 告诉内核：
    // 如果当前事件还没准备好，请把当前进程挂到 dev->poll_wait 这个等待队列上。
	poll_wait(filp, &dev->poll_wait, wait);

	spin_lock_irqsave(&dev->queue_lock, flags);
	if (!dev->in_flight)
		mask |= POLLIN;
	spin_unlock_irqrestore(&dev->queue_lock, flags);

	return mask;
}

static const struct file_operations qs_dma_fops = {
	.owner          = THIS_MODULE,
	.open           = qs_dma_open,
	.mmap           = qs_dma_mmap,
	.unlocked_ioctl = qs_dma_unlocked_ioctl,
	.poll           = qs_dma_poll,
	.llseek         = noop_llseek,
};

/* ============================================================================
 * TEE 隔离自测：在 probe 结束后执行
 *
 * 通过 REG_REQ_HART_OV 覆盖寄存器模拟不同 hart 身份，
 * 向不同目标地址发起 DMA，验证设备侧域权限拦截是否生效。
 * ============================================================================ */
static void qs_dma_selftest(struct qs_dma_dev *dev)
{
    u32 hart;
    u64 dst;
    u32 len = 64;
    u32 status, last_err;
    unsigned long timeout_j = msecs_to_jiffies(2000);
    const char *label;
    bool expect_deny;

    if (test_case < 0)
        return;

    switch (test_case) {
    case 0:
        label = "NORMAL_PATH";
        hart = UNTRUSTED_HART_ID;
        dst = dev->buf_dma;
        expect_deny = false;
        break;
    case 1:
        label = "UNTRUSTED_TO_TRUSTED";
        hart = UNTRUSTED_HART_ID;
        dst = TRUSTED_MEM_START;
        expect_deny = true;
        break;
    case 2:
        label = "TRUSTED_TO_TRUSTED";
        hart = TRUSTED_HART_ID;
        dst = TRUSTED_MEM_START;
        expect_deny = false;
        break;
    default:
        pr_err("quard-star-dma: selftest: unknown test_case=%d\n", test_case);
        return;
    }

    if (req_hart_override >= 0)
        hart = (u32)req_hart_override;

    pr_info("quard-star-dma: === SELFTEST [%s] hart=%u dst=0x%llx len=%u expect=%s ===\n",
            label, hart, (u64)dst, len, expect_deny ? "DENY" : "ALLOW");

    /* 设置 hart 覆盖寄存器 */
    writel(hart, dev->bar0 + REG_REQ_HART_OV);

    /* 自测走“等待队列 + in_flight”同步，不再使用 completion */
    WRITE_ONCE(dev->in_flight, true);

    writeq(0, dev->bar0 + REG_DMA_SRC);
    writeq(dst, dev->bar0 + REG_DMA_DST);
    writeq(len, dev->bar0 + REG_DMA_LEN);
    writel(1, dev->bar0 + REG_DMA_CMD);

    if (!wait_event_timeout(dev->poll_wait, !READ_ONCE(dev->in_flight), timeout_j)) {
        pr_err("quard-star-dma: selftest [%s] TIMEOUT — UNEXPECTED_RESULT_FAIL\n", label);
        WRITE_ONCE(dev->in_flight, false);
        goto restore;
    }

    status = ioread32(dev->bar0 + REG_STATUS);
    last_err = ioread32(dev->bar0 + REG_LAST_ERROR);

    if (expect_deny) {
        if (status == 0x03 && last_err == ERR_PERMISSION)
            pr_info("quard-star-dma: selftest [%s] status=0x%x err=%u — EXPECTED_DENY_PASS\n",
                    label, status, last_err);
        else
            pr_err("quard-star-dma: selftest [%s] status=0x%x err=%u — UNEXPECTED_RESULT_FAIL (expected deny)\n",
                   label, status, last_err);
    } else {
        if (status == 0x02 && last_err == ERR_NONE)
            pr_info("quard-star-dma: selftest [%s] status=0x%x err=%u — EXPECTED_ALLOW_PASS\n",
                    label, status, last_err);
        else
            pr_err("quard-star-dma: selftest [%s] status=0x%x err=%u — UNEXPECTED_RESULT_FAIL (expected allow)\n",
                   label, status, last_err);
    }

restore:
    /* 恢复覆盖寄存器为禁用 */
    writel(0xFFFFFFFF, dev->bar0 + REG_REQ_HART_OV);
}

/* probe: 设备被内核发现时调用 */
static int qs_dma_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
    //这就是我们定义的设备结构体，用于管理DMA设备。
    struct qs_dma_dev *dev; 
    int ret;

    
    pr_info("quard-star-dma: probe called! vendor=0x%x device=0x%x\n",
            pdev->vendor, pdev->device);

    
    dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
    if (!dev) return -ENOMEM;
    dev->pdev = pdev;

     //建立“内核设备对象”与“你自定义的私有数据结构体”之间的双向绑定。
    pci_set_drvdata(pdev, dev);

    /* 1. 启用 PCIe 设备 */
    // 启用 PCI 设备后，内核会打开设备的 I/O / Memory 访问能力。
    // 否则 BAR 空间、中断、DMA 等资源不能正常使用。
    ret = pcim_enable_device(pdev);
    if (ret) return ret;

    /* 2. 请求 BAR0 资源 */
    // 把硬件的 BAR 地址 映射成内核可以访问的虚拟地址,然后dev->bar0指向这个虚拟地址,
    // 对这个地址的读写如ioread32，会变成对硬件内部寄存器的读写。
    // 1\向内核申请 BAR0 资源，避免其他驱动同时使用。
    // 2\把 BAR0 物理 MMIO 地址映射成内核虚拟地址。
    ret = pcim_iomap_regions(pdev, BIT(0), "quard-star-dma");
    if (ret) return ret;
    /* 3. 映射 BAR0 */
    dev->bar0 = pcim_iomap_table(pdev)[0];
    pr_info("quard-star-dma: BAR0 mapped at %p\n", dev->bar0);
    

    /* 4. 读取 STATUS 寄存器验证 */
    pr_info("quard-star-dma: STATUS=0x%x\n", ioread32(dev->bar0 + REG_STATUS));

    /* 5. 设置 DMA 地址能力 */
    ret = dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(64));
    if (ret) return ret;

    /* 6. 启用总线主控 (DMA 必须) */
    // PCI 设备想主动发起 DMA，必须启用 Bus Master 位。
    // 原理上，普通 PCI 设备可以被 CPU 访问 BAR 寄存器，但如果设备要主动访问系统内存，
    // 就必须开启 bus mastering。否则设备不能作为总线主设备发起内存读写事务。
    pci_set_master(pdev);

    /*
     * 7. 分配中断：quard_star 平台只有 PLIC，无 MSI/IMSIC，只用 INTx
     *    PCI_IRQ_INTX = 传统引脚中断（INTA#），通过 PLIC 路由
     */
    ret = pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_INTX);
    if (ret < 0) {
        pr_err("quard-star-dma: failed to alloc IRQ vector\n");
        return ret;
    }

    dev->irq_vec = pci_irq_vector(pdev, 0);
  //  mutex_init(&dev->lock);

    /* ============================================================================
     * 初始化队列（新增）
     *
     * 为什么需要初始化？
     * - pending_queue：存储待处理的请求
     * - queue_lock：保护队列的自旋锁
     * - current_req：当前处理的请求
     * ============================================================================ */
    // pending_queue 是待处理 DMA 请求队列。
    // 用户态每次 ioctl SUBMIT 都会创建一个 qs_dma_request，挂进这个链表。
    INIT_LIST_HEAD(&dev->pending_queue);

    /* 8. 初始化队列锁和等待队列 */
    spin_lock_init(&dev->queue_lock);
    init_waitqueue_head(&dev->poll_wait);
    dev->current_req = NULL;
    memset(&dev->stats, 0, sizeof(dev->stats));

    //是否正在执行DMA请求
    dev->in_flight = false;

    // 注册中断处理函数
    ret = devm_request_irq(&pdev->dev, dev->irq_vec,
                           qs_dma_irq_handler, 0, "quard-star-dma", dev);
    if (ret) return ret;

    /* 8. 分配 coherent DMA buffer，供 mmap 暴露给用户态 */
    dev->buf_size = QS_DMA_BUF_SIZE;
    // CPU/内核访问用的虚拟地址
    dev->buf_virt = dma_alloc_coherent(&pdev->dev, dev->buf_size,
                                       &dev->buf_dma, GFP_KERNEL);
    if (!dev->buf_virt) {
        pr_err("quard-star-dma: failed to alloc DMA buffer\n");
        return -ENOMEM;
    }
    pr_info("quard-star-dma: DMA buffer at virt=%p dma=0x%llx size=%zu\n",
            dev->buf_virt, (u64)dev->buf_dma, dev->buf_size);

    /* 9. 注册 misc 设备，提供用户态 ioctl + mmap */
    dev->miscdev.minor = MISC_DYNAMIC_MINOR;
    dev->miscdev.name  = "quard-star-dma";
    dev->miscdev.fops  = &qs_dma_fops;
    dev->miscdev.parent = &pdev->dev;
    ret = misc_register(&dev->miscdev);


    if (ret)
        return ret;

    pr_info("quard-star-dma: ready, /dev/%s (irq=%d)\n",
            dev->miscdev.name, dev->irq_vec);

    /* 10. 执行 TEE 隔离自测（仅当 test_case >= 0 时） */
    qs_dma_selftest(dev);

    return 0;
}

static void qs_dma_remove(struct pci_dev *pdev)
{
    struct qs_dma_dev *dev = pci_get_drvdata(pdev);

    misc_deregister(&dev->miscdev);
    if (dev->buf_virt)
        dma_free_coherent(&pdev->dev, dev->buf_size, dev->buf_virt, dev->buf_dma);
    pci_free_irq_vectors(pdev);
    pr_info("quard-star-dma: removed\n");
}
/* 设备匹配表 */
static const struct pci_device_id qs_dma_ids[] = {
    { PCI_DEVICE(VENDOR_ID, DEVICE_ID) },
    { 0, }
};
MODULE_DEVICE_TABLE(pci, qs_dma_ids);

static struct pci_driver qs_dma_driver = {
    .name     = "quard-star-dma",
    .id_table = qs_dma_ids,
    .probe    = qs_dma_probe,
    .remove   = qs_dma_remove,
};
//module_pci_driver 是内核提供的一个辅助宏（Helper Macro）。它的作用是自动生成标准的模块初始化和退出函数。
module_pci_driver(qs_dma_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("CHJ");
MODULE_DESCRIPTION("Quard Star PCIe DMA Engine Driver");