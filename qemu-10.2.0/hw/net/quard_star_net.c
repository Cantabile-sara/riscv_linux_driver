/*
 * Quard Star simple PCIe Ethernet device.
 *
 * This is a deliberately small teaching NIC: BAR0 MMIO registers plus one
 * TX ring and one RX ring in guest memory. It is not meant to emulate a real
 * vendor device; it gives the quard-star board a custom PCIe netdev path.
 */

#include "qemu/osdep.h"
#include "hw/pci/pci_device.h"
#include "hw/pci/msi.h"
#include "hw/qdev-properties.h"
#include "net/net.h"
#include "net/eth.h"
#include "qemu/bswap.h"
#include "qemu/log.h"
#include "qom/object.h"

#define TYPE_QUARD_STAR_NET "quard-star-net"
OBJECT_DECLARE_SIMPLE_TYPE(QuardStarNetState, QUARD_STAR_NET)

/* 该教学网卡固定暴露一组 PCI vendor/device id，Linux 驱动据此匹配设备。 */
#define QSNET_VENDOR_ID      0x1234
#define QSNET_DEVICE_ID      0xabce

/*
 * BAR0 MMIO 寄存器布局。
 * 驱动通过这些寄存器配置 descriptor ring 的 DMA 地址、读写队列指针、
 * 清/开中断，并启动或复位网卡。
 */
#define QSNET_REG_ID         0x00
#define QSNET_REG_VERSION    0x04
#define QSNET_REG_CTRL       0x08
#define QSNET_REG_STATUS     0x0c
#define QSNET_REG_MAC_LO     0x10
#define QSNET_REG_MAC_HI     0x14
#define QSNET_REG_TX_BASE    0x20
#define QSNET_REG_TX_LEN     0x28
#define QSNET_REG_TX_HEAD    0x2c
#define QSNET_REG_TX_TAIL    0x30
#define QSNET_REG_RX_BASE    0x40
#define QSNET_REG_RX_LEN     0x48
#define QSNET_REG_RX_HEAD    0x4c
#define QSNET_REG_RX_TAIL    0x50
#define QSNET_REG_INT_STATUS 0x60
#define QSNET_REG_INT_MASK   0x64

#define QSNET_ID             0x51534e54 /* QSNT */
#define QSNET_VERSION        0x00010000
#define QSNET_MMIO_SIZE      0x1000

#define QSNET_CTRL_ENABLE    BIT(0)
#define QSNET_CTRL_RESET     BIT(1)

#define QSNET_STATUS_LINK_UP BIT(0)
#define QSNET_STATUS_ENABLED BIT(1)

#define QSNET_INT_TX         BIT(0)
#define QSNET_INT_RX         BIT(1)
#define QSNET_INT_LINK       BIT(2)
#define QSNET_INT_ALL        (QSNET_INT_TX | QSNET_INT_RX | QSNET_INT_LINK)

#define QSNET_DESC_F_OWN     BIT(0)
#define QSNET_DESC_F_EOP     BIT(1)

#define QSNET_DESC_S_DONE    BIT(0)
#define QSNET_DESC_S_ERR     BIT(1)

#define QSNET_MAX_FRAME      2048

/*
 * TX/RX descriptor 的硬件格式。
 * addr 是 guest 内存中的 DMA 地址；flags/status 用于驱动和设备交接所有权。
 * QEMU_PACKED 保证布局与驱动侧 struct qsnet_desc 完全一致。
 */
typedef struct QEMU_PACKED QsNetDesc {
    uint64_t addr;
    uint32_t len;
    uint16_t flags;
    uint16_t status;
} QsNetDesc;

struct QuardStarNetState {
    /* QOM 继承：该设备本质上是一个 PCI device。 */
    PCIDevice parent_obj;

    /* BAR0 对应的 MMIO 区域，以及 QEMU 网络后端配置。 */
    MemoryRegion mmio;
    NICState *nic;
    NICConf conf;

    /* 设备内部寄存器状态。 */
    uint32_t ctrl;
    uint32_t int_status;
    uint32_t int_mask;
    uint32_t mac_lo;
    uint32_t mac_hi;

    /* TX/RX ring 位于 guest 内存中，这里保存驱动写入的 DMA 基址和队列指针。 */
    uint64_t tx_base;
    uint32_t tx_len;
    uint32_t tx_head; // 设备下一个要处理的位置
    uint32_t tx_tail; // 驱动通知的生产边界

    uint64_t rx_base;
    uint32_t rx_len;
    uint32_t rx_head;
    uint32_t rx_tail;
};

/* 判断这块虚拟网卡当前是否处于启用状态 */
static bool qsnet_enabled(QuardStarNetState *s)
{
    
    return s->ctrl & QSNET_CTRL_ENABLE;
}

static uint32_t qsnet_status(QuardStarNetState *s)
{
    uint32_t status = 0;
    NetClientState *nc;

    if (qsnet_enabled(s)) {
        status |= QSNET_STATUS_ENABLED;
    }

    if (s->nic) {
        nc = qemu_get_queue(s->nic);
        if (!nc->link_down) {
            status |= QSNET_STATUS_LINK_UP;
        }
    } else {
        status |= QSNET_STATUS_LINK_UP;
    }

    return status;
}

/* 按 ring 基址和 descriptor 下标计算 guest 物理/DMA 地址。 */
static hwaddr qsnet_desc_addr(uint64_t base, uint32_t idx)
{
    return base + idx * sizeof(QsNetDesc);
}

/*
 * 从 guest 内存读取 descriptor。
 * pci_dma_read() 模拟 PCI 设备作为 bus master 主动 DMA 读内存。
 */
static void qsnet_read_desc(PCIDevice *pdev, uint64_t base,
                            uint32_t idx, QsNetDesc *desc)
{
    pci_dma_read(pdev, qsnet_desc_addr(base, idx), desc, sizeof(*desc));
    desc->addr = le64_to_cpu(desc->addr);
    desc->len = le32_to_cpu(desc->len);
    desc->flags = le16_to_cpu(desc->flags);
    desc->status = le16_to_cpu(desc->status);
}

/*
 * 将处理结果写回 guest 内存中的 descriptor。
 * 注意写回前转换成 little-endian，和驱动侧 cpu_to_leXX() 对应。
 */
static void qsnet_write_desc(PCIDevice *pdev, uint64_t base,
                             uint32_t idx, QsNetDesc *desc)
{
    QsNetDesc tmp = {
        .addr = cpu_to_le64(desc->addr),
        .len = cpu_to_le32(desc->len),
        .flags = cpu_to_le16(desc->flags),
        .status = cpu_to_le16(desc->status),
    };

    pci_dma_write(pdev, qsnet_desc_addr(base, idx), &tmp, sizeof(tmp));
}

/* 根据 int_status 与 int_mask 决定是否向 guest 触发 MSI 或传统 INTx 中断。 */
static void qsnet_update_irq(QuardStarNetState *s)
{
    PCIDevice *pdev = PCI_DEVICE(s);
    bool pending = s->int_status & s->int_mask;

    if (pending && msi_enabled(pdev)) {
        msi_notify(pdev, 0);
    } else {
        pci_set_irq(pdev, pending);
    }
}

static void qsnet_raise_irq(QuardStarNetState *s, uint32_t bits)
{
    s->int_status |= bits;
    qsnet_update_irq(s);
}

static void qsnet_reset_state(QuardStarNetState *s)
{
    s->ctrl = 0;
    s->int_status = 0;
    s->int_mask = 0;
    s->tx_base = 0;
    s->tx_len = 0;
    s->tx_head = 0;
    s->tx_tail = 0;
    s->rx_base = 0;
    s->rx_len = 0;
    s->rx_head = 0;
    s->rx_tail = 0;
}

/**
 *  发包函数
 *  发送方向：guest/Linux -> QEMU 网络后端
 */
static void qsnet_process_tx(QuardStarNetState *s)
{
    PCIDevice *pdev = PCI_DEVICE(s);
    uint8_t frame[QSNET_MAX_FRAME];
    bool completed = false;

    if (!qsnet_enabled(s) || !s->tx_base || !s->tx_len) {
        return;
    }

    while (s->tx_head != s->tx_tail) {
        QsNetDesc desc;
        uint32_t idx = s->tx_head % s->tx_len;
        uint32_t len;

        /* 读取驱动填好的 TX descriptor；OWN 表示该 descriptor 已交给设备。 */
        qsnet_read_desc(pdev, s->tx_base, idx, &desc);
        if (!(desc.flags & QSNET_DESC_F_OWN)) {
            break;
        }

        len = MIN(desc.len, (uint32_t)sizeof(frame));
        if (!desc.addr || len < ETH_HLEN) {
            desc.flags &= ~QSNET_DESC_F_OWN;
            desc.status = QSNET_DESC_S_DONE | QSNET_DESC_S_ERR;
        } else {
            /* 从 guest skb buffer DMA 读出网包，再送入 QEMU 网络后端。 */
            pci_dma_read(pdev, desc.addr, frame, len);
            qemu_send_packet(qemu_get_queue(s->nic), frame, len); // 发到网络后端
            desc.flags &= ~QSNET_DESC_F_OWN;
            desc.status = QSNET_DESC_S_DONE;
        }

        /* 清 OWN 并置 DONE，通知驱动该 TX descriptor 已处理完成。 */
        qsnet_write_desc(pdev, s->tx_base, idx, &desc);
        s->tx_head = (s->tx_head + 1) % s->tx_len;
        completed = true;
    }

    /**
     *  如果本轮确实处理过 descriptor：
     *  触发 TX 中断，通知 guest 驱动：
     *  发送完成，可以回收 skb、解除 DMA 映射、更新统计
     */
    if (completed) {
        qsnet_raise_irq(s, QSNET_INT_TX);
    }
}

/**
 *  辅助接收判断函数
 */
static bool qsnet_can_receive(NetClientState *nc)
{
    QuardStarNetState *s = qemu_get_nic_opaque(nc);
    // 网卡是否启用 && RX ring 是否完成配置
    return qsnet_enabled(s) && s->rx_base && s->rx_len;
}

/**
 *  收包函数
 *  接收方向：QEMU 网络后端 -> guest/Linux
 */
static ssize_t qsnet_receive(NetClientState *nc, const uint8_t *buf,
                             size_t size)
{
    QuardStarNetState *s = qemu_get_nic_opaque(nc);
    PCIDevice *pdev = PCI_DEVICE(s);
    QsNetDesc desc;
    uint32_t idx;
    uint32_t len;

    if (!qsnet_can_receive(nc)) {
        return -1;
    }

    idx = s->rx_head % s->rx_len;
    /* 取出驱动预先准备好的 RX buffer descriptor。 */
    qsnet_read_desc(pdev, s->rx_base, idx, &desc);
    if (!(desc.flags & QSNET_DESC_F_OWN) || !desc.addr || desc.len == 0) {
        return 0;
    }

    len = MIN((uint32_t)size, desc.len);
    /* 将 QEMU 网络后端收到的包 DMA 写入 guest RX buffer。 */
    pci_dma_write(pdev, desc.addr, buf, len);

    /* 写回实际包长，释放 OWN，置 DONE，驱动中断处理时会回收该包。 */
    desc.len = len;
    desc.flags &= ~QSNET_DESC_F_OWN;
    desc.status = QSNET_DESC_S_DONE;
    qsnet_write_desc(pdev, s->rx_base, idx, &desc);

    s->rx_head = (s->rx_head + 1) % s->rx_len;
    qsnet_raise_irq(s, QSNET_INT_RX);

    return size;
}

/**
 *  当 QEMU 网络后端的链路状态发生变化时，通知 guest/Linux 驱动。
 *  link up / down
 */
static void qsnet_link_status_changed(NetClientState *nc)
{
    QuardStarNetState *s = qemu_get_nic_opaque(nc);

    qsnet_raise_irq(s, QSNET_INT_LINK);
}

static NetClientInfo qsnet_net_info = {
    /* 连接 QEMU 网络子系统：后端收到包时回调 receive，发送前询问 can_receive。 */
    .type = NET_CLIENT_DRIVER_NIC,
    .size = sizeof(NICState),
    .can_receive = qsnet_can_receive,
    .receive = qsnet_receive,
    .link_status_changed = qsnet_link_status_changed,
};

static uint64_t qsnet_mmio_read(void *opaque, hwaddr addr, unsigned size)
{
    QuardStarNetState *s = opaque;

    /* guest 驱动读取 BAR0 寄存器时进入这里。 */
    switch (addr) {
    case QSNET_REG_ID:
        return QSNET_ID;
    case QSNET_REG_VERSION:
        return QSNET_VERSION;
    case QSNET_REG_CTRL:
        return s->ctrl;
    case QSNET_REG_STATUS:
        return qsnet_status(s);
    case QSNET_REG_MAC_LO:
        return s->mac_lo;
    case QSNET_REG_MAC_HI:
        return s->mac_hi;
    case QSNET_REG_TX_BASE:
        return s->tx_base;
    case QSNET_REG_TX_LEN:
        return s->tx_len;
    case QSNET_REG_TX_HEAD:
        return s->tx_head;
    case QSNET_REG_TX_TAIL:
        return s->tx_tail;
    case QSNET_REG_RX_BASE:
        return s->rx_base;
    case QSNET_REG_RX_LEN:
        return s->rx_len;
    case QSNET_REG_RX_HEAD:
        return s->rx_head;
    case QSNET_REG_RX_TAIL:
        return s->rx_tail;
    case QSNET_REG_INT_STATUS:
        return s->int_status;
    case QSNET_REG_INT_MASK:
        return s->int_mask;
    default:
        qemu_log_mask(LOG_GUEST_ERROR,
                      "quard-star-net: bad read at 0x%" HWADDR_PRIx "\n",
                      addr);
        return 0;
    }
}

static void qsnet_mmio_write(void *opaque, hwaddr addr,
                             uint64_t val, unsigned size)
{
    QuardStarNetState *s = opaque;

    /* guest 驱动写 BAR0 寄存器时进入这里，设备据此更新内部状态。 */
    switch (addr) {
    case QSNET_REG_CTRL:
        if (val & QSNET_CTRL_RESET) {
            qsnet_reset_state(s);
        } else {
            s->ctrl = val & QSNET_CTRL_ENABLE;
            if (qsnet_enabled(s)) {
                qsnet_process_tx(s);
            }
        }
        break;
    case QSNET_REG_MAC_LO:
        s->mac_lo = val;
        break;
    case QSNET_REG_MAC_HI:
        s->mac_hi = val & 0xffff;
        break;
    case QSNET_REG_TX_BASE:
        /* TX ring 的 DMA 基址，由驱动 dma_alloc_coherent() 后写入。 */
        s->tx_base = val;
        break;
    case QSNET_REG_TX_LEN:
        s->tx_len = val;
        s->tx_head = 0;
        s->tx_tail = 0;
        break;
    case QSNET_REG_TX_TAIL:
        if (s->tx_len) {
            s->tx_tail = val % s->tx_len;
            /* 驱动推进 tail 相当于“敲门铃”，设备立即处理新的 TX descriptor。 */
            qsnet_process_tx(s);
        }
        break;
    case QSNET_REG_RX_BASE:
        /* RX ring 的 DMA 基址，设备收到包后从这里寻找可写 RX buffer。 */
        s->rx_base = val;
        break;
    case QSNET_REG_RX_LEN:
        s->rx_len = val;
        s->rx_head = 0;
        s->rx_tail = 0;
        break;
    case QSNET_REG_RX_TAIL:
        if (s->rx_len) {
            s->rx_tail = val % s->rx_len;
        }
        break;
    case QSNET_REG_INT_STATUS:
        s->int_status &= ~(uint32_t)val;
        qsnet_update_irq(s);
        break;
    case QSNET_REG_INT_MASK:
        s->int_mask = val & QSNET_INT_ALL;
        qsnet_update_irq(s);
        break;
    default:
        qemu_log_mask(LOG_GUEST_ERROR,
                      "quard-star-net: bad write at 0x%" HWADDR_PRIx "\n",
                      addr);
        break;
    }
}

static const MemoryRegionOps qsnet_mmio_ops = {
    /* BAR0 的读写回调定义，QEMU 会按这里的访问宽度和端序处理 MMIO。 */
    /* wzx： 驱动读写网卡寄存器的接口函数 */
    .read = qsnet_mmio_read,
    .write = qsnet_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .impl.min_access_size = 4,
    .impl.max_access_size = 8,
};

static void qsnet_realize(PCIDevice *pdev, Error **errp)
{
    QuardStarNetState *s = QUARD_STAR_NET(pdev);
    uint8_t *mac = s->conf.macaddr.a;

    /* 如果命令行未指定 mac=，QEMU 自动生成一个默认 MAC。 */
    qemu_macaddr_default_if_unset(&s->conf.macaddr);

    s->mac_lo = mac[0] | (mac[1] << 8) | (mac[2] << 16) | (mac[3] << 24);
    s->mac_hi = mac[4] | (mac[5] << 8);

    /* 创建并注册 BAR0 MMIO 空间，guest 驱动通过它访问上面的寄存器。 */
    memory_region_init_io(&s->mmio, OBJECT(s), &qsnet_mmio_ops, s,
                          "quard-star-net-mmio", QSNET_MMIO_SIZE);
    pci_register_bar(pdev, 0, PCI_BASE_ADDRESS_SPACE_MEMORY, &s->mmio);

    /* 初始化一个 MSI 向量，同时设置 INTx pin 作为兼容路径。 */
    msi_init(pdev, 0, 1, true, false, errp);
    pdev->config[PCI_INTERRUPT_PIN] = 1;

    qsnet_reset_state(s);

    /* 创建 QEMU NIC，将该设备接入 -netdev/tap/user 等网络后端。 */
    s->nic = qemu_new_nic(&qsnet_net_info, &s->conf,
                          object_get_typename(OBJECT(pdev)),
                          pdev->qdev.id,
                          &pdev->qdev.mem_reentrancy_guard, s);
    qemu_format_nic_info_str(qemu_get_queue(s->nic), s->conf.macaddr.a);
}

static void qsnet_exit(PCIDevice *pdev)
{
    QuardStarNetState *s = QUARD_STAR_NET(pdev);

    if (s->nic) {
        qemu_del_nic(s->nic);
        s->nic = NULL;
    }
}

static const Property qsnet_properties[] = {
    /* 暴露标准网卡属性，例如 mac=、netdev=，供 QEMU 命令行或板级代码配置。 */
    DEFINE_NIC_PROPERTIES(QuardStarNetState, conf),
};

static void qsnet_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    PCIDeviceClass *k = PCI_DEVICE_CLASS(klass);

    /* 填充 PCI 设备类信息：realize/exit 和配置空间中的 id/class 等字段。 */
    k->realize = qsnet_realize;
    k->exit = qsnet_exit;
    k->vendor_id = QSNET_VENDOR_ID;
    k->device_id = QSNET_DEVICE_ID;
    k->revision = 0x01;
    k->class_id = PCI_CLASS_NETWORK_ETHERNET;

    device_class_set_props(dc, qsnet_properties);
    set_bit(DEVICE_CATEGORY_NETWORK, dc->categories);
}

static const TypeInfo qsnet_info = {
    /* QOM 类型注册信息：把 quard-star-net 注册为 TYPE_PCI_DEVICE 的子类。 */
    .name = TYPE_QUARD_STAR_NET,
    .parent = TYPE_PCI_DEVICE,
    .instance_size = sizeof(QuardStarNetState),
    .class_init = qsnet_class_init,
    .interfaces = (const InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { },
    },
};

static void qsnet_register_types(void)
{
    type_register_static(&qsnet_info);
}

// QOM 注册网卡设备
type_init(qsnet_register_types)
