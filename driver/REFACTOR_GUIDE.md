# Quard Star DMA 驱动多引擎改造指南

## 第一部分：架构设计

### 1. 为什么要改造成多引擎架构？

**原来的设计问题**：
```
用户提交请求 → 等待硬件完成 → 返回结果
    ↓
一次只能处理一个请求，硬件利用率低
```

**改造后的设计**：
```
用户提交请求1 → 加入队列 → 立即返回
用户提交请求2 → 加入队列 → 立即返回
用户提交请求3 → 加入队列 → 立即返回
    ↓
驱动自动分配给不同引擎并行处理
    ↓
充分利用硬件，提高吞吐量
```

### 2. 核心数据结构设计

#### 原来的结构（单引擎）：
```c
struct qs_dma_dev {
    void __iomem *bar0;        // 硬件寄存器地址
    int irq_vec;               // 中断号
    struct completion done;    // 完成信号
    bool in_flight;            // 是否有请求在处理
    u32 last_status;           // 硬件状态
};
```

**问题**：
- 所有状态混在一起
- 无法支持多个引擎
- 无法跟踪请求的生命周期

#### 改造后的结构（多引擎）：

**第一步：分离引擎状态**
```c
struct qs_dma_engine {
    int id;                           // 引擎ID
    void __iomem *bar;                // 该引擎的寄存器地址
    int irq;                          // 该引擎的中断号

    struct list_head pending_queue;   // 待处理请求队列
    spinlock_t queue_lock;            // 保护队列的锁

    struct qs_dma_request *current_req;  // 当前处理的请求
    struct completion done;           // 完成信号

    bool in_flight;                   // 是否有请求在处理
    u32 last_status;                  // 硬件状态

    struct qs_dma_perf_stats stats;   // 性能统计
};
```

**为什么这样设计？**
- 每个引擎有自己的队列、中断、状态
- 便于扩展到任意数量的引擎
- 便于并行处理

**第二步：创建全局控制器**
```c
struct qs_dma_controller {
    struct qs_dma_engine engines[MAX_DMA_ENGINES];  // 所有引擎
    int num_engines;

    spinlock_t global_queue_lock;     // 全局队列锁
    struct mutex global_lock;         // 全局互斥锁

    int next_engine_idx;              // 负载均衡：下一个引擎索引

    struct qs_dma_access_control access_ctrl;  // 访问控制
};
```

**为什么需要全局控制器？**
- 管理所有引擎
- 实现负载均衡
- 实现访问控制

**第三步：扩展请求结构**
```c
struct qs_dma_request {
    struct qs_dma_req user_req;    // 用户请求的参数
    struct list_head node;         // 链表节点

    int engine_id;                 // 分配给哪个引擎
    int status;                    // 请求状态

    u64 submit_time_ns;            // 提交时间
    u64 start_time_ns;             // 开始执行时间
    u64 complete_time_ns;          // 完成时间

    int result;                    // 执行结果
    u32 hw_status;                 // 硬件状态
};
```

**为什么需要这些时间戳？**
```
分析延迟的三个阶段：

submit_time_ns ──→ start_time_ns ──→ complete_time_ns
     │                  │                    │
  用户提交          硬件开始            硬件完成
     │                  │                    │
     └──────────────────┘                    │
     队列等待时间 = start_time - submit_time
                    └──────────────────────┘
                    硬件执行时间 = complete_time - start_time

     └─────────────────────────────────────┘
     总延迟 = complete_time - submit_time
```

这样可以分析：
- **队列等待时间**：系统瓶颈（太多请求等待）
- **硬件执行时间**：硬件性能（硬件本身的能力）
- **总延迟**：用户感受（最重要的指标）

---

## 第二部分：关键实现讲解

### 1. 负载均衡：选择合适的引擎

**问题**：当有多个引擎时，应该把新请求分配给哪个引擎？

**三种策略**：

#### 策略1：轮流分配（ROUND_ROBIN）
```c
int qs_dma_select_engine_round_robin(struct qs_dma_controller *ctrl)
{
    int selected = ctrl->next_engine_idx;
    ctrl->next_engine_idx = (ctrl->next_engine_idx + 1) % ctrl->num_engines;
    return selected;
}
```

**优点**：
- 简单，公平
- 每个引擎都有机会处理请求

**缺点**：
- 可能不是最优的
- 如果某个引擎很忙，新请求还是会分配给它

**适用场景**：通用场景，请求大小和处理时间相近

#### 策略2：选择队列最短的引擎（QUEUE_DEPTH）
```c
int qs_dma_select_engine_queue_depth(struct qs_dma_controller *ctrl)
{
    int i, selected = 0;
    int min_depth = INT_MAX;

    for (i = 0; i < ctrl->num_engines; i++) {
        int depth = qs_dma_get_queue_depth(&ctrl->engines[i]);
        if (depth < min_depth) {
            min_depth = depth;
            selected = i;
        }
    }

    return selected;
}
```

**优点**：
- 降低延迟
- 新请求不用等太久

**缺点**：
- 需要遍历所有引擎（有开销）
- 可能导致某些引擎饥饿

**适用场景**：实时应用，对延迟敏感

#### 策略3：选择吞吐量最高的引擎（THROUGHPUT）
```c
int qs_dma_select_engine_throughput(struct qs_dma_controller *ctrl)
{
    int i, selected = 0;
    u64 max_throughput = 0;

    for (i = 0; i < ctrl->num_engines; i++) {
        u64 throughput = ctrl->engines[i].stats.total_requests;
        if (throughput > max_throughput) {
            max_throughput = throughput;
            selected = i;
        }
    }

    return selected;
}
```

**优点**：
- 总体吞吐量最高
- 充分利用高性能引擎

**缺点**：
- 可能导致某些引擎饥饿
- 需要维护统计信息

**适用场景**：批处理，对总体吞吐量敏感

### 2. 队列管理：添加和取出请求

**为什么需要队列？**
- 用户可能快速提交多个请求
- 硬件可能还在处理前一个请求
- 需要一个地方暂存待处理的请求

**添加请求到队列**：
```c
static int qs_dma_enqueue_to_engine(struct qs_dma_engine *engine,
                                    struct qs_dma_request *req)
{
    unsigned long flags;
    int queue_depth = 0;
    struct qs_dma_request *tmp;

    /* 禁用中断并获取自旋锁 */
    spin_lock_irqsave(&engine->queue_lock, flags);

    /* 检查队列是否满 */
    list_for_each_entry(tmp, &engine->pending_queue, node) {
        queue_depth++;
    }

    if (queue_depth >= MAX_PENDING_REQUESTS) {
        spin_unlock_irqrestore(&engine->queue_lock, flags);
        return -EBUSY;  /* 队列满，拒绝请求 */
    }

    /* 添加到队列 */
    req->engine_id = engine->id;
    req->status = QS_DMA_REQ_PENDING;
    req->submit_time_ns = ktime_get_ns();
    list_add_tail(&req->node, &engine->pending_queue);

    spin_unlock_irqrestore(&engine->queue_lock, flags);

    return 0;
}
```

**关键点讲解**：

1. **为什么用 `spin_lock_irqsave`？**
   ```
   中断处理函数也会访问队列，如果不禁用中断，会导致死锁：

   CPU执行：
     1. 获取 queue_lock
     2. 中断来了！
     3. 中断处理函数也要获取 queue_lock
     4. 死锁！（中断等待锁，但锁被中断前的代码持有）

   解决方案：
     - spin_lock_irqsave：禁用本地中断，然后获取自旋锁
     - 这样中断处理函数就不会被打断
   ```

2. **为什么要检查队列是否满？**
   ```
   如果队列无限增长，会导致：
   - 内存溢出
   - 延迟无限增加
   - 系统不稳定

   所以需要设置最大队列深度，超过时拒绝新请求
   ```

3. **为什么要记录 submit_time_ns？**
   ```
   用于计算延迟：
   - 队列等待时间 = start_time - submit_time
   - 这是性能分析的关键指标
   ```

**从队列取出请求**：
```c
static struct qs_dma_request *qs_dma_dequeue_from_engine(
    struct qs_dma_engine *engine)
{
    struct qs_dma_request *req;
    unsigned long flags;

    spin_lock_irqsave(&engine->queue_lock, flags);

    if (list_empty(&engine->pending_queue)) {
        spin_unlock_irqrestore(&engine->queue_lock, flags);
        return NULL;  /* 队列为空 */
    }

    /* 取出队列头部的请求 */
    req = list_first_entry(&engine->pending_queue,
                           struct qs_dma_request, node);
    list_del(&req->node);

    spin_unlock_irqrestore(&engine->queue_lock, flags);

    return req;
}
```

### 3. 中断处理：流水线处理

**原来的设计**：
```
中断来了 → 完成当前请求 → 返回
    ↓
用户态需要再次提交下一个请求
    ↓
效率低
```

**改造后的设计**：
```
中断来了 → 完成当前请求 → 从队列取出下一个请求 → 立即启动 → 返回
    ↓
硬件立即开始处理下一个请求，不用等待用户态
    ↓
效率高，充分利用硬件
```

**改造后的中断处理函数**：
```c
static irqreturn_t qs_dma_irq_handler(int irq, void *data)
{
    struct qs_dma_engine *engine = data;
    struct qs_dma_request *req, *next_req;
    u32 istat, status;
    int result = 0;

    /* 读取中断状态 */
    istat = ioread32(engine->bar + REG_INT_STATUS);
    if (!(istat & 0x1))
        return IRQ_NONE;

    /* 读取硬件状态 */
    status = ioread32(engine->bar + REG_STATUS);

    /* ACK 清中断 */
    writel(0x1, engine->bar + REG_INT_ACK);

    /* 获取当前请求 */
    req = engine->current_req;
    if (req) {
        /* 检查硬件状态 */
        if (status != 0x2) {  /* STATUS_DONE */
            result = -EIO;
        }

        /* 完成当前请求 */
        qs_dma_complete_request(engine, req, result, status);
    }

    /* 尝试启动下一个请求 */
    next_req = qs_dma_dequeue_from_engine(engine);
    if (next_req) {
        /* 有待处理的请求，立即启动 */
        qs_dma_start_engine(engine, next_req);

        /* 编程硬件寄存器 */
        writeq(next_req->user_req.src, engine->bar + REG_DMA_SRC);
        writeq(next_req->user_req.dst, engine->bar + REG_DMA_DST);
        writeq(next_req->user_req.len, engine->bar + REG_DMA_LEN);
        writel(1, engine->bar + REG_DMA_CMD);
    } else {
        /* 没有待处理的请求，引擎空闲 */
        engine->in_flight = false;
    }

    return IRQ_HANDLED;
}
```

**关键改动讲解**：

1. **完成当前请求**：
   ```c
   qs_dma_complete_request(engine, req, result, status);
   ```
   这个函数会：
   - 记录完成时间
   - 计算延迟
   - 更新统计信息
   - 释放请求结构

2. **启动下一个请求**：
   ```c
   next_req = qs_dma_dequeue_from_engine(engine);
   if (next_req) {
       qs_dma_start_engine(engine, next_req);
       /* 编程硬件 */
   }
   ```
   这样实现了流水线：
   - 一个请求完成
   - 立即启动下一个
   - 硬件不会空闲

---

## 第三部分：改造步骤

### 步骤1：添加新的数据结构

在你的驱动中添加：
```c
struct qs_dma_request {
    struct qs_dma_req user_req;
    struct list_head node;
    int engine_id;
    int status;
    u64 submit_time_ns;
    u64 start_time_ns;
    u64 complete_time_ns;
    int result;
    u32 hw_status;
};

struct qs_dma_perf_stats {
    u64 total_bytes;
    u64 total_requests;
    u64 total_errors;
    u64 min_latency_us;
    u64 max_latency_us;
    u64 sum_latency_us;
};

struct qs_dma_engine {
    int id;
    void __iomem *bar;
    int irq;
    struct list_head pending_queue;
    spinlock_t queue_lock;
    struct qs_dma_request *current_req;
    struct completion done;
    bool in_flight;
    u32 last_status;
    struct qs_dma_perf_stats stats;
};
```

### 步骤2：改造 qs_dma_dev 结构

```c
struct qs_dma_dev {
    struct pci_dev *pdev;
    void __iomem *bar0;
    int irq_vec;

    /* 新增：支持多引擎 */
    struct qs_dma_engine engine;  /* 暂时只支持1个引擎 */

    struct miscdevice miscdev;
    void *buf_virt;
    dma_addr_t buf_dma;
    size_t buf_size;
};
```

### 步骤3：实现辅助函数

```c
/* 从队列取出请求 */
static struct qs_dma_request *qs_dma_dequeue_request(struct qs_dma_dev *dev)
{
    struct qs_dma_request *req;
    unsigned long flags;

    spin_lock_irqsave(&dev->engine.queue_lock, flags);

    if (list_empty(&dev->engine.pending_queue)) {
        spin_unlock_irqrestore(&dev->engine.queue_lock, flags);
        return NULL;
    }

    req = list_first_entry(&dev->engine.pending_queue,
                           struct qs_dma_request, node);
    list_del(&req->node);

    spin_unlock_irqrestore(&dev->engine.queue_lock, flags);

    return req;
}

/* 启动请求 */
static void qs_dma_start_request(struct qs_dma_dev *dev,
                                 struct qs_dma_request *req)
{
    dev->engine.current_req = req;
    req->status = QS_DMA_REQ_RUNNING;
    req->start_time_ns = ktime_get_ns();
    dev->engine.in_flight = true;
}

/* 完成请求 */
static void qs_dma_complete_request(struct qs_dma_dev *dev,
                                    struct qs_dma_request *req,
                                    int result, u32 hw_status)
{
    u64 latency_us;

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
    dev->engine.stats.total_requests++;
    dev->engine.stats.total_bytes += req->user_req.len;

    if (result == 0) {
        if (latency_us < dev->engine.stats.min_latency_us ||
            dev->engine.stats.min_latency_us == 0)
            dev->engine.stats.min_latency_us = latency_us;
        if (latency_us > dev->engine.stats.max_latency_us)
            dev->engine.stats.max_latency_us = latency_us;
        dev->engine.stats.sum_latency_us += latency_us;
    } else {
        dev->engine.stats.total_errors++;
    }
}
```

### 步骤4：改造中断处理函数

```c
static irqreturn_t qs_dma_irq_handler(int irq, void *data)
{
    struct qs_dma_dev *dev = data;
    struct qs_dma_request *req, *next_req;
    u32 istat, status;
    int result = 0;

    istat = ioread32(dev->bar0 + REG_INT_STATUS);
    if (!(istat & 0x1))
        return IRQ_NONE;

    status = ioread32(dev->bar0 + REG_STATUS);
    writel(0x1, dev->bar0 + REG_INT_ACK);

    /* 完成当前请求 */
    req = dev->engine.current_req;
    if (req) {
        if (status != 0x2) {
            result = -EIO;
        }
        qs_dma_complete_request(dev, req, result, status);
    }

    /* 启动下一个请求 */
    next_req = qs_dma_dequeue_request(dev);
    if (next_req) {
        qs_dma_start_request(dev, next_req);

        writeq(next_req->user_req.src, dev->bar0 + REG_DMA_SRC);
        writeq(next_req->user_req.dst, dev->bar0 + REG_DMA_DST);
        writeq(next_req->user_req.len, dev->bar0 + REG_DMA_LEN);
        writel(1, dev->bar0 + REG_DMA_CMD);
    } else {
        dev->engine.in_flight = false;
        dev->engine.current_req = NULL;
    }

    return IRQ_HANDLED;
}
```

### 步骤5：改造 ioctl 处理函数

```c
static long qs_dma_unlocked_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
    struct qs_dma_dev *dev = qs_dma_from_file(filp);
    struct qs_dma_req user_req;
    struct qs_dma_request *req;
    int ret = 0;

    if (cmd == QS_DMA_IOCTL_GET_DMA) {
        __u64 dma_addr = (__u64)dev->buf_dma;
        if (copy_to_user((void __user *)arg, &dma_addr, sizeof(dma_addr)))
            return -EFAULT;
        return 0;
    }

    if (cmd != QS_DMA_IOCTL_SUBMIT)
        return -ENOTTY;

    /* 复制用户请求 这里ioctl驱动也有参数，*/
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
    req->engine_id = 0;  /* 暂时只有一个引擎 */
    req->status = QS_DMA_REQ_PENDING;
    req->submit_time_ns = ktime_get_ns();

    /* 添加到队列 */
    spin_lock(&dev->engine.queue_lock);
    list_add_tail(&req->node, &dev->engine.pending_queue);
    spin_unlock(&dev->engine.queue_lock);

    /* 如果引擎空闲，立即启动 */
    if (!dev->engine.in_flight) {
        struct qs_dma_request *first_req = qs_dma_dequeue_request(dev);
        if (first_req) {
            qs_dma_start_request(dev, first_req);

            writeq(first_req->user_req.src, dev->bar0 + REG_DMA_SRC);
            writeq(first_req->user_req.dst, dev->bar0 + REG_DMA_DST);
            writeq(first_req->user_req.len, dev->bar0 + REG_DMA_LEN);
            writel(1, dev->bar0 + REG_DMA_CMD);
        }
    }

    return 0;
}
```

### 步骤6：初始化和清理

```c
/* 在 probe 中初始化 */
static int qs_dma_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
    /* ... 原有代码 ... */

    /* 初始化引擎 */
    dev->engine.id = 0;
    dev->engine.bar = dev->bar0;
    dev->engine.irq = dev->irq_vec;
    INIT_LIST_HEAD(&dev->engine.pending_queue);
    spin_lock_init(&dev->engine.queue_lock);
    init_completion(&dev->engine.done);
    dev->engine.in_flight = false;
    memset(&dev->engine.stats, 0, sizeof(dev->engine.stats));

    /* ... 原有代码 ... */
}

/* 在 remove 中清理 */
static void qs_dma_remove(struct pci_dev *pdev)
{
    struct qs_dma_dev *dev = pci_get_drvdata(pdev);
    struct qs_dma_request *req, *tmp;

    misc_deregister(&dev->miscdev);

    /* 清理队列 */
    spin_lock(&dev->engine.queue_lock);
    list_for_each_entry_safe(req, tmp, &dev->engine.pending_queue, node) {
        list_del(&req->node);
        kfree(req);
    }
    spin_unlock(&dev->engine.queue_lock);

    if (dev->buf_virt)
        dma_free_coherent(&pdev->dev, dev->buf_size, dev->buf_virt, dev->buf_dma);
    pci_free_irq_vectors(pdev);
    pr_info("quard-star-dma: removed\n");
}
```

---

## 总结

这个改造的关键点：

1. **队列管理**：用链表存储待处理的请求
2. **流水线处理**：中断处理函数完成当前请求后立即启动下一个
3. **性能统计**：记录时间戳和统计信息，用于分析
4. **并发控制**：用自旋锁保护共享数据

这样就实现了从单引擎到多引擎的演进，为后续的多引擎并发、性能监测、跨域隔离打下了基础。

