#ifndef _QUARD_STAR_NET_H
#define _QUARD_STAR_NET_H

#include <linux/bits.h>
#include <linux/types.h>

#define QSNET_VENDOR_ID      0x1234
#define QSNET_DEVICE_ID      0xabce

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

#define QSNET_RING_SIZE      64
#define QSNET_RING_MASK      (QSNET_RING_SIZE - 1)
#define QSNET_RX_BUF_SIZE    2048
#define QSNET_MAX_FRAME      1536

struct qsnet_desc {
	__le64 addr;
	__le32 len;
	__le16 flags;
	__le16 status;
};

#endif
