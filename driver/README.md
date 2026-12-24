# Quard Star PCIe DMA 驱动（工程化版最小骨架）

## 设备侧（QEMU）

`qemu-10.2.0/hw/misc/quard_star_dma.c` 目前支持：

- **BAR0 MMIO 寄存器**
  - `REG_STATUS/REG_CONTROL/REG_DMA_SRC/REG_DMA_DST/REG_DMA_LEN/REG_DMA_CMD`
  - `REG_INT_STATUS`：bit0 表示 DONE pending
  - `REG_INT_ACK`：写 1 清 DONE pending，同时对 INTx 回退会撤销中断线
- **中断**
  - 优先 **MSI**（若 host/guest 支持）
  - 否则回退 **INTx**（`PCI_INTERRUPT_PIN=INTA#`）
- **DMA 完成异步化**
  - 写 `REG_DMA_CMD=1` 后进入 BUSY
  - 经过短延迟后完成搬运，置 DONE，置 `INT_STATUS` 并触发中断

## 驱动侧（Linux）

`driver/quard_star_dma_drv.c` 目前实现：

- `probe()` 只做资源初始化（enable、BAR0 映射、IRQ vector 申请/注册）
- 注册 `/dev/quard-star-dma`
- `ioctl(QS_DMA_IOCTL_SUBMIT)`：
  - 编程寄存器并触发 DMA
  - `wait_for_completion_timeout()` 等待中断完成（默认 2s 超时）
  - IRQ handler 中读取 `INT_STATUS`，写 `INT_ACK` 清中断，`complete()` 唤醒等待者
- 中断类型：`pci_alloc_irq_vectors(..., PCI_IRQ_ALL_TYPES)`，自动选择 MSI 或 INTx

## 用户态测试

`driver/qs_dma_test.c` 目前只是接口占位，用于验证 ioctl/等待/中断链路。

> 现阶段 `QS_DMA_IOCTL_SUBMIT` 的 `src/dst` 期望是设备可见的 DMA 地址。下一步建议扩展：
> - 驱动分配 coherent buffer，并通过 ioctl 返回 DMA 地址；
> - 或实现 `mmap()` 把 buffer 暴露给用户态（更像真实项目）。

## 如何放进 BusyBox/rootfs（推荐做法：模块 .ko + insmod/modprobe）

BusyBox 是用户态工具集，不能把内核驱动“编译进 BusyBox”。正确流程是：

- **编译模块**（在 `driver/` 下）：
  - `make`：同时生成 `quard_star_dma_drv.ko` 与 `my_test_dev.ko`

- **安装到你的 rootfs**（假设你的 BusyBox 根文件系统目录是 `$ROOTFS`）：
  - `make install INSTALL_MOD_PATH=$ROOTFS`

- **启动后加载模块**（在 guest 里）：
  - 若有 `insmod`（BusyBox 常见）：`insmod /lib/modules/$(uname -r)/extra/my_test_dev.ko`
  - 或把模块放到标准目录后执行 `depmod -a` 再 `modprobe my_test_dev`（需要 rootfs 里有 `depmod/modprobe`，不一定默认包含）

如果你用的是 **initramfs**：

- 把 `.ko` 放进你打包 initramfs 的目录树里（例如 `$ROOTFS/lib/modules/...`），重新打包 `cpio.gz`，QEMU 启动时用 `-initrd` 指向它。

## driver 目录编译产物太乱怎么办

- **推荐**：以后用 `make distclean`，并且已添加 `driver/.gitignore` 忽略 `.cmd/.mod.c/.tmp_versions/` 等 Kbuild 产物。

