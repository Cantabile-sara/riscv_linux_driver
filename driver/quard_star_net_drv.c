#include <linux/module.h>
#include <linux/pci.h>
#include <linux/interrupt.h>
#include <linux/dma-mapping.h>
#include <linux/etherdevice.h>
#include <linux/netdevice.h>
#include <linux/skbuff.h>
#include <linux/io.h>
#include <linux/ethtool.h>
#include <linux/device.h>
#include <linux/string.h>


#include "quard_star_net.h"

#define DRV_NAME "quard_star_net"

struct qsnet_priv {
	struct pci_dev *pdev;
	struct net_device *ndev;
	void __iomem *bar0;
	int irq_vec;

	spinlock_t lock;
	struct napi_struct napi;

	struct qsnet_desc *tx_ring;	 // 发送描述符
	dma_addr_t tx_ring_dma;
	struct sk_buff *tx_skb[QSNET_RING_SIZE];
	dma_addr_t tx_dma[QSNET_RING_SIZE];
	u32 tx_len[QSNET_RING_SIZE];
	u32 tx_prod;	// 下一个要填写的 descriptor
	u32 tx_cons;	// 下一个要回收的 descriptor

	struct qsnet_desc *rx_ring;	 // 接收描述符
	dma_addr_t rx_ring_dma;
	struct sk_buff *rx_skb[QSNET_RING_SIZE];
	dma_addr_t rx_dma[QSNET_RING_SIZE];
	u32 rx_cons;	// 下一个要检查/处理的 descriptor 

	struct rtnl_link_stats64 stats;
        u64 ring_full;	/* TX ring 满，暂停发送队列的次数 */
};

static inline u32 qsnet_readl(struct qsnet_priv *priv, u32 reg)
{
	return readl(priv->bar0 + reg);
}

static inline void qsnet_writel(struct qsnet_priv *priv, u32 reg, u32 val)
{
	// writel 写入 32bit / 4字节
	writel(val, priv->bar0 + reg);
}

static inline void qsnet_writeq_reg(struct qsnet_priv *priv, u32 reg, u64 val)
{
	// writeq 写入 64bit / 8字节
	writeq(val, priv->bar0 + reg);
}

static void qsnet_program_mac(struct qsnet_priv *priv)
{
	const u8 *mac = priv->ndev->dev_addr;
	u32 lo = mac[0] | (mac[1] << 8) | (mac[2] << 16) | (mac[3] << 24);
	u32 hi = mac[4] | (mac[5] << 8);

	qsnet_writel(priv, QSNET_REG_MAC_LO, lo);
	qsnet_writel(priv, QSNET_REG_MAC_HI, hi);
}

static void qsnet_free_rx_buffers(struct qsnet_priv *priv)
{
	struct device *dev = &priv->pdev->dev;
	int i;

	for (i = 0; i < QSNET_RING_SIZE; i++) {
		if (!priv->rx_skb[i])
			continue;

		dma_unmap_single(dev, priv->rx_dma[i], QSNET_RX_BUF_SIZE,
				 DMA_FROM_DEVICE);
		dev_kfree_skb(priv->rx_skb[i]);
		priv->rx_skb[i] = NULL;
		priv->rx_dma[i] = 0;
	}
}

static int qsnet_alloc_rx_buffers(struct qsnet_priv *priv)
{
	struct device *dev = &priv->pdev->dev;
	int i;

	for (i = 0; i < QSNET_RING_SIZE; i++) {
		struct sk_buff *skb;
		dma_addr_t dma;

		// CPU 分配了一块 skb->data 内存
		skb = netdev_alloc_skb_ip_align(priv->ndev, QSNET_RX_BUF_SIZE);
		if (!skb)
			goto err;

		// 把它映射成设备可以 DMA 写入的地址
		dma = dma_map_single(dev, skb->data, QSNET_RX_BUF_SIZE, DMA_FROM_DEVICE);  // DMA_FROM_DEVICE：设备写内存
		if (dma_mapping_error(dev, dma)) {
			dev_kfree_skb(skb);
			goto err;
		}
		
		/**
		 *  驱动保存 skb 和 DMA 地址
		 */
		priv->rx_skb[i] = skb;
		priv->rx_dma[i] = dma;
		/**
		 * 填写 RX descriptor
		 */
		priv->rx_ring[i].addr = cpu_to_le64(dma);
		priv->rx_ring[i].len = cpu_to_le32(QSNET_RX_BUF_SIZE);
		priv->rx_ring[i].flags = cpu_to_le16(QSNET_DESC_F_OWN);
		priv->rx_ring[i].status = 0;
	}

	return 0;

err:
	qsnet_free_rx_buffers(priv);
	return -ENOMEM;
}

static void qsnet_clean_tx(struct qsnet_priv *priv)
{
	struct device *dev = &priv->pdev->dev;

	while (priv->tx_cons != priv->tx_prod) {
		u32 idx = priv->tx_cons & QSNET_RING_MASK;
		u16 status = le16_to_cpu(priv->tx_ring[idx].status);
		struct sk_buff *skb = priv->tx_skb[idx];

		if (!(status & QSNET_DESC_S_DONE))
			break;

		// 解除 DMA 映射
		dma_unmap_single(dev, priv->tx_dma[idx], priv->tx_len[idx], DMA_TO_DEVICE);

		/**
		 *  根据是否出错更新统计并释放 skb
		 */
		if (status & QSNET_DESC_S_ERR) {
			priv->stats.tx_errors++;
			dev_kfree_skb_any(skb);
		} else {
			priv->stats.tx_packets++;
			priv->stats.tx_bytes += skb->len;
			dev_consume_skb_any(skb);
		}

		priv->tx_skb[idx] = NULL;
		priv->tx_dma[idx] = 0;
		priv->tx_len[idx] = 0;
		priv->tx_ring[idx].addr = 0;
		priv->tx_ring[idx].len = 0;
		priv->tx_ring[idx].flags = 0;
		priv->tx_ring[idx].status = 0;

		priv->tx_cons++;
	}

	// 唤醒发送队列
	if (netif_queue_stopped(priv->ndev) &&
	    ((priv->tx_prod + 1) & QSNET_RING_MASK) !=
	    (priv->tx_cons & QSNET_RING_MASK))
		netif_wake_queue(priv->ndev);
}

static int qsnet_process_rx(struct qsnet_priv *priv, int budget)
{
	struct device *dev = &priv->pdev->dev;
	int work_done = 0;

	while (work_done < budget) {
		u32 idx = priv->rx_cons & QSNET_RING_MASK;
		struct qsnet_desc *desc = &priv->rx_ring[idx];
		u16 status = le16_to_cpu(desc->status);
		u32 len = le32_to_cpu(desc->len);
		struct sk_buff *skb, *new_skb;
		dma_addr_t new_dma;

		if (!(status & QSNET_DESC_S_DONE))
			break;

		skb = priv->rx_skb[idx];
		if (!skb) {
			priv->stats.rx_errors++;
			goto recycle_old;
		}

		if ((status & QSNET_DESC_S_ERR) || len == 0 || len > QSNET_RX_BUF_SIZE) {
			priv->stats.rx_errors++;
			goto recycle_old;
		}

		// 驱动会先分配一个新的 skb
		new_skb = netdev_alloc_skb_ip_align(priv->ndev, QSNET_RX_BUF_SIZE);
		if (!new_skb) {
			priv->stats.rx_dropped++;
			goto recycle_old;
		}

		// 把新 skb 映射给设备
		new_dma = dma_map_single(dev, new_skb->data, QSNET_RX_BUF_SIZE, DMA_FROM_DEVICE);
		if (dma_mapping_error(dev, new_dma)) {
			dev_kfree_skb(new_skb);
			priv->stats.rx_dropped++;
			goto recycle_old;
		}

		// 解除旧 skb 的 DMA 映射
		dma_unmap_single(dev, priv->rx_dma[idx], QSNET_RX_BUF_SIZE, DMA_FROM_DEVICE);

		skb_put(skb, len);	// 设置旧 skb 的有效数据长度
		skb->protocol = eth_type_trans(skb, priv->ndev);	// 识别以太网协议类型
		napi_gro_receive(&priv->napi, skb); // 把包交给协议栈

		/**
		 *  更新接收统计：
		 */
		priv->stats.rx_packets++;
		priv->stats.rx_bytes += len;

		/**
		 *  把新的 skb 填回当前 RX descripto
		 */
		priv->rx_skb[idx] = new_skb;
		priv->rx_dma[idx] = new_dma;
		desc->addr = cpu_to_le64(new_dma);
		desc->len = cpu_to_le32(QSNET_RX_BUF_SIZE);
		desc->status = 0;
		dma_wmb(); // 保证这些写入对设备可见
		desc->flags = cpu_to_le16(QSNET_DESC_F_OWN);
		priv->rx_cons++;
		work_done++;
		continue;

recycle_old:
		desc->len = cpu_to_le32(QSNET_RX_BUF_SIZE);
		desc->status = 0;
		dma_wmb();
		desc->flags = cpu_to_le16(QSNET_DESC_F_OWN);
		priv->rx_cons++;
		work_done++;
	}

	qsnet_writel(priv, QSNET_REG_RX_TAIL, priv->rx_cons & QSNET_RING_MASK);
	return work_done;
}

/** NAPI poll 函数
 *  中断来了以后，驱动不再直接在硬中断里处理 TX/RX，而是调度 NAPI，
 *  之后内核会调用 qsnet_poll() 来批量处理收发完成事件
 */
static int qsnet_poll(struct napi_struct *napi, int budget)
{
	struct qsnet_priv *priv = container_of(napi, struct qsnet_priv, napi);
	// unsigned long flags;
	int work_done;

	// spin_lock_irqsave(&priv->lock, flags);
	// qsnet_clean_tx(priv);
	// spin_unlock_irqrestore(&priv->lock, flags);

	/* budget 是 NAPI 给你的本轮最大处理包数 */
	work_done = qsnet_process_rx(priv, budget);

	/* 如果本轮处理数量小于 budget， 则没有更多包，调用 napi_complete_done 结束本轮 */
	if (work_done < budget && napi_complete_done(napi, work_done)) {
		qsnet_writel(priv, QSNET_REG_INT_MASK, QSNET_INT_ALL);	// 重新打开中断
	}

	
	return work_done;
}

/**
 *  当 QSNET 设备触发中断时，内核会调用这个函数
 */
static irqreturn_t qsnet_irq_handler(int irq, void *data)
{
	struct net_device *ndev = data;
	struct qsnet_priv *priv = netdev_priv(ndev);
	u32 status;

	status = qsnet_readl(priv, QSNET_REG_INT_STATUS);
	if (!status)
		return IRQ_NONE;

	// 清中断
	qsnet_writel(priv, QSNET_REG_INT_STATUS, status);

	if(status & (QSNET_INT_TX)) {
		unsigned long flags;
		spin_lock_irqsave(&priv->lock, flags);
		qsnet_clean_tx(priv);
		spin_unlock_irqrestore(&priv->lock, flags);
	}

	if (status & QSNET_INT_RX) {
		/* 临时屏蔽 RX 中断 */
		qsnet_writel(priv, QSNET_REG_INT_MASK, QSNET_INT_LINK | QSNET_INT_TX);
		/* 调度 NAPI */
		napi_schedule_irqoff(&priv->napi); 
		/* 然后直接返回 */
	}

	/**
	 *  处理链路状态变化
	 */
	if (status & QSNET_INT_LINK) {
		if (qsnet_readl(priv, QSNET_REG_STATUS) & QSNET_STATUS_LINK_UP)
			netif_carrier_on(ndev);
		else
			netif_carrier_off(ndev);
	}

	return IRQ_HANDLED;
}

static netdev_tx_t qsnet_start_xmit(struct sk_buff *skb,
				    struct net_device *ndev)
{
	struct qsnet_priv *priv = netdev_priv(ndev);
	struct device *dev = &priv->pdev->dev;
	unsigned long flags;
	dma_addr_t dma;
	u32 idx, next;
	u32 len;

	/**
	 *  检查最大帧长度
	 *  ：超过就丢弃
	 */
	if (skb->len > QSNET_MAX_FRAME) {
		priv->stats.tx_dropped++;
		dev_kfree_skb_any(skb);
		return NETDEV_TX_OK;
	}

	/**
	 *  处理以太网最小帧长度
	 *  ：不足就 padding
	 */
	len = max_t(u32, skb->len, ETH_ZLEN);
	if (skb_put_padto(skb, len)) {
		priv->stats.tx_dropped++;
		return NETDEV_TX_OK;
	}

	spin_lock_irqsave(&priv->lock, flags);
	qsnet_clean_tx(priv);	// 加锁后先清理已经完成的 TX

	/**
	 *  检查 TX ring 是否满了
	 *  判断条件：(tx_prod + 1) == tx_cons  # 留一个空槽
	 */
	next = (priv->tx_prod + 1) & QSNET_RING_MASK;
	if (next == (priv->tx_cons & QSNET_RING_MASK)) {
		// 告诉 Linux 网络栈暂时不要再往这张网卡驱动发送新的 skb，即暂停发送队列
		priv->ring_full++;
                netif_stop_queue(ndev);
		spin_unlock_irqrestore(&priv->lock, flags);
		return NETDEV_TX_BUSY;
	}

	idx = priv->tx_prod & QSNET_RING_MASK; // 如果有空间，计算当前 descriptor 下标
	/**
	 * 把 skb 数据区映射成设备可读的 DMA 地址
	 * DMA_TO_DEVICE: 表示 CPU/内核准备好数据，设备要从内存读取它
	 */
	dma = dma_map_single(dev, skb->data, len, DMA_TO_DEVICE); 
	if (dma_mapping_error(dev, dma)) {
		spin_unlock_irqrestore(&priv->lock, flags);
		priv->stats.tx_dropped++;	
		dev_kfree_skb_any(skb);
		return NETDEV_TX_OK;
	}

	/* 保存 skb 和 DMA 信息，方便之后回收 */
	priv->tx_skb[idx] = skb;
	priv->tx_dma[idx] = dma;
	priv->tx_len[idx] = len;
	/* 填写 TX descriptor */
	priv->tx_ring[idx].addr = cpu_to_le64(dma); // 包数据的 DMA 地址，(CPU 本地格式 -> 小端格式)
	priv->tx_ring[idx].len = cpu_to_le32(len);
	priv->tx_ring[idx].status = 0;
	dma_wmb();	// 保证前面的 addr/len/status 先对设备可见
	priv->tx_ring[idx].flags = cpu_to_le16(QSNET_DESC_F_OWN | QSNET_DESC_F_EOP);

	priv->tx_prod++;	// 推进生产者指针

	// 通知设备
	qsnet_writel(priv, QSNET_REG_TX_TAIL, priv->tx_prod & QSNET_RING_MASK);

	if (((priv->tx_prod + 1) & QSNET_RING_MASK) == (priv->tx_cons & QSNET_RING_MASK))
		netif_stop_queue(ndev);

	spin_unlock_irqrestore(&priv->lock, flags);
	return NETDEV_TX_OK;
}

/**
 *  ip link set eth0 up --> qsnet_open()
 */
static int qsnet_open(struct net_device *ndev)
{
	struct qsnet_priv *priv = netdev_priv(ndev);
	int err;

	/**
	 *  tx_ring / rx_ring 是 DMA coherent 内存
	 *  在 probe 里面已经分配好了，这里进行清零
	 */
	memset(priv->tx_ring, 0, sizeof(struct qsnet_desc) * QSNET_RING_SIZE);
	memset(priv->rx_ring, 0, sizeof(struct qsnet_desc) * QSNET_RING_SIZE);
	/**
	 *  skb 是 struct sk_buf
	 *  是 Linux 网络协议栈里表示“一个网络数据包”的核心结构体
	 */
	memset(priv->tx_skb, 0, sizeof(priv->tx_skb));
	memset(priv->rx_skb, 0, sizeof(priv->rx_skb));
	/**
	 *  tx_prod: 驱动下一个要填写的 TX descriptor 位置
	 *  tx_cons: 驱动下一个要回收的 TX descriptor 位置
	 *  rx_cons: 驱动下一个要处理的 RX descriptor 位置
	 */
	priv->tx_prod = 0;
	priv->tx_cons = 0;
	priv->rx_cons = 0;

	/**
	 *  分配 RX buffer
	 *  为每个 RX descriptor 分配一个 skb
	 */
	err = qsnet_alloc_rx_buffers(priv);
	if (err)
		return err;

	/**
	 *  申请中断
	 *  把 PCI IRQ vector 0 绑定到 qsnet_irq_handler()
	 */
	napi_enable(&priv->napi); /* 启用 NAPI */
	err = request_irq(pci_irq_vector(priv->pdev, 0), qsnet_irq_handler, 0,
			  ndev->name, ndev);
	if (err) {
		napi_disable(&priv->napi);
		qsnet_free_rx_buffers(priv);
		return err;
	}
	priv->irq_vec = pci_irq_vector(priv->pdev, 0); // 保存 IRQ 号

	qsnet_writel(priv, QSNET_REG_CTRL, QSNET_CTRL_RESET);   // reset 设备
	qsnet_program_mac(priv); 								// 把当前 MAC 地址写入设备
	/**
	 *  配置 TX ring
	 */
	qsnet_writeq_reg(priv, QSNET_REG_TX_BASE, priv->tx_ring_dma);
	qsnet_writel(priv, QSNET_REG_TX_LEN, QSNET_RING_SIZE);
	qsnet_writel(priv, QSNET_REG_TX_TAIL, 0);
	/**
	 * 配置 RX ring
	 */
	qsnet_writeq_reg(priv, QSNET_REG_RX_BASE, priv->rx_ring_dma);
	qsnet_writel(priv, QSNET_REG_RX_LEN, QSNET_RING_SIZE);
	qsnet_writel(priv, QSNET_REG_RX_TAIL, QSNET_RING_SIZE - 1);
	/**
	 *  处理中断寄存器
	 */
	qsnet_writel(priv, QSNET_REG_INT_STATUS, QSNET_INT_ALL);
	qsnet_writel(priv, QSNET_REG_INT_MASK, QSNET_INT_ALL);
	/**
	 *  启用设备
	 */
	qsnet_writel(priv, QSNET_REG_CTRL, QSNET_CTRL_ENABLE);

	/**
	 *  通知 Linux 网络层
	 */
	netif_carrier_on(ndev); 	// 表示链路可用，相当于网线已连接。
	netif_start_queue(ndev);	// 表示允许网络层开始往这个网卡发送数据包。
	return 0;
}

/**
 *  ip link set eth0 down --> qsnet_stop
 *  停止发包队列，关闭设备和中断，释放尚未完成的 TX skb，释放 RX buffer
 */
static int qsnet_stop(struct net_device *ndev)
{
	struct qsnet_priv *priv = netdev_priv(ndev);
	struct device *dev = &priv->pdev->dev;
	int i;

	netif_stop_queue(ndev);
	netif_carrier_off(ndev);

	/** 关闭设备中断和硬件  */
	qsnet_writel(priv, QSNET_REG_INT_MASK, 0);
	qsnet_writel(priv, QSNET_REG_CTRL, 0);
	// 释放 IRQ
	free_irq(priv->irq_vec, ndev);
	napi_disable(&priv->napi);

	// 清理尚未完成的 TX skb
	for (i = 0; i < QSNET_RING_SIZE; i++) {
		if (!priv->tx_skb[i])
			continue;
		dma_unmap_single(dev, priv->tx_dma[i], priv->tx_len[i],
				 DMA_TO_DEVICE);
		dev_kfree_skb(priv->tx_skb[i]);
		priv->tx_skb[i] = NULL;
	}

	qsnet_free_rx_buffers(priv);
	return 0;
}

static int qsnet_set_mac_address(struct net_device *ndev, void *addr)
{
	struct qsnet_priv *priv = netdev_priv(ndev);
	int ret;

	// 完成 MAC 地址合法性检查和 ndev->dev_addr 更新
	ret = eth_mac_addr(ndev, addr);
	if (ret)
		return ret;

	// 如果内核侧 MAC 地址已经更新成功，就把新的 MAC 地址写进硬件寄存器。
	qsnet_program_mac(priv);
	return 0;
}

static void qsnet_get_stats64(struct net_device *ndev,
			      struct rtnl_link_stats64 *stats)
{
	struct qsnet_priv *priv = netdev_priv(ndev);

	*stats = priv->stats;
}

enum {
	QSNET_STAT_TX_PACKETS,
	QSNET_STAT_TX_BYTES,
	QSNET_STAT_TX_DROPPED,
	QSNET_STAT_TX_ERRORS,
	QSNET_STAT_RX_PACKETS,
	QSNET_STAT_RX_BYTES,
	QSNET_STAT_RX_DROPPED,
	QSNET_STAT_RX_ERRORS,
	QSNET_STAT_TX_RING_FULL,
	QSNET_NUM_STATS,
};

static const char qsnet_stat_strings[][ETH_GSTRING_LEN] = {
	[QSNET_STAT_TX_PACKETS]   = "tx_packets",
	[QSNET_STAT_TX_BYTES]     = "tx_bytes",
	[QSNET_STAT_TX_DROPPED]   = "tx_dropped",
	[QSNET_STAT_TX_ERRORS]    = "tx_errors",
	[QSNET_STAT_RX_PACKETS]   = "rx_packets",
	[QSNET_STAT_RX_BYTES]     = "rx_bytes",
	[QSNET_STAT_RX_DROPPED]   = "rx_dropped",
	[QSNET_STAT_RX_ERRORS]    = "rx_errors",
	[QSNET_STAT_TX_RING_FULL] = "tx_ring_full",
};

static void qsnet_get_drvinfo(struct net_device *ndev,
                              struct ethtool_drvinfo *info)
{
	struct qsnet_priv *priv = netdev_priv(ndev);

	strscpy(info->driver, DRV_NAME, sizeof(info->driver));
	strscpy(info->version, "0.3", sizeof(info->version));
	strscpy(info->bus_info, pci_name(priv->pdev), sizeof(info->bus_info));
	info->n_stats = QSNET_NUM_STATS;

}

static u32 qsnet_get_link(struct net_device *ndev)
{
	struct qsnet_priv *priv = netdev_priv(ndev);

	return (qsnet_readl(priv, QSNET_REG_STATUS) & QSNET_STATUS_LINK_UP) ? 1 : 0;
}

static int qsnet_get_sset_count(struct net_device *ndev, int sset)
{
	if (sset == ETH_SS_STATS)
		return QSNET_NUM_STATS;
	return 0;
}

static void qsnet_get_strings(struct net_device *ndev, u32 sset, u8 *data)
{
	if (sset != ETH_SS_STATS)
		return;
	memcpy(data, qsnet_stat_strings, sizeof(qsnet_stat_strings));
}

static void qsnet_get_ethtool_stats(struct net_device *ndev,
				    struct ethtool_stats *stats, u64 *data)
{
	struct qsnet_priv *priv = netdev_priv(ndev);
	struct rtnl_link_stats64 *s = &priv->stats;

	data[QSNET_STAT_TX_PACKETS]   = s->tx_packets;
	data[QSNET_STAT_TX_BYTES]     = s->tx_bytes;
	data[QSNET_STAT_TX_DROPPED]   = s->tx_dropped;
	data[QSNET_STAT_TX_ERRORS]    = s->tx_errors;
	data[QSNET_STAT_RX_PACKETS]   = s->rx_packets;
	data[QSNET_STAT_RX_BYTES]     = s->rx_bytes;
	data[QSNET_STAT_RX_DROPPED]   = s->rx_dropped;
	data[QSNET_STAT_RX_ERRORS]    = s->rx_errors;
	data[QSNET_STAT_TX_RING_FULL] = priv->ring_full;
}

static const struct ethtool_ops qsnet_ethtool_ops = {
	.get_drvinfo = qsnet_get_drvinfo,
	.get_link    = qsnet_get_link,
	.get_sset_count    = qsnet_get_sset_count,
	.get_strings       = qsnet_get_strings,
	.get_ethtool_stats = qsnet_get_ethtool_stats,
};

static ssize_t ring_size_show(struct device *dev,
                              struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", QSNET_RING_SIZE);
}

static ssize_t queue_count_show(struct device *dev,
                                struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", 1);
}

static DEVICE_ATTR_RO(ring_size);
static DEVICE_ATTR_RO(queue_count);

static const struct net_device_ops qsnet_netdev_ops = {
	.ndo_open = qsnet_open,
	.ndo_stop = qsnet_stop,
	.ndo_start_xmit = qsnet_start_xmit,
	.ndo_set_mac_address = qsnet_set_mac_address,
	.ndo_validate_addr = eth_validate_addr,
	.ndo_get_stats64 = qsnet_get_stats64,
};

static int qsnet_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct net_device *ndev; // 内核眼中的网卡
	struct qsnet_priv *priv; // 驱动自己眼中的这块硬件
	u32 hw_id;
	u8 mac[ETH_ALEN];
	int err;

	/**
	 * 启用 PCI 设备内存空间
	 * ：打开PCI 设备的 MMIO 访问能力
	 * ：该接口需要手动管理，相比之下 dma设备驱动是自动管理
	 */
	// err = pci_enable_device_mem(pdev);
	// if (err)
	// 	return err;

	/** 
	 *  wzx: 使用自动管理的接口函数实现
	 *  启用 PCIe 设备
	 */
	err = pcim_enable_device(pdev);
	if(err) 
		return err;

	/**
	 *  申请 PCI BAR 资源
	 *  */ 
	// err = pci_request_regions(pdev, DRV_NAME);
	// if (err)
	// 	goto err_disable;


	/**
	 *  wzx
	 *  申请 BAR0 资源
	 */
	err = pcim_iomap_regions(pdev, BIT(0), DRV_NAME);
	if(err) 
		return err;
	
	/**
	 *  设置 DMA 地址能力
	 */
	err = dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(64));
	if (err)
		err = dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(32));
	if (err)
		return err;	
	// goto err_regions;
		

	/**
	 *  允许设备作为 PCI bus master 主动发起 DMA 访问
	 */
	pci_set_master(pdev);

	/**
	 * 分配一个以太网设备对象 (net_device)
	 */
	ndev = alloc_etherdev(sizeof(*priv));
	if (!ndev) {
		err = -ENOMEM;
		// goto err_regions;
		return err;
	}

	// 将网络设备挂到 PCI 设备下
	SET_NETDEV_DEV(ndev, &pdev->dev); 
	// 把 ndev 存到 PCI 设备私有数据里
	pci_set_drvdata(pdev, ndev);

	priv = netdev_priv(ndev);	
	priv->pdev = pdev;
	priv->ndev = ndev;
	spin_lock_init(&priv->lock);

	// 把 PCI BAR0 映射成内核虚拟地址
	// priv->bar0 = pci_iomap(pdev, 0, 0);
	// if (!priv->bar0) {
	// 	err = -ENOMEM;
	// 	goto err_free_netdev;
	// }

	// 把 PCI BAR0 映射成内核虚拟地址 wzx
	priv->bar0 = pcim_iomap_table(pdev)[0];

	hw_id = qsnet_readl(priv, QSNET_REG_ID);
	if (hw_id != QSNET_ID) {
		dev_err(&pdev->dev, "unexpected device id register 0x%08x\n",
			hw_id);
		err = -ENODEV;
		// goto err_iounmap;
		goto err_free_netdev;
	}

	
	/**
	 * 申请中断向量
	 * int pci_alloc_irq_vectors(struct pci_dev *dev,
	 * 							 unsigned int min_vecs,
	 *  						 unsigned int max_vecs,
	 * 							 unsigned int flags);
	 */
	err = pci_alloc_irq_vectors(pdev, 1, 1,
				    PCI_IRQ_MSI | PCI_IRQ_INTX);
	if (err < 0)
		goto err_free_netdev;
		// goto err_iounmap;
	
	priv->irq_vec = pci_irq_vector(pdev, 0); // wzx

	/**
	 *  分配 TX 描述符环 
	 *  priv->tx_ring: CPU/内核访问时使用的虚拟地址
	 *  priv->tx_ring_dma: 设备使用的DMA地址
	 */
	priv->tx_ring = dma_alloc_coherent(&pdev->dev,
					   sizeof(struct qsnet_desc) *
					   QSNET_RING_SIZE,
					   &priv->tx_ring_dma, GFP_KERNEL);
	if (!priv->tx_ring) {
		err = -ENOMEM;
		goto err_irq_vectors;
	}

	// 分配 RX 描述符环
	priv->rx_ring = dma_alloc_coherent(&pdev->dev,
					   sizeof(struct qsnet_desc) *
					   QSNET_RING_SIZE,
					   &priv->rx_ring_dma, GFP_KERNEL);
	if (!priv->rx_ring) {
		err = -ENOMEM;
		goto err_free_tx_ring;
	}

	// 读取或生成 MAC 地址
	mac[0] = qsnet_readl(priv, QSNET_REG_MAC_LO) & 0xff;
	mac[1] = (qsnet_readl(priv, QSNET_REG_MAC_LO) >> 8) & 0xff;
	mac[2] = (qsnet_readl(priv, QSNET_REG_MAC_LO) >> 16) & 0xff;
	mac[3] = (qsnet_readl(priv, QSNET_REG_MAC_LO) >> 24) & 0xff;
	mac[4] = qsnet_readl(priv, QSNET_REG_MAC_HI) & 0xff;
	mac[5] = (qsnet_readl(priv, QSNET_REG_MAC_HI) >> 8) & 0xff;

	if (!is_valid_ether_addr(mac))
		eth_hw_addr_random(ndev);
	else
		eth_hw_addr_set(ndev, mac);

	// 设置网络设备操作和 MTU/特性
	ndev->netdev_ops = &qsnet_netdev_ops;
	ndev->ethtool_ops = &qsnet_ethtool_ops;
        ndev->min_mtu = ETH_MIN_MTU;
	ndev->max_mtu = QSNET_MAX_FRAME - ETH_HLEN;
	ndev->features &= ~(NETIF_F_HW_CSUM | NETIF_F_SG | NETIF_F_TSO);
	/* 给这个网卡注册一个 NAPI 上下文，并指定 NAPI poll 函数是 qsnet_poll() */
	netif_napi_add(ndev, &priv->napi, qsnet_poll);

	// 注册网络设备
	err = register_netdev(ndev);
	if (err)
		goto err_del_napi;

	err = device_create_file(&ndev->dev, &dev_attr_ring_size);
	if (err)
		goto err_unregister_netdev;
	err = device_create_file(&ndev->dev, &dev_attr_queue_count);
	if (err)
		goto err_remove_ring_size;

	dev_info(&pdev->dev, "registered %s, mac=%pM\n",
		 ndev->name, ndev->dev_addr);
	return 0;

err_remove_ring_size:
	device_remove_file(&ndev->dev, &dev_attr_ring_size);
err_unregister_netdev:
	unregister_netdev(ndev);
err_del_napi:
	netif_napi_del(&priv->napi);
	goto err_free_rx_ring;
err_free_rx_ring:
	dma_free_coherent(&pdev->dev,
			  sizeof(struct qsnet_desc) * QSNET_RING_SIZE,
			  priv->rx_ring, priv->rx_ring_dma);
err_free_tx_ring:
	dma_free_coherent(&pdev->dev,
			  sizeof(struct qsnet_desc) * QSNET_RING_SIZE,
			  priv->tx_ring, priv->tx_ring_dma);
err_irq_vectors:
	pci_free_irq_vectors(pdev);
// err_iounmap:
	// pci_iounmap(pdev, priv->bar0);
err_free_netdev:
	free_netdev(ndev);
// err_regions:
// 	// pci_release_regions(pdev);
// err_disable:
	// pci_disable_device(pdev);
	return err;
}

static void qsnet_remove(struct pci_dev *pdev)
{
	struct net_device *ndev = pci_get_drvdata(pdev);
	struct qsnet_priv *priv;

	if (!ndev)
		return;

	priv = netdev_priv(ndev);
	device_remove_file(&ndev->dev, &dev_attr_queue_count);
	device_remove_file(&ndev->dev, &dev_attr_ring_size);
        unregister_netdev(ndev);
	netif_napi_del(&priv->napi);

	dma_free_coherent(&pdev->dev,
			  sizeof(struct qsnet_desc) * QSNET_RING_SIZE,
			  priv->rx_ring, priv->rx_ring_dma);
	dma_free_coherent(&pdev->dev,
			  sizeof(struct qsnet_desc) * QSNET_RING_SIZE,
			  priv->tx_ring, priv->tx_ring_dma);
	// pci_iounmap(pdev, priv->bar0);
	pci_free_irq_vectors(pdev);
	// pci_release_regions(pdev);
	// pci_disable_device(pdev);
	free_netdev(ndev);
}

static const struct pci_device_id qsnet_id_table[] = {
	{ PCI_DEVICE(QSNET_VENDOR_ID, QSNET_DEVICE_ID) },
	{ }
};
MODULE_DEVICE_TABLE(pci, qsnet_id_table);

static struct pci_driver qsnet_driver = {
	.name = DRV_NAME,
	.id_table = qsnet_id_table,
	.probe = qsnet_probe,
	.remove = qsnet_remove,
};

module_pci_driver(qsnet_driver);

MODULE_AUTHOR("WZX");
MODULE_DESCRIPTION("Quard Star PCIe Ethernet driver");
MODULE_LICENSE("GPL");
