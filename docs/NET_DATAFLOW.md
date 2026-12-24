## 1. 设备与驱动的 ABI

### 1.1 PCI 身份与 BAR0

| 项                     | 值                  | 依据                                                                                              |
| --------------------- | ------------------ | ----------------------------------------------------------------------------------------------- |
| Vendor ID / Device ID | `0x1234:0xabce`    | `quard_star_net.h:7–8`，驱动 `qsnet_id_table[]:768` 用 `PCI_DEVICE()` 匹配                            |
| 设备类                   | `0x020000` 网络控制器   | 实测 `pci 0000:00:01.0: [1234:abce] type 00 class 0x020000`                                       |
| BAR0                  | 4KB MMIO（`0x1000`） | 实测 `BAR 0 [mem 0x40000000-0x40000fff]: assigned`                                                |
| 中断                    | 1 个向量，实测走 INTx  | `pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_MSI \| PCI_IRQ_INTX)`（第 658 行）允许两种；本板 DTS 无 MSI 节点，实际经 `pci_set_irq()` 走 INTx → PLIC 32–35 |

**为什么抽公共头文件 `quard_star_net.h`**：它是 QEMU 设备模型（`hw/net/quard_star_net.c`）与 Linux 驱动（`quard_star_net_drv.c`）之间的 **ABI 合同**。寄存器偏移、bit 定义、描述符结构两边必须逐字节一致；若各自手写常量，任何一边改了偏移都会造成读写错位，且极难定位。

probe 时会读 `QSNET_REG_ID` 校验魔数 `0x51534e54`（"QSNT"），不匹配打印 `unexpected device id register ...` 并返回 `-ENODEV`（`quard_star_net_drv.c:640–647`；QEMU 侧 `qsnet_mmio_read:337–338` 直接返回 `QSNET_ID`）。

### 1.2 描述符结构 `struct qsnet_desc`（16 字节）

```c
struct qsnet_desc {
    __le64 addr;    // 偏移 0：数据 buffer 的 DMA（Guest 物理）地址
    __le32 len;     // 偏移 8：TX 为待发包长；RX 由设备写回实际收包长
    __le16 flags;   // 偏移 12：OWN=bit0, EOP=bit1
    __le16 status;  // 偏移 14：DONE=bit0, ERR=bit1（设备写回）
};
```

`__le*` 明确小端字节序；QEMU 侧 `typedef struct QEMU_PACKED QsNetDesc`（`quard_star_net.c:72–76`）保证逐字节布局一致。`QSNET_RING_SIZE = 64`，`QSNET_RING_MASK = 63`（用 `& 63` 代替 `% 64` 回绕），`QSNET_RX_BUF_SIZE = 2048`。

**注意一处两侧常量差异**：`QSNET_MAX_FRAME` 在驱动侧 `quard_star_net.h:50` 是 **1536**，在 QEMU 侧 `quard_star_net.c:69` 是 **2048**。驱动用 1536 限制最大发送帧（`qsnet_start_xmit:336` 超长丢弃）并据此算 `ndev->max_mtu = 1536 - 14 = 1522`；QEMU 侧用 2048 定义 `uint8_t frame[QSNET_MAX_FRAME]` 接收缓冲（`qsnet_process_tx:217`），并有 `len = MIN(desc.len, sizeof(frame))` 兜底，所以驱动发来的帧不会溢出设备缓冲。这不是 bug，但面试若问"两边 ABI 完全一样吗"，要能指出这一处。

### 1.3 OWN / DONE 所有权交接协议

| 方向 | 谁置 `OWN`                                                           | 谁清 `OWN`                | `OWN=0 && DONE=1` 的含义 |
| -- | ------------------------------------------------------------------ | ----------------------- | --------------------- |
| TX | 驱动填完 `addr/len/status` 并 `dma_wmb()` 后置 `OWN\|EOP`，再写 `TX_TAIL` 门铃 | 设备处理完清 `OWN`、置 `DONE`（无效描述符置 `DONE\|ERR`） | 设备已发完，驱动可回收 skb（`ERR` 则计入 `tx_errors`） |
| RX | `qsnet_open` 预铺时直接置 `OWN`（设备尚未 ENABLE）；`qsnet_process_rx` 回填新 skb 时 `dma_wmb()` 后置 `OWN` | 设备写入数据后清 `OWN`、置 `DONE` | 有新包到达，驱动可收并交协议栈       |

**内存屏障**：置 `OWN` 前必须 `dma_wmb()`（`qsnet_start_xmit:389`、`qsnet_process_rx:234` 正常回填、`:243` `recycle_old` 分支），保证 `addr/len` 先对设备可见，否则设备可能先看到 `OWN` 而读到旧 DMA 地址。

---

## 2. BAR0 寄存器表

| 偏移     | 名称                     | 宽度 | 驱动访问   | 作用                                                                |
| ------ | ---------------------- | -- | ------- | ----------------------------------------------------------------- |
| `0x00` | `QSNET_REG_ID`         | 32 | R       | 魔数 `0x51534e54`（"QSNT"），probe 校验                                  |
| `0x04` | `QSNET_REG_VERSION`    | 32 | R       | `0x00010000`                                                      |
| `0x08` | `QSNET_REG_CTRL`       | 32 | W/R     | `ENABLE=bit0` 启动；`RESET=bit1` 复位内部状态                              |
| `0x0c` | `QSNET_REG_STATUS`     | 32 | R       | `LINK_UP=bit0`、`ENABLED=bit1`                                     |
| `0x10` | `QSNET_REG_MAC_LO`     | 32 | W/R     | MAC 前 4 字节，小端 packed                                              |
| `0x14` | `QSNET_REG_MAC_HI`     | 32 | W/R     | MAC 后 2 字节                                                        |
| `0x20` | `QSNET_REG_TX_BASE`    | 64 | W       | TX ring DMA 基址（`writeq`）                                          |
| `0x28` | `QSNET_REG_TX_LEN`     | 32 | W       | TX ring 长度（64），写时清零 head/tail                                     |
| `0x2c` | `QSNET_REG_TX_HEAD`    | 32 | R       | 设备下一个要处理的 TX desc 下标                                              |
| `0x30` | `QSNET_REG_TX_TAIL`    | 32 | W       | **门铃**：驱动推进生产者指针，写后设备立即 `qsnet_process_tx()`                      |
| `0x40` | `QSNET_REG_RX_BASE`    | 64 | W       | RX ring DMA 基址（`writeq`）                                          |
| `0x48` | `QSNET_REG_RX_LEN`     | 32 | W       | RX ring 长度（64），写时清零 head/tail                                     |
| `0x4c` | `QSNET_REG_RX_HEAD`    | 32 | R       | 设备下一个要写的 RX desc 下标                                               |
| `0x50` | `QSNET_REG_RX_TAIL`    | 32 | W       | 驱动通知消费进度（`qsnet_open` 初始化为 63）                                    |
| `0x60` | `QSNET_REG_INT_STATUS` | 32 | **W1C** | 读中断 pending；**写 1 清对应位**（`TX=bit0, RX=bit1, LINK=bit2`）           |
| `0x64` | `QSNET_REG_INT_MASK`   | 32 | W       | 中断使能位，1 表示允许；`qsnet_update_irq()` 按 `status & mask` 决定 pending，本板走 `pci_set_irq()`（INTx） |

**关于「驱动访问」列**：QEMU 侧 `qsnet_mmio_read`（333–378）对全部 16 个寄存器都返回值，`qsnet_mmio_write`（379–446）处理其中 11 个；真正只读的只有 `ID`、`VERSION`、`STATUS`、`TX_HEAD`、`RX_HEAD` 这 5 个。表中写的是**驱动实际用法**（例如 `TX_BASE` 驱动只写，但读也合法），不要把「W」理解成硬件不可读。

**两个必须标注的语义**：

- `INT_STATUS` 是 **write-1-to-clear**：可读（返回 pending 位），写 1 清对应位。QEMU 侧 `qsnet_mmio_write:432–434` 为 `s->int_status &= ~(uint32_t)val`，随后 `qsnet_update_irq(s)`；驱动 `qsnet_irq_handler:288/293` 先读再写回 `status`，写 0 清不掉会引发中断风暴。
- `TX_TAIL` 是主动触发发送的门铃：QEMU 侧 `qsnet_mmio_write:411–415` 收到写入即调用 `qsnet_process_tx()`；此外 `CTRL` 写入 `QSNET_CTRL_ENABLE` 时（392）也会调用一次 `qsnet_process_tx()`。不过在 `qsnet_open` 的实际顺序里，此时 `TX_TAIL` 刚被初始化为 0（462），`tx_head == tx_tail == 0`，所以这一轮 `while` 不成立、不会真的发包。

---

## 3. 发包路径（Guest → QEMU 网络后端）

```mermaid
sequenceDiagram
    participant Stack as Linux 协议栈
    participant Tx as qsnet_start_xmit()
    participant Ring as TX ring (coherent DMA)
    participant Qemu as QEMU qsnet_process_tx()
    participant Net as QEMU -netdev user
    participant Plic as PLIC (INTx)
    participant Irq as qsnet_irq_handler()

    Stack->>Tx: ndo_start_xmit(skb)
    Note over Tx: skb->len > 1536 → tx_dropped++ 丢弃<br/>否则 max(skb->len, ETH_ZLEN) + skb_put_padto
    Note over Tx: spin_lock_irqsave + qsnet_clean_tx() 先回收
    Note over Tx: (tx_prod+1)&63 == (tx_cons&63) ?<br/>ring 满 → netif_stop_queue + 返回 NETDEV_TX_BUSY
    Tx->>Ring: dma_map_single(DMA_TO_DEVICE)<br/>填 addr/len/status=0 → dma_wmb() → flags=OWN|EOP
    Tx->>Qemu: writel(TX_TAIL, tx_prod & 63) 【门铃】
    Note over Tx: 将满则 netif_stop_queue，解锁返回 NETDEV_TX_OK
    Qemu->>Ring: qsnet_read_desc(tx_head) 检查 OWN
    alt desc.addr 非空且 len >= ETH_HLEN
        Qemu->>Ring: pci_dma_read(desc.addr, frame, len)
        Qemu->>Net: qemu_send_packet(frame, len)
        Qemu->>Ring: 清 OWN、置 DONE 写回，tx_head++
    else 无效描述符
        Qemu->>Ring: 清 OWN、置 DONE|ERR 写回，tx_head++
    end
    Qemu->>Plic: completed → qsnet_raise_irq(QSNET_INT_TX)<br/>→ qsnet_update_irq → pci_set_irq (INTx)
    Plic->>Irq: PLIC IRQ 32–35
    Irq->>Qemu: readl(INT_STATUS) 再 writel(INT_STATUS, status) 【W1C】
    Irq->>Tx: spin_lock + qsnet_clean_tx()
    Tx->>Ring: 看 DONE → dma_unmap_single(DMA_TO_DEVICE)<br/>清描述符，tx_cons++
    Note over Tx: ERR? tx_errors++ / dev_kfree_skb_any<br/>否则 tx_packets++、tx_bytes += skb->len、dev_consume_skb_any
    Tx->>Stack: netif_queue_stopped 且非满 → netif_wake_queue()
```

**逐段对应源码**：

1. **驱动准备**（`quard_star_net_drv.c:323–402`）：`skb->len > QSNET_MAX_FRAME(1536)` 丢弃并 `tx_dropped++`（336–340）；否则 `len = max_t(u32, skb->len, ETH_ZLEN)` + `skb_put_padto` 补以太网最小帧 60 字节（347–350）；持 `spin_lock_irqsave` 后先 `qsnet_clean_tx()` 回收已完成槽位（354）；判满 `next = (tx_prod + 1) & 63 == (tx_cons & 63)` → `netif_stop_queue()` + `NETDEV_TX_BUSY`（360–365）；`dma_map_single(..., DMA_TO_DEVICE)`（373，失败则 `tx_dropped++` 并释放 skb，375–381）；填 descriptor、`cpu_to_le*` 转小端、`dma_wmb()`、`flags = OWN | EOP`（382–390）；`tx_prod++`，写 `QSNET_REG_TX_TAIL` 门铃（394–395），将满时 `netif_stop_queue()`（397–398）。
2. **设备消费**（`quard_star_net.c:214–261`）：由 `TX_TAIL` 写入（415）或 `CTRL` 写入 `QSNET_CTRL_ENABLE`（392）触发；前置检查 `qsnet_enabled && tx_base && tx_len`（220）；`while (s->tx_head != s->tx_tail)` 遍历；`qsnet_read_desc()`（230→149）用 `pci_dma_read()` 读 ring 并检查 `OWN`；`len = MIN(desc.len, sizeof(frame))`，`!desc.addr || len < ETH_HLEN` 时只置 `DONE|ERR`（235–239），否则 `pci_dma_read(desc.addr, frame, len)`（241）读包、`qemu_send_packet()`（242）送后端并置 `DONE`；`qsnet_write_desc()` 写回并推进 `tx_head`（248–250）；仅当本轮 `completed` 为真才 `qsnet_raise_irq(QSNET_INT_TX)`（256–259）。
3. **驱动回收**（`quard_star_net_drv.c:126–169`）：`while (tx_cons != tx_prod)` 扫 `DONE`；`dma_unmap_single(..., DMA_TO_DEVICE)`（139）；`ERR` 时 `tx_errors++` + `dev_kfree_skb_any`，成功时 `tx_packets++`、`tx_bytes += skb->len`（148–149）+ `dev_consume_skb_any`（141–151）；清槽位、`tx_cons++`（153–161）；最后仅当 `netif_queue_stopped()` 且 ring 不再满时 `netif_wake_queue()`（164–168）。

---

## 4. 收包路径（QEMU 网络后端 → Linux 协议栈）

```mermaid
sequenceDiagram
    participant Net as QEMU -netdev user
    participant Qemu as QEMU qsnet_receive()
    participant Ring as RX ring (Guest DMA)
    participant Plic as PLIC (INTx)
    participant Irq as qsnet_irq_handler()
    participant Clean as qsnet_clean_tx()
    participant Poll as qsnet_poll() / qsnet_process_rx()
    participant Stack as Linux 协议栈

    Note over Ring: qsnet_open 预铺 64 个 skb<br/>dma_map_single(DMA_FROM_DEVICE)，填 desc + OWN<br/>配置 TX/RX ring、RX_TAIL=63、INT_STATUS/MASK=ALL、CTRL_ENABLE
    Net->>Qemu: 后端收到以太网帧
    Qemu->>Ring: qsnet_read_desc(rx_head) 检查 OWN/addr/len
    Qemu->>Ring: pci_dma_write(desc.addr, buf, len)
    Qemu->>Ring: desc.len=len, 清 OWN, 置 DONE, rx_head++
    Qemu->>Plic: qsnet_raise_irq(QSNET_INT_RX)<br/>→ qsnet_update_irq → pci_set_irq (INTx)
    Plic->>Irq: PLIC IRQ 32–35
    Irq->>Qemu: readl(INT_STATUS) 再 writel(INT_STATUS, status) 【W1C】
    alt status & QSNET_INT_TX
        Irq->>Clean: spin_lock_irqsave + qsnet_clean_tx()
    end
    alt status & QSNET_INT_RX
        Irq->>Qemu: writel(INT_MASK, LINK|TX) 临时屏蔽 RX
        Irq->>Poll: napi_schedule_irqoff(&priv->napi)
    end
    Note over Poll: work_done < budget
    Poll->>Ring: 检查 DONE，校验 ERR / len∈[1,2048]
    Poll->>Ring: 先分配新 skb + dma_map_single(DMA_FROM_DEVICE)<br/>成功才 dma_unmap_single 旧 skb
    Poll->>Stack: skb_put + eth_type_trans + napi_gro_receive
    Poll->>Ring: 回填新 desc + dma_wmb() + OWN，rx_cons++
    Poll->>Qemu: writel(RX_TAIL, rx_cons & 63)
    Note over Poll: work_done < budget → napi_complete_done<br/>writel(INT_MASK, QSNET_INT_ALL) 重开中断
```

**逐段对应源码**：

1. **预铺 buffer**（`qsnet_alloc_rx_buffers`，84–124 行，`qsnet_open:437` 调用）：循环 64 次 `netdev_alloc_skb_ip_align()` → `dma_map_single(..., DMA_FROM_DEVICE)` → 填 `rx_ring[i]` 的 `addr/len/flags=OWN`。不预铺则设备收包时无处可写。注意这里直接置 `OWN` 没有 `dma_wmb()`，而中断后的 `qsnet_process_rx` 回填新 desc 时有 `dma_wmb()`（234 行）——因为预铺发生在设备 `CTRL_ENABLE`（477）之前。`qsnet_open` 后续依次配置 `CTRL_RESET`(455) → `qsnet_program_mac`(456) → TX_BASE/LEN/TAIL=0(459–462) → RX_BASE/RX_LEN/RX_TAIL=63(465–468) → `INT_STATUS=ALL`/`INT_MASK=ALL`(472–473) → `CTRL_ENABLE`(477) → `netif_carrier_on`/`netif_start_queue`(482–483)。
2. **设备写入**（`quard_star_net.c:277–311`）：`qsnet_can_receive()`（266–271）检查 `qsnet_enabled(s) && s->rx_base && s->rx_len`（`qsnet_enabled` 判 `ctrl & QSNET_CTRL_ENABLE`，112–115）；`qsnet_read_desc`（292）取 `rx_head` 处 desc，检查 `OWN && desc.addr && desc.len`（293）；`len = MIN(size, desc.len)`（296）；`pci_dma_write(pdev, desc.addr, buf, len)`（299）；写回 `len`、清 `OWN`、置 `DONE` 并推进 `rx_head`（301–306）；`qsnet_raise_irq(QSNET_INT_RX)`（308）。
3. **硬中断上半部**（`quard_star_net_drv.c:282–321`）：读 `INT_STATUS`（288）→ 写回 `status` 清中断（293）；`QSNET_INT_TX` 持 `spin_lock_irqsave` 调 `qsnet_clean_tx()`（295–300）；`QSNET_INT_RX` 时写 `INT_MASK = LINK|TX` 临时屏蔽 RX 中断并 `napi_schedule_irqoff()`（303–307）；`QSNET_INT_LINK` 时按 `STATUS_LINK_UP` 调 `netif_carrier_on/off`（310–314）。
4. **NAPI 批量收包**（`qsnet_poll:257–277` → `qsnet_process_rx:171–251`）：当前 `qsnet_poll` 里 `qsnet_clean_tx` 相关三行被注释（261–265），只做 RX；`work_done < budget` 内遇 `!DONE` 退出；校验 `status & ERR`、`len==0 || len>QSNET_RX_BUF_SIZE(2048)`；**先分配新 skb 并映射**（201–211）成功才解旧映射（214），失败或其他错误走 `recycle_old`（241–247，这里也有 `dma_wmb()`，243）；`skb_put` + `eth_type_trans` + `napi_gro_receive()`（216–218）；累加 `priv->stats.rx_packets/rx_bytes`（223–224）；回填新 desc、`dma_wmb()` 置 `OWN`（226–234）；写 `QSNET_REG_RX_TAIL = rx_cons & 63`（249）；`work_done < budget` 时 `napi_complete_done()` 并恢复 `INT_MASK = QSNET_INT_ALL`（271–273）。

---

## 5. 关键机制小结

| 机制                               | 为什么                                                                                                                           |
| -------------------------------- | ----------------------------------------------------------------------------------------------------------------------------- |
| TX ring 留一个空槽                    | `tx_prod == tx_cons` 是空判据；留一空槽后才能用 `(tx_prod+1)&63 == (tx_cons&63)` 区分满与空                                                     |
| `dma_wmb()`                      | 保证 `addr/len/status` 先对设备可见，再置 `OWN`；避免设备读到旧 DMA 地址                                                                           |
| coherent ring vs streaming skb   | ring 被 CPU/设备频繁双向读写，用 `dma_alloc_coherent()`（`qsnet_probe:670/680`）免每次同步；skb 一次性，用 `dma_map_single()`/`dma_unmap_single()` 配对 |
| NAPI 而非中断里直接收                    | 高包率下每包一次硬中断会打满 CPU；上半部极短，下半部软中断批量 `poll`，受 `budget` 限制                                                                        |
| `INT_STATUS` 写 1 清               | QEMU 侧 W1C 语义；写 0 清不掉，会中断风暴                                                                                                   |
| `pci_set_master` + `dma_set_mask_and_coherent` | 允许设备作为 bus master 发起 DMA；先试 `DMA_BIT_MASK(64)` 失败退 32 位（`qsnet_probe:597–608`）                                   |
| devres `pcim_*`                  | `pcim_enable_device` / `pcim_iomap_regions` 在设备 detach 时自动回滚，省去手写错误路径                                                         |

---
