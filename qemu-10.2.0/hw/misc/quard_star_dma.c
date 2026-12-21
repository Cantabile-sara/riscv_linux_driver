// 文件: qemu-10.2.0/hw/misc/quard_star_dma.c

#include "qemu/osdep.h"
#include "hw/pci/pci_device.h"
#include "hw/pci/msi.h"
#include "hw/qdev-properties.h"
#include "qemu/timer.h"
#include "qemu/log.h"
#include "exec/cpu-common.h"
#include "hw/core/cpu.h"

/* ====== 寄存器定义 ====== */
#define REG_STATUS      0x00    /* 状态寄存器 (只读) */
#define REG_CONTROL     0x04    /* 控制寄存器 (读写) */
#define REG_DMA_SRC     0x08    /* DMA 源地址 (读写) */
#define REG_DMA_DST     0x10    /* DMA 目标地址 (读写) */
#define REG_DMA_LEN     0x18    /* DMA 传输长度 (读写) */
#define REG_DMA_CMD     0x20    /* DMA 命令: 写 1 触发传输 (写) */
#define REG_INT_STATUS  0x24    /* 中断状态 (读) bit0: DONE */
#define REG_INT_ACK     0x28    /* 中断清除 (写) 写 1 清 bit0 */
#define REG_REQ_HART    0x2C    /* 请求者 hart 标识 (读写) */
#define REG_LAST_ERROR  0x30    /* 上次错误码 (只读) */
#define REG_REQ_HART_OV 0x34    /* 测试用：hart 覆盖寄存器 (读写)，0xFFFFFFFF=禁用 */

#define STATUS_IDLE     0x00
#define STATUS_BUSY     0x01
#define STATUS_DONE     0x02
#define STATUS_ERROR    0x03

#define ERR_NONE        0x00
#define ERR_LENGTH      0x01
#define ERR_PERMISSION  0x02

#define MMIO_SIZE       0x1000

#define VENDOR_ID       0x1234
#define DEVICE_ID       0xABCD

/*
 * Trusted memory region: 0xBF800000 ~ 0xBFFFFFFF (8MB)
 * 需与 dts/quard_star_sbi.dts 中 tmem0..tmem4 保持一致
 */
#define TRUSTED_MEM_START   0xBF800000ULL
#define TRUSTED_MEM_END     0xBFFFFFFFULL
#define TRUSTED_HART_ID     7

/* ====== 设备状态结构体 ====== */
typedef struct QuardStarDMAState {
    PCIDevice parent_obj;

    MemoryRegion mmio;  // BAR0 MMIO 区域
    uint32_t status;    // IDLE/BUSY/DONE/ERROR
    uint32_t control;
    uint64_t dma_src;   // 源地址，目前基本没用
    uint64_t dma_dst;   // 目标地址
    uint64_t dma_len;   // 长度
    uint32_t int_status;    //  中断状态
    QEMUTimer *done_timer;  // 模拟异步 DMA 延迟
    bool in_flight;         // 是否已有 DMA 正在执行

    uint32_t requester_hart;     /* 发起 DMA 的 hart ID */
    uint32_t last_error;         /* 上次错误类型 */
    uint32_t req_hart_override;  /* 测试覆盖：0xFFFFFFFF 表示禁用 */
} QuardStarDMAState;

#define TYPE_QUARD_STAR_DMA "quard-star-dma"
DECLARE_INSTANCE_CHECKER(QuardStarDMAState, QUARD_STAR_DMA, TYPE_QUARD_STAR_DMA)

/* 溢出安全的区间重叠判断 */
static bool dma_overlaps_trusted(uint64_t dst, uint64_t len)
{
    uint64_t dst_end;
    if (len == 0) {
        return false;
    }
    dst_end = dst + len - 1;
    if (dst_end < dst) {
        dst_end = UINT64_MAX;
    }
    return dst <= TRUSTED_MEM_END && dst_end >= TRUSTED_MEM_START;
}

static bool hart_is_trusted(uint32_t hart_id)
{
    return hart_id == TRUSTED_HART_ID;
}

// 模拟了硬件 DMA 的异步行为：提交请求立即返回，稍后通过中断通知完成
static void quard_star_dma_raise_irq(QuardStarDMAState *s)
{
    PCIDevice *pci_dev = PCI_DEVICE(s);
    s->int_status |= 0x1;
    if (msi_enabled(pci_dev)) {
        msi_notify(pci_dev, 0);
    } else {
        pci_set_irq(pci_dev, 1); // 向 guest 发 PCI 中断。
    }
}

/* ====== 执行 DMA 传输：设备产生数据 -> 写入 dst ====== */
static void quard_star_dma_do_transfer(QuardStarDMAState *s)
{
    PCIDevice *pci_dev = PCI_DEVICE(s);

    if (s->dma_len == 0 || s->dma_len > 0x100000) {
        s->status = STATUS_ERROR;
        s->last_error = ERR_LENGTH;
        quard_star_dma_raise_irq(s);
        return;
    }

    /* 域权限校验：untrusted hart 不得 DMA 写入 trusted 内存 */
    if (!hart_is_trusted(s->requester_hart) &&
        dma_overlaps_trusted(s->dma_dst, s->dma_len)) {
        qemu_log_mask(LOG_GUEST_ERROR,
                      "quard-star-dma: DENY dma_dst=0x%" PRIx64
                      " len=0x%" PRIx64 " from untrusted hart %u\n",
                      s->dma_dst, s->dma_len, s->requester_hart);
        s->status = STATUS_ERROR;
        s->last_error = ERR_PERMISSION;
        quard_star_dma_raise_irq(s);
        return;
    }

    s->status = STATUS_BUSY;
    s->last_error = ERR_NONE;

    uint8_t *buf = g_malloc(s->dma_len);
    static const char pattern[] = "Quard Star DMA: device->memory ";
    size_t plen = sizeof(pattern) - 1;
    for (size_t i = 0; i < s->dma_len; i++)
        buf[i] = (uint8_t)pattern[i % plen];

    pci_dma_write(pci_dev, s->dma_dst, buf, s->dma_len);
    g_free(buf);

    s->status = STATUS_DONE;
    quard_star_dma_raise_irq(s);
}

static void quard_star_dma_done_timer_cb(void *opaque)
{
    QuardStarDMAState *s = opaque;
    s->in_flight = false;
    quard_star_dma_do_transfer(s);
}

static void quard_star_dma_start(QuardStarDMAState *s)
{
    if (s->in_flight) {
        return;
    }

    /* 记录发起 DMA 的 hart：若覆盖寄存器有效则使用覆盖值，否则取当前 CPU */
    if (s->req_hart_override != 0xFFFFFFFF) {
        s->requester_hart = s->req_hart_override;
    } else if (current_cpu) {
        s->requester_hart = current_cpu->cpu_index;
    } else {
        s->requester_hart = 0;
    }

    s->in_flight = true;
    s->status = STATUS_BUSY;
    // 这个 timer 模拟 DMA 异步执行。也就是说，写命令后不是立即完成，而是过一小段虚拟时间再完成
    timer_mod(s->done_timer, qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL) + 100 * 1000);
}

/* ====== MMIO 读回调 ====== */
static uint64_t quard_star_dma_mmio_read(void *opaque, hwaddr addr, unsigned size)
{
    QuardStarDMAState *s = opaque;

    switch (addr) {
    case REG_STATUS:      return s->status;
    case REG_CONTROL:     return s->control;
    case REG_DMA_SRC:     return s->dma_src;
    case REG_DMA_DST:     return s->dma_dst;
    case REG_DMA_LEN:     return s->dma_len;
    case REG_INT_STATUS:  return s->int_status;
    case REG_REQ_HART:    return s->requester_hart;
    case REG_LAST_ERROR:  return s->last_error;
    case REG_REQ_HART_OV: return s->req_hart_override;
    default:
        qemu_log_mask(LOG_GUEST_ERROR,
                      "quard-star-dma: bad read at 0x%" HWADDR_PRIx "\n", addr);
        return 0;
    }
}

/* ====== MMIO 写回调 ====== */
static void quard_star_dma_mmio_write(void *opaque, hwaddr addr,
                                      uint64_t val, unsigned size)
{
    QuardStarDMAState *s = opaque;
    PCIDevice *pci_dev = PCI_DEVICE(s);

    switch (addr) {
    case REG_CONTROL:
        s->control = val;
        break;
    case REG_DMA_SRC:
        s->dma_src = val;
        break;
    case REG_DMA_DST:
        s->dma_dst = val;
        break;
    case REG_DMA_LEN:
        s->dma_len = val;
        break;
    case REG_DMA_CMD:
        if (val == 1) {
            quard_star_dma_start(s);
        }
        break;
    case REG_INT_ACK:
        if (val & 0x1) {
            s->int_status &= ~0x1;
            pci_set_irq(pci_dev, 0);
        }
        break;
    case REG_REQ_HART_OV:
        s->req_hart_override = (uint32_t)val;
        break;
    default:
        qemu_log_mask(LOG_GUEST_ERROR,
                      "quard-star-dma: bad write at 0x%" HWADDR_PRIx "\n", addr);
    }
}

static const MemoryRegionOps quard_star_dma_mmio_ops = {
    .read = quard_star_dma_mmio_read,
    .write = quard_star_dma_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .impl.min_access_size = 4,
    .impl.max_access_size = 8,
};

/* ====== PCIe 设备初始化 ====== */
static void quard_star_dma_realize(PCIDevice *pci_dev, Error **errp)
{
    QuardStarDMAState *s = QUARD_STAR_DMA(pci_dev);

    memory_region_init_io(&s->mmio, OBJECT(s), &quard_star_dma_mmio_ops, s,
                          "quard-star-dma-mmio", MMIO_SIZE);
    pci_register_bar(pci_dev, 0, PCI_BASE_ADDRESS_SPACE_MEMORY, &s->mmio);

    msi_init(pci_dev, 0, 1, true, false, errp);
    pci_dev->config[PCI_INTERRUPT_PIN] = 1;

    s->status = STATUS_IDLE;
    s->int_status = 0;
    s->in_flight = false;
    s->last_error = ERR_NONE;
    s->requester_hart = 0;
    s->req_hart_override = 0xFFFFFFFF;
    s->done_timer = timer_new_ns(QEMU_CLOCK_VIRTUAL,
                                 quard_star_dma_done_timer_cb, s);
}

static void quard_star_dma_class_init(ObjectClass *klass, void *data)
{
    PCIDeviceClass *k = PCI_DEVICE_CLASS(klass);

    k->realize   = quard_star_dma_realize;
    k->vendor_id = VENDOR_ID;
    k->device_id = DEVICE_ID;
    k->revision  = 0x01;
    k->class_id  = PCI_CLASS_OTHERS;
}

static const TypeInfo quard_star_dma_info = {
    .name          = TYPE_QUARD_STAR_DMA,
    .parent        = TYPE_PCI_DEVICE,
    .instance_size = sizeof(QuardStarDMAState),
    .class_init    = quard_star_dma_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { },
    },
};

static void quard_star_dma_register_types(void)
{
    type_register_static(&quard_star_dma_info);
}

type_init(quard_star_dma_register_types)
