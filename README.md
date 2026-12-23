# riscv_linux_driver — v0.2

一个从零构建的 RISC-V 64 位嵌入式 Linux 实验平台：自定义 QEMU 板卡 → 第一段固件 → 设备树 → OpenSBI → Linux 6.18.3 + busybox initramfs → 交互式 shell。

**当前版本 v0.2：Linux 内核成功启动并进入 shell。** `./run.sh` 后串口依次出现 OpenSBI 1.2 logo、Linux 6.18.3 启动日志、8 核全部上线，最终执行 `/init` 进入 busybox shell（`~ #`）。从"一块空板卡"到"能跑命令的 Linux 系统"整条链路全部打通。

> 本项目参考开源教程 [quard\_star\_tutorial](https://quard-star-tutorial.readthedocs.io/)。

---

## 一、版本路线图

| 版本                   | 状态    | 里程碑                                                  |
| -------------------- | ----- | ---------------------------------------------------- |
| v0.1-boot-understood | ✅ 已发布 | 启动链打通：设备树 + 真正跳进 OpenSBI，HART Count 8                |
| **v0.2**             | ✅ 当前  | Linux 6.18.3 + busybox initramfs 启动成功；排障文档固化；构建脚本参数化 |
| v0.3                 | 计划中   | 字符设备驱动 + 内核模块 + 调试/跟踪手段                              |

v0.2 内部按三个提交递进：

| 子版本    | 内容                                   |
| ------ | ------------------------------------ |
| v0.2.1 | Linux 内核与 initramfs 启动链打通，进入 shell   |
| v0.2.2 | 新增内核启动排障文档 `docs/DEBUG_CASE_01.md`   |
| v0.2.3 | `build.sh` 参数化，默认跳过 QEMU、固定 128MB 固件 |

变更详情见 `CHANGELOG-v0.2.1.md`。

---

## 二、v0.2 实现了什么

在 v0.1 的启动链基础上，接入了完整的 Linux 内核与根文件系统，并打通了从 OpenSBI 到 shell 的最后一跳。分七部分：

### 2.1 Linux 6.18.3 内核

- 交叉编译 `linux-6.18.3`（`riscv64-linux-gnu-gcc` 11.4.0），基于 `arch/riscv/configs/defconfig`，用 `scripts/config` 增补关键项：`BLK_DEV_INITRD`（initramfs 支持）、`SMP` + `NR_CPUS=8`（8 核）、`PCI` / `NETDEVICES`（为后续网络设备驱动预留）。
- 内核配置证据保留在 `linux-6.18.3/.config`（仅此文件入库，源码树不入库）。
- 产物 `build/Image`（约 26 MB，含内嵌 initramfs）。

### 2.2 busybox 根文件系统 + initramfs

- 静态编译 busybox（同内核交叉工具链），生成 `bin` / `sbin` / `usr/bin` / `usr/sbin` 下 402 个符号链接。
- 编写 `/init` 脚本：挂载 `proc` / `sysfs` / `devtmpfs` / `tracefs` / `devpts`，打印启动横幅，最后 `exec setsid cttyhack /bin/sh` 进入 shell。
- 用 `cpio` 打包为 `initramfs.cpio.gz`，通过 `CONFIG_INITRAMFS_SOURCE` 在编译期嵌入内核 Image。
- `package.sh` 把"编译内核 → 打包 initramfs → 生成 Image"固化为一键脚本。

### 2.3 FSBL 升级：新增 Linux 镜像搬运

- `lowlevelboot/startup.s` 在原有搬运 OpenSBI / DTB 的基础上，新增一段把 Linux Image 从 Flash `0x20400000` 搬到 DDR `0x80200000` 的 `load_data` 调用。
- 搬运终点按 Image 实际大小计算（`0x80200000 + Image Size`），确保 `.data` 段尾部完整进入 DDR——这一点是启动能否成功的关键（见第三节）。
- 跳转前把 `a1`（DTB 地址）改为 `0x84000000`，交给 OpenSBI。

### 2.4 OpenSBI 与 QEMU 升级

- OpenSBI 升级到 1.2，`FW_JUMP_ADDR` 编译期写死为 `0x80200000`（下一跳内核入口）。
- QEMU 升级到 10.2.0，适配 128MB Flash 镜像（`output/fw/fw.bin`）。

### 2.5 设备树与启动参数

- `dts/quard_star_sbi.dts` 的 `chosen` 节点加入启动参数：  
  `bootargs = "earlycon=uart8250,mmio,0x10000000,115200n8 console=ttyS0"`。
- `earlycon` 用 `mmio` 而非 `mmio32`（后者每字符写 4 次，串口输出乱码），保证内核早期 printk 可见。

### 2.6 排障文档（v0.2.2）

- `docs/DEBUG_CASE_01.md` 完整记录内核启动失败的分层定位过程，附 gdb / Oops 寄存器等现场截图（`docs/images/`）。

### 2.7 构建脚本参数化（v0.2.3）

- `build.sh` 从"一次性全量脚本"改为默认安全、可传参：
  - `./build.sh` 默认跳过 QEMU 重编，只增量编译 BL1 / OpenSBI / DTB 并合成固件，避免覆盖已验证的 QEMU；
  - Flash 大小常量化 `FLASH_SIZE_MB=128`，修复原来重跑会把 128MB `fw.bin` 重置成 32MB 截断内核的问题；
  - `./build.sh --help` 打印全部用法与产物路径，`./build.sh --full` 保留干净环境全量构建入口；
  - 创建固件前检查 `build/Image` 是否存在且非空，并打印搬运终点供与 `startup.s` 对账；
  - `set -euo pipefail` 严格模式，任一步失败立即停止，不产出损坏固件。

---

## 三、排障：一个根因解释两个 panic

启动调试中先后出现两个内核 panic，最终定位为同一个根因，过程中沉淀了一套底层排障方法：

1. **内核零输出**：OpenSBI 正常但内核无输出。用 `gdb` 挂到 QEMU（`-s -S` + `target remote :1234`），从内核 `__log_buf` dump 出被串口吞掉的 Oops，确认内核其实在跑、只是 panic 信息没刷到串口。
2. **串口打通**：把 `earlycon=sbi` 改为 `earlycon=uart8250,mmio,0x10000000,115200n8`，早期日志可见。
3. **两个 panic**：`update_vsyscall` NULL deref 与 `net_alloc_generic` store fault。用 `objdump` 把出错指令 `c104`（`sw s1,0(a0)`）和 Oops 寄存器翻译成 C：全局变量 `max_gen_ptrs` 运行时为 0（源码为 13），导致 `kmalloc(0)` 返回 `ZERO_SIZE_PTR(0x10)`，再解引用崩溃。
4. **根因**：`max_gen_ptrs` 与 `vdso_k_time_data` 都位于 Image 的 `.data` 尾部。FSBL 搬运终点少算了约 12KB，这段没进 DDR，运行时读到全 0。改对终点后两个 panic 同时消失。
5. **验证落地**：改完重跑若日志逐字节不变，说明修改没写进固件；用正则 + `assert` 保证替换成功，并用 md5 比对 `fw.bin` 前 1KB 与重编的 BL1，确认字节真正写进去。

> 完整排障复盘见 `docs/DEBUG_CASE_01.md`。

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
├── run.sh                   # 启动：-M quard-star -m 1G -smp 8 -drive if=pflash ...
├── package.sh               # 一键：编译内核 + 打包 initramfs + 生成 Image
├── CHANGELOG-v0.2.1.md      # v0.2.1 修改日志
├── docs/                    # 排障文档与现场截图
│   ├── DEBUG_CASE_01.md
│   └── images/
├── linux-6.18.3/.config     # 内核配置证据（源码树不入库）
├── initramfs/               # busybox 根文件系统 + /init 脚本
│   └── init
├── qemu-10.2.0/             # QEMU 10.2.0 源码（含自定义板卡）
│   ├── hw/riscv/quard_star.c
│   └── include/hw/riscv/quard_star.h
├── opensbi-1.2/             # OpenSBI 1.2 源码
│   └── platform/quard_star/
├── dts/                     # 设备树源码
│   └── quard_star_sbi.dts   # CPU / UART / PLIC / CLINT / memory / chosen bootargs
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

成功现象（v0.2 验收标志）：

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

进入 shell 后验证：

```sh
ls /                                          # bin dev proc sys ...
cat /proc/cpuinfo | grep processor | wc -l    # 8
uname -a                                      # Linux ... 6.18.3
ps                                            # busybox 进程列表
```

> 注意：`~ #` 是 QEMU 里的 busybox shell 提示符，请在看到该提示符的窗口执行上述验证命令，不要误在宿主机 Ubuntu 终端执行。

退出 QEMU：`Ctrl+A`，松开，再按 `X`。若 `make -j16` 内存不足，改成 `-j$(nproc)` 或 `-j2`。

---

## 七、分支与版本管理

- **master**：稳定版本分支，当前已与 develop 同步至 **v0.2**。
- **develop**：日常开发分支，v0.2 全部提交在此完成。
- **tag**：`v0.1-boot-understood`、`v0.2.1`、`v0.2.2`、`v0.2.3`。
