# v0.2.1 修改日志

> **版本**：v0.2.1
> **日期**：2026-12-21
> **分支**：develop
> **里程碑**：Linux 6.18.3 内核 + busybox initramfs 启动成功，进入 shell
> **仓库**：riscv_linux_driver

---

## 一、本版本目标

在 v0.1（启动链打通、跳进 OpenSBI）的基础上，把 Linux 内核与根文件系统接入启动链，实现从"一块空板卡"到"能跑命令的 Linux 系统"的完整闭环。验收标准是 `./run.sh` 后串口出现 OpenSBI logo、Linux 启动日志，最终执行 `/init` 进入 busybox shell（`~ #`）。

本版本**未改动整体 README**（README 将在 v0.2 全部完成后统一更新），仅以本日志记录本版本的全部改动。

---

## 二、新增（Added）

### 2.1 Linux 6.18.3 内核

- 交叉编译 `linux-6.18.3`，工具链 `riscv64-linux-gnu-gcc` 11.4.0。
- 以 `arch/riscv/configs/defconfig` 为基础，用 `scripts/config` 精确增补关键项：
  - `CONFIG_BLK_DEV_INITRD=y` —— 支持 initramfs
  - `CONFIG_INITRAMFS_SOURCE=<路径>` —— 编译期嵌入根文件系统
  - `CONFIG_SMP=y` + `CONFIG_NR_CPUS=8` —— 8 核
  - `CONFIG_PCI` / `CONFIG_NETDEVICES` —— 为后续网络设备驱动预留
- 产物 `build/Image`，约 26 MB（含内嵌 initramfs）。
- `linux-6.18.3/.config` 作为配置证据随版本提交（源码目录本身不入库）。

### 2.2 busybox 根文件系统 + initramfs

- 静态编译 busybox（同内核交叉工具链），生成 `bin` / `sbin` / `usr/bin` / `usr/sbin` 下约 402 个符号链接。
- 编写 `/init` 脚本：挂载 `proc` / `sysfs` / `devtmpfs` / `tracefs` / `devpts`，打印启动横幅，最后 `exec setsid cttyhack /bin/sh` 进入 shell。
- 用内核自带的 `usr/gen_initramfs.sh` 打包为 `initramfs.cpio.gz`（`-u squash -g squash`），通过 `CONFIG_INITRAMFS_SOURCE` 在编译期嵌入 Image。
- `initramfs/` 目录（源码级根文件系统）随版本提交；`initramfs.cpio.gz` 是生成物，不入库。

### 2.3 package.sh 一键打包脚本

- 新增 `package.sh`，把"配置内核 → 编译 → 打包 initramfs → 重编内核 → 拷 Image"固化为一条命令。
- 内核配置全部用 `scripts/config --set-str` 精确修改，避免在 menuconfig 里翻菜单出错。

### 2.4 FSBL 新增 Linux Image 搬运

- `lowlevelboot/startup.s` 在原有搬运 OpenSBI / DTB 的基础上，新增把 Linux Image 从 Flash `0x20400000` 搬到 DDR `0x80200000` 的 `load_data` 调用。
- 搬运终点按 Image 实际大小计算（`0x80200000 + Image Size`），确保 `.data` 段尾部完整进入 DDR——这是本版本启动能否成功的关键（详见第四节）。
- 跳转前把 `a1`（DTB 地址参数）改为 `0x84000000` 交给 OpenSBI。

---

## 三、变更（Changed）

### 3.1 OpenSBI 0.9 → 1.2

- 升级到 OpenSBI 1.2，重新编译 `fw_jump` 固件。
- `FW_TEXT_START=0x80000000`、`FW_JUMP_ADDR=0x80200000`（后者即内核入口）。

### 3.2 QEMU 6.0.0 → 10.2.0，Flash 32MB → 128MB

- 自行编译 QEMU 10.2.0，安装在 `output/qemu/`。
- Flash 镜像 `output/fw/fw.bin` 容量扩到 128MB，以容纳内核 Image。
- 已知构建细节：源码包解压后需 `chmod +x configure`；`X11IncludeHack` 符号链接报错无害；Python 3.10 需 `python3-tomli`。

### 3.3 设备树启动参数

- `dts/quard_star_sbi.dts` 的 `chosen` 节点加入：
  ```dts
  bootargs = "earlycon=uart8250,mmio,0x10000000,115200n8 console=ttyS0";
  ```
- `earlycon` 用 `mmio` 而非 `mmio32`：后者每字符写 4 次导致串口乱码；`mmio` + `115200n8` 可保证内核早期 printk 明文可见。

### 3.4 工具链配置

- `riscv64-linux-gnu/config.mk` 随本版本更新（交叉工具链相关配置）。

### 3.5 构建脚本

- `build.sh` 更新 OpenSBI / QEMU 版本与 128MB 固件合成逻辑。
- 注意：`build.sh` 是全新环境的完整构建流程；日常只改内核/initramfs 时不要重跑它（会重新编译 QEMU 并重建固件），改用 `package.sh` + 手动 `dd` 更新固件。

---

## 四、修复（Fixed）：一个根因，两个 panic

调试过程中先后出现两个内核 panic，最终定位为**同一根因**，这是本版本最核心的排障成果。

### 4.1 现象一：内核零输出

- OpenSBI 正常输出，但内核完全无输出。
- 用 gdb 挂到 QEMU（`-s -S` + `target remote :1234`，注意用 `target remote :1234` 而非 `localhost:1234`），从内核 `__log_buf` dump 出被串口吞掉的 Oops，确认内核其实在跑、只是 panic 信息没刷到串口。
- 换用 `earlycon=uart8250,mmio,0x10000000,115200n8` 后串口打通，早期日志可见。

### 4.2 现象二：`update_vsyscall` NULL deref

- 串口打通后，内核在 `update_vsyscall` 处 NULL 解引用崩溃。
- 全局变量 `vdso_k_time_data` 运行时为 0，曾被最小 NULL guard 临时绕过（治标）。

### 4.3 现象三：`net_alloc_generic` store fault

- 再往前跑，`net_alloc_generic` 处 store page fault：
  - `Oops` 寄存器：`s1=0`、`a0=0x10`、`badaddr=0x10`、`cause=0xf`。
  - `objdump` 反汇编 `c104` 指令为 `sw s1,0(a0)`。
- 推理链：源码里 `max_gen_ptrs` 应为 13，运行时却是 0 → `kmalloc(0)` 返回 `ZERO_SIZE_PTR(0x10)` → `if (ng)` 只判 NULL 挡不住 0x10 → 往地址 0x10 写 0 → fault。

### 4.4 根因

- `max_gen_ptrs` 与 `vdso_k_time_data` 都位于 Image 的 `.data` 尾部（符号偏移 `0x1a1eaf8`，距 Image 末尾 `0x1a1f600` 仅 2824 字节）。
- FSBL 搬运终点仍是旧值 `0x81c1c400`，比应有终点 `0x81c1f600` 少 12800 字节 → `.data` 尾部没搬进 DDR → 运行时读到全 0。
- 改对搬运终点后，两个 panic 同时消失。之前的 NULL guard 只是打地鼠。

### 4.5 验证落地

- 改完重跑若日志逐字节不变（连 `t0=ffffaf800207fa00` 这种寄存器值都不变），说明修改没写进固件。
- 用正则 + `assert 替换数==1` 保证 `startup.s` 替换成功，重编 BL1 后用 md5 比对 `fw.bin` 前 1KB 与重编的 BL1，确认字节真正写入。
- 排障全程记录见学习教程目录下《面试复盘-RISC-V Linux启动排障全过程.md》。

---

## 五、涉及文件清单

| 文件 | 类型 | 改动摘要 |
|---|---|---|
| `build.sh` | 修改 | OpenSBI 1.2 / QEMU 10.2 / 128MB 固件合成 |
| `dts/quard_star_sbi.dts` | 修改 | `chosen.bootargs` 加入 earlycon |
| `lowlevelboot/startup.s` | 修改 | 新增 Image 搬运；终点按实际大小计算 |
| `riscv64-linux-gnu/config.mk` | 修改 | 交叉工具链配置 |
| `initramfs/` (含 `init`) | 新增 | busybox 根文件系统与启动脚本 |
| `package.sh` | 新增 | 一键打包内核与 initramfs |
| `linux-6.18.3/.config` | 新增 | 内核配置证据（强制加入，源码目录不入库） |
| `CHANGELOG-v0.2.1.md` | 新增 | 本修改日志 |

**不入库**（已加入 `.gitignore`）：`linux-6.18.3/`、`opensbi-1.2/`、`qemu-10.2.0/`、`busybox-1.36.1/`、`output/`、`build/`、`初始固件/`、`defconfig-reference/`、`initramfs.cpio.gz`、`*.bak`。

---

## 六、验证结果

`./run.sh` 成功输出（v0.2.1 验收标志）：

```
OpenSBI v1.2
Platform HART Count : 8
[    0.000000] Linux version 6.18.3 ...
[    0.163188] smp: Brought up 1 node, 8 CPUs
[    3.197181] 10000000.uart0: ttyS0 at MMIO 0x10000000 (irq = 12) is a 16550A
[    3.832318] Run /init as init process
=======================================
  Quard Star Linux is running!
=======================================
~ #
```

关键验证点：

- `smp: Brought up 1 node, 8 CPUs` —— 8 核全部上线
- 串口从 `earlycon` 正常切换到 `ttyS0`
- `Run /init as init process` —— 执行 initramfs 里的 `/init`
- `~ #` —— busybox shell 提示符，可交互执行命令

---

## 七、已知限制与后续

- **整体 README 未更新**：按计划等 v0.2 全部完成后统一改写，届时本版本内容会并入 README 的"版本路线图"与"实现说明"。
- **驱动尚未加入**：本版本只到能进 shell 为止。字符设备驱动、内核模块、perf / ftrace 调试手段暂无。
- **QEMU 自定义板卡**：`qemu-10.2.0/hw/riscv/quard_star.c` 等源码不入库（可经 `build.sh` 重新生成），需在 README 中说明自定义板卡的存在。
- **网络功能预留**：内核已开 `CONFIG_NETDEVICES`，但尚无实际网络设备驱动；这是 v0.3 的方向之一。
