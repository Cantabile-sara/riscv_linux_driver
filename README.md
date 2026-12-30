# riscv_linux_driver — v0.3

一个从零构建的 RISC-V 64 位嵌入式 Linux 实验平台：自定义 QEMU 板卡 → 第一段固件 → 设备树 → OpenSBI → Linux 6.18.3 + busybox initramfs → 自定义 PCIe 网卡驱动 → DHCP / ping 与 ethtool / sysfs 指标接口。

**当前版本 v0.3：Linux 启动链与自定义 PCIe 网卡链路全部打通。** 在 v0.2 进入 shell 的基础上，接入 QEMU `quard-star-net` 设备与 Linux PCI 网卡驱动，补齐设备树 ECAM 主机桥、BAR0 MMIO、coherent DMA、INTx + NAPI 收发路径，Guest 侧 DHCP 获取 `10.0.2.15/24` 并 `ping 10.0.2.2` 0% 丢包；驱动新增 `ethtool_ops`、`qs-ethtool` 用户态工具与 sysfs 只读属性。

> 本项目参考开源教程 [quard\_star\_tutorial](https://quard-star-tutorial.readthedocs.io/)。

---

## 一、版本路线图

| 版本                   | 状态    | 里程碑                                                  |
| -------------------- | ----- | ---------------------------------------------------- |
| v0.1-boot-understood | ✅ 已完成 | 启动链打通：设备树 + 真正跳进 OpenSBI，HART Count 8                |
| v0.2                 | ✅ 已完成 | Linux 6.18.3 + busybox initramfs 启动成功；排障文档固化；构建脚本参数化 |
| **v0.3**             | ✅ 当前  | 自定义 PCIe 网卡链路打通；ethtool / sysfs 指标接口                  |


v0.3 内部递进：

| 子版本    | 内容                                                       |
| ------ | -------------------------------------------------------- |
| v0.3.1 | 接入 `quard-star-net` 网卡链路与 DTS ECAM 主机桥，新增 `docs/NET_DATAFLOW.md` |
| v0.3.2 | 为网卡驱动添加 `ethtool_ops` 基本信息接口（`get_drvinfo` / `get_link`） |
| v0.3.3 | 通过 ethtool 暴露收发包与丢包统计，扩展 `qs-ethtool -i` / `-S` |
| v0.3.4 | 通过 sysfs 暴露 `ring_size` / `queue_count` 只读属性           |

变更详情见 `docs/CHANGELOG-v0.2.1.md`。

---

## 二、v0.3 实现了什么

在 v0.2 启动链与 shell 的基础上，接入自定义 PCIe 网卡设备与 Linux PCI 驱动，打通设备枚举、BAR 映射、coherent DMA 与中断收发链路，并完成 DHCP / ping 连通性与 ethtool / sysfs 指标接口：

### 2.1 自定义 PCIe 网卡与指标接口

- **设备与 ABI**：QEMU 10.2.0 中的 `quard-star-net` 设备与 Linux 驱动通过共享头文件 `driver/quard_star_net.h` 对齐（Vendor/Device `0x1234:0xabce`、BAR0 4KB MMIO、16 字节描述符、64 槽 TX/RX ring、OWN/DONE/EOP/ERR 位）。
- **DTS 与枚举**：`dts/quard_star_sbi.dts` 补 `pci@30000000`（`pci-host-ecam-generic`）主机桥与 `interrupt-map`（INTx → PLIC 32–35），Linux 枚举出 `0000:00:01.0` 并分配 BAR0 `0x40000000-0x40000fff`。
- **驱动主路径**：`driver/quard_star_net_drv.c` 使用 `pcim_*` devres 管理 PCI 资源，coherent DMA 分配描述符 ring，`start_xmit` / `irq_handler` / `poll` / `process_rx` 构成 NAPI 收发路径；`package.sh` 编译 `driver/*.ko` 并安装到 `/lib/modules/$(uname -r)/extra`。
- **网络连通**：`run.sh` 挂 `-netdev user,id=qsnet0` 与 `-device quard-star-net`，initramfs 内 `udhcpc` + `usr/share/udhcpc/default.script` 自动配置 `10.0.2.15/24` 与默认网关，`ping 10.0.2.2` 0% 丢包。
- **指标接口**：`ethtool_ops` 实现 `get_drvinfo` / `get_link` 及 `get_sset_count` / `get_strings` / `get_ethtool_stats`（9 项收发包、字节与丢包统计）；sysfs 只读属性 `ring_size` / `queue_count` 在 `probe` 创建、`remove` 逆序销毁。因 BusyBox 不含 `ethtool`，交叉编译最小用户态工具 `qs-ethtool` 放入 `initramfs/bin/`。
- 数据流与寄存器表见 `docs/NET_DATAFLOW.md`。

---

## 三、排障：v0.3 系统级问题定位

v0.3 把自定义网卡接到 Linux 的过程中，沉淀了三个可复用的系统级定位经验，并已固化进构建与验证流程：

1. **`insmod` 成功但无 `eth0`**：四层取证（QEMU 设备参数 → PCI 枚举 → DTS 节点 → 驱动 probe）定位到 `dts/quard_star_sbi.dts` 缺少 `pci@30000000` ECAM 主机桥与 `interrupt-map`。补齐后 Linux 枚举出 `0000:00:01.0: [1234:abce]`，BAR0 分配 `0x40000000-0x40000fff`，`eth0` 正常注册。
2. **`usr/gen_init_cpio: not found`**：该文件受 kbuild 条件分支控制，没有对应的 make 目标；改由 `gcc -O2 -o usr/gen_init_cpio usr/gen_init_cpio.c` 直接生成，并固化进 `package.sh`。
3. **镜像变大后搬运终点对账**：每次改动驱动或 initramfs 后，`./build.sh` 打印的 Image 搬运终点都要与 `lowlevelboot/startup.s` 中的 `li a2, 0x81c1f600` 比对；不一致会复现内核启动 panic。同时用 zlib 直接解包 Image 内的 initramfs 验证新文件确实嵌入，而不是只看 Image 字节数。

> 数据流与寄存器表见 `docs/NET_DATAFLOW.md`。

---

## 四、环境

- 系统：Ubuntu 22.04（虚拟机）
- 目标架构：RISC-V 64 位（rv64）
- QEMU：10.2.0，自行编译，安装在 `output/qemu/`
- OpenSBI：1.2
- Linux：6.18.3
- 交叉工具链：`/usr/bin/riscv64-linux-gnu-gcc` 11.4.0（Ubuntu 交叉工具链）
- 参考教程：[基于 QEMU RISC-V 从 0 开始构建嵌入式 Linux 系统](https://quard-star-tutorial.readthedocs.io/)

---

## 五、目录结构

```
riscv_linux_driver/
├── build.sh                 # 参数化构建：默认跳过 QEMU，合成 128MB fw.bin
├── run.sh                   # 启动：-M quard-star -m 1G -smp 8 -netdev user -device quard-star-net ...
├── package.sh               # 一键：编译内核 + driver/*.ko + 打包 initramfs + 生成 Image
├── docs/                    # 变更日志、排障、数据流与验证文档
│   ├── CHANGELOG-v0.2.1.md
│   ├── DEBUG_CASE_01.md
│   ├── NET_DATAFLOW.md
│   └── images/
├── driver/                  # 自定义 PCI 网卡 / DMA / 字符设备驱动与共享 ABI
│   ├── quard_star_net.h
│   ├── quard_star_net_drv.c
│   └── Makefile
├── linux-6.18.3/.config     # 内核配置证据（源码树不入库）
├── initramfs/               # busybox 根文件系统 + /init 脚本 + 网络工具
│   ├── init
│   ├── bin/qs-ethtool
│   └── usr/share/udhcpc/default.script
├── qemu-10.2.0/             # QEMU 10.2.0 源码（含自定义板卡与网卡设备）
│   ├── hw/riscv/quard_star.c
│   ├── hw/net/quard_star_net.c
│   └── include/hw/riscv/quard_star.h
├── opensbi-1.2/             # OpenSBI 1.2 源码
│   └── platform/quard_star/
├── dts/                     # 设备树源码
│   └── quard_star_sbi.dts   # CPU / UART / PLIC / CLINT / pci@30000000 / memory / chosen bootargs
├── lowlevelboot/            # 第一段固件源码
│   ├── startup.s            # 搬运 OpenSBI / DTB / Image 到 DDR 并跳转
│   └── boot.lds
├── output/                  # 编译产物（不入库）
│   └── fw/fw.bin            # 128MB Flash 镜像（BL1 + DTB + OpenSBI + Image）
├── build/                   # 内核编译产物（不入库）
│   └── Image
└── README.md
```

---

## 六、编译、运行与验证

```bash
cd ~/quard_star
./package.sh        # 生成带 initramfs 的 Linux Image
./build.sh          # 默认安全模式：跳过 QEMU，编译固件并合成 128MB fw.bin
./run.sh            # 启动
```

查看全部用法与产物路径：`./build.sh --help`。

> **日常迭代注意**：`./build.sh` 默认不重编 QEMU，可安全重复执行；`./build.sh --full` 会重新编译并安装 QEMU（当前脚本指向 `qemu-6.0.0`，仅用于干净环境首次构建，日常不要执行）。若只改了内核 / initramfs，也可直接 `dd of=output/fw/fw.bin bs=1k conv=notrunc seek=4K if=build/Image` 更新固件；若改了 FSBL（`startup.s`），还需重编 BL1 并 `seek=0` 写回。

成功现象（v0.3 验收标志）：

```
OpenSBI v1.2
Platform HART Count : 8
[    0.000000] Linux version 6.18.3 ...
[    0.163188] smp: Brought up 1 node, 8 CPUs
[    1.203232] Run /init as init process
=======================================
  Quard Star Linux is running!
=======================================
~ #
```

进入 shell 后验证（以下命令均在 QEMU `~ #` 执行）：

```sh
ls /                                          # bin dev proc sys ...
cat /proc/cpuinfo | grep processor | wc -l    # 8
uname -a                                      # Linux ... 6.18.3
insmod /lib/modules/$(uname -r)/extra/quard_star_net_drv.ko
ip link set eth0 up
udhcpc -i eth0 -n -q
ping -c 20 10.0.2.2                           # 0% packet loss
qs-ethtool -i eth0 | grep n_stats             # n_stats: 9
qs-ethtool -S eth0                            # 9 项统计
cat /sys/class/net/eth0/ring_size             # 64
cat /sys/class/net/eth0/queue_count           # 1
```

退出 QEMU：`Ctrl+A`，松开，再按 `X`。若 `make -j16` 内存不足，改成 `-j$(nproc)` 或 `-j2`。

---

## 七、分支与版本管理

- **master**：稳定版本分支，当前与 develop 同步至 **v0.3**；v0.3 全部提交验证完成后合入并打汇总 tag。
- **develop**：日常开发分支，v0.3（`v0.3.1`–`v0.3.4`）已在此完成。
- **tag**：`v0.1`、`v0.2`、`v0.3`。
