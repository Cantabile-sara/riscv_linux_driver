# DEBUG_CASE_01：Image 搬运终点错误导致的内核启动崩溃

> **平台**：Quard Star RISC-V（QEMU 虚拟机，8 HART）
> **软件栈**：FSBL（`lowlevelboot/startup.s`）→ OpenSBI 1.2 → Linux 6.18.3 + busybox initramfs
> **状态**：已修复，系统稳定进入 busybox shell
> **日期**：2026-12-21
> **关键词**：内核启动、Oops 反汇编、ZERO_SIZE_PTR、`.data` 段、Image 搬运、gdbstub

---

## 摘要

在 RISC-V 平台上从零搭建 Linux 启动链时，内核启动崩溃。一开始串口完全无输出，我用 gdb 挂到 QEMU 上，从内核 `__log_buf` 里 dump 出被吞掉的 Oops，先把串口打通；之后连续出现两个不同的 panic，我没有分别去修，而是用反汇编把 Oops 现场翻译成 C 代码，从寄存器反推出一个全局变量在运行时变成了 0；最后沿启动链往前追，定位到前一级 FSBL 搬运内核镜像时终点地址少算了 12800 字节，导致 `.data` 段尾部没有被搬进 DDR。改对终点后，两个 panic 同时消失，系统成功进入 shell。

**一句话根因**：`max_gen_ptrs` 和 `vdso_k_time_data` 都位于 `.data` 段尾部，而 FSBL 的 Image 搬运终点停留在旧值，这一段没被复制进内存，故而运行时读到全 0。

---

## 1. 现象

### 1.1 最早的现象：串口零输出

OpenSBI 的 logo 和平台信息完整打印，但 Linux 部分一个字都没有，看起来像"内核没跑起来"。

![gdb 从内核 log_buf 取出被吞掉的启动日志](images/01-gdb-dump-logbuf.png)

*图 1：串口无输出时，用 gdb 挂到 QEMU 的 gdbstub，从 `__log_buf` dump 出内核已经产生的启动日志——证明内核其实在跑，只是日志没刷到串口。*

### 1.2 打通串口后的两个 panic

把 `earlycon` 参数改对后，串口开始明文输出，先后捕获到两个不同的崩溃：

```text
# 第一个 panic
[    0.017148] Unable to handle kernel NULL pointer dereference at virtual address 0000000000000000
[    0.019992] epc : update_vsyscall+0xe/0x164
[    0.021354] status: 0000000200000120 badaddr: 0000000000000000 cause: 000000000000000f
...
Kernel panic - not syncing: Attempted to kill the idle task!
```

```text
# 打了 VDSO NULL guard 之后冒出来的第二个 panic
[    0.017148] Unable to handle kernel NULL pointer dereference at virtual address 0000000000000010
[    0.017305] epc : net_alloc_generic+0x2a/0x36
[    0.017861]  ra : net_alloc_generic+0x28/0x36
[    0.018396]  s1 : 0000000000000000 a0 : 0000000000000010 a1 : 0000000000000dc0
[    0.019160] status: 0000000200000120 badaddr: 0000000000000010 cause: 000000000000000f
[    0.019859] Code: 6585 1502 8593 dc05 9101 a097 ff91 80e7 8d80 c111 (c104) 60e2
[    0.019291] [<ffffffff80912bca>] net_alloc_generic+0x2a/0x36
[    0.019399] [<ffffffff80c3db4c>] net_ns_init+0x9c/0x182
[    0.019463] [<ffffffff80c00f2c>] start_kernel+0x81c/0x890
```

两个 panic 一个在 VDSO 时间更新，一个在网络命名空间初始化，调用栈看起来毫无关系。

---

## 2. 分层定位

把启动链分成五层，逐层排除。前面几层全是"排除"，不是"乱改"——每排除一层就缩小一次范围。

| 层 | 怀疑点 | 排除 / 确认方法 | 结论 |
|---|---|---|---|
| 串口输出层 | 内核根本没跑？ | `-s -S` 起 QEMU，gdb dump `__log_buf` | 排除：内核在跑，panic 日志只进缓冲区没刷串口 |
| OpenSBI 层 | 0.9 版本不兼容？ | 升级到 1.2 做对照实验 | 排除：症状完全不变 |
| QEMU 层 | 6.0 timer 仿真问题？ | 升级到 10.2 做对照实验 | 排除：症状完全不变 |
| 内核源码层 | 源码和上游不一致？ | 3 个关键文件 `md5sum` 比对 | 排除：与上游 6.18.3 逐字节一致 |
| 内核配置层 | 有定制 defconfig 没抄到？ | `md5sum` 与内核自带 defconfig 比对 | 排除：完全相同 |
| 运行时数据层 | 全局变量运行时是错的？ | 反汇编 + Oops 寄存器 | **确认：根因在此** |

其中几次误判值得保留，作为"用证据纠正直觉"的例子：

- 看到 Image 开头 `4d 5a`（ASCII "MZ"）以为是 EFI 头错位，查指令编码后确认那是 RISC-V `head.S` 的合法压缩指令 `c.li s4,-13`；
- 看到 Oops 的 `scause` 最高位为 1 以为是 page fault，查特权规范后确认最高位为 1 表示的是**中断**而非异常（真正的 page fault 由 `cause=0xf` 指示）；
- 怀疑有定制 defconfig，md5 一查发现就是内核自带的 `arch/riscv/configs/defconfig`。

**教训**：每做一个假设，就设计一个能证伪它的实验（md5 排源码、对照实验排版本、diff 排配置），比"试试看"有效得多。

---

## 3. 工具

按使用顺序列出，每条注明目的。

```bash
# ① 串口零输出时：加 gdbstub 启动，从内核 log_buf 直接取被吞掉的日志
#    run.sh 里的 QEMU 命令行追加 -s -S，另开终端：
gdb-multiarch vmlinux
(gdb) target remote :1234        # 只能写 :1234；写 localhost:1234 会报 servname 不支持
(gdb) set $lb=(char *)&__log_buf # __log_buf 无调试类型信息，先转成 char*
(gdb) dump binary memory /tmp/logbuf.bin $lb $lb+32768
(gdb) shell strings /tmp/logbuf.bin | tail -80
```

> 关键细节：直接 `&__log_buf` 做指针运算会报 `Cannot perform pointer math on incomplete type`；必须先用 `set $lb=(char *)&__log_buf` 转成 `char*` 再 dump。

```bash
# ② 打通串口：改设备树 chosen.bootargs（注意是 mmio，不是 mmio32）
earlycon=uart8250,mmio,0x10000000,115200n8 console=ttyS0
# mmio32 会把每个字符写 4 遍，屏幕上是乱码；mmio 才是 8 位访问。
```

```bash
# ③ 排除源码差异：三个关键文件与上游逐字节比对
cd linux-6.18.3
md5sum net/core/net_namespace.c include/net/netns/generic.h mm/slub.c
# d2591fec098e4cec869a7201ace046e4  net/core/net_namespace.c
# c139fd13dc8ca465d1d568375ff46904  include/net/netns/generic.h
# 65a2fb4099f9b020600fb8a6483ac0fd  mm/slub.c
```

```bash
# ④ 把出错指令翻译成 C：反汇编 + 地址定位
riscv64-linux-gnu-objdump -d --disassemble=net_alloc_generic vmlinux
riscv64-linux-gnu-addr2line -e vmlinux -f -C 0xffffffff80912bca
```

![gdb 中的 Oops 寄存器现场，出错指令为 (c104)](images/02-gdb-oops-registers.png)

*图 2：gdb 里看到的 Oops 寄存器现场与 `Code:` 行，`(c104)` 是出错的那条压缩指令。*

---

## 4. 根因

### 4.1 从一条指令 + 一组寄存器反推 C

Oops 的 `Code:` 行给出出错指令 `c104`。用 `objdump` 取出 `net_alloc_generic` 的完整反汇编：

```asm
ffffffff80912ba0 <net_alloc_generic>:
ffffffff80912baa:  auipc   s1, 0x110c
ffffffff80912bae:  lw      s1,-178(s1)       # ffffffff81a1eaf8 <max_gen_ptrs>  → s1 = gen_ptrs
ffffffff80912bb2:  slliw   a0,s1,0x3         # a0 = gen_ptrs * 8
ffffffff80912bb6:  lui     a1,0x1
ffffffff80912bba:  addi    a1,a1,-576        # a1 = 0xdc0 = GFP_KERNEL
ffffffff80912bc0:  auipc   ra,0xff91a
ffffffff80912bc4:  jalr    -1832(ra)         # <__kmalloc_noprof>  → a0 = kmalloc(size)
ffffffff80912bc8:  beqz    a0,+4             # 只判 NULL
ffffffff80912bca:  sw      s1,0(a0)          # ← epc：写 ng->s.len = gen_ptrs
```

对照 Oops 寄存器：

| 寄存器 | 值 | 推理 |
|---|---|---|
| `a1` | `0xdc0` | 正好是 `GFP_KERNEL` → 确认崩在 kmalloc 之后 |
| `s1` | `0` | s1 是刚从 `max_gen_ptrs` 读出的值——**源码写的是 13，运行时却是 0** |
| `a0` | `0x10` | `size = gen_ptrs*8 = 0` → `kmalloc(0)` 返回 `ZERO_SIZE_PTR = (void*)16 = 0x10` |
| `beqz` | 没挡住 | `ZERO_SIZE_PTR` 非 NULL，`if (ng)` 只判 `a0==0`，`0x10` 顺利通过 |
| `badaddr` | `0x10` | `sw s1,0(a0)` 往地址 `0x10` 写 → store page fault（`cause=0xf`） |

**推理链**：

```text
max_gen_ptrs = 0
  → gen_ptrs*8 = 0
  → kmalloc(0) 返回 ZERO_SIZE_PTR(0x10)
  → if (ng) 只判非 NULL，拦不住 0x10
  → sw 写地址 0x10 → store page fault
```

> **`ZERO_SIZE_PTR` 是 Linux 故意设计的陷阱指针**：`kmalloc(0)` 不返回 NULL，而返回一个非法的 `0x10`。它专门用来暴露"以为判了 NULL 就安全"的代码。能定位到这一层，才说明不是在猜。

### 4.2 为什么 `max_gen_ptrs` 是 0

算它在 Image 文件里的位置：

```text
符号虚拟地址   0xffffffff81a1eaf8
内核链接基址   0xffffffff80000000
文件内偏移   = 0x1a1eaf8          （虚拟地址 − 链接基址）
Image 大小   = 0x1a1f600          （实测 27391488 字节）
符号距末尾   = 0x708 = 1800 字节  → 位于 .data 段尾部
```

再看 FSBL（`lowlevelboot/startup.s`）的 Image 搬运终点：

```text
旧搬运终点相对 Image 起点 = 0x81c1c400 − 0x80200000 = 0x1a1c400
max_gen_ptrs 偏移        = 0x1a1eaf8
                            差 0x2af8 = 11000 字节 → 落在终点之外
```

也就是说 `load_data` 搬到 `0x81c1c400` 就停了，Image 最后 `0x3200 = 12800` 字节（含 `.data` 段尾部）仍留在 Flash 里，DDR 对应位置是 0。受影响的至少有两个变量：

- `max_gen_ptrs`（源码初始化为 13）→ 运行时 0 → `net_alloc_generic` 崩；
- `vdso_k_time_data`（源码 `= &vdso_time_data_store.data`，同样在 `.data` 尾部）→ 运行时 NULL → `update_vsyscall` 崩。

**一个根因，两次崩溃。** 之前打的 VDSO NULL guard 只是盖住第一个症状，第二个立刻顶上来——典型的"打地鼠"。

![搬运终点计算现场：用 Image 大小推算搬运终点](images/03-image-copy-end-calc.png)

*图 3：现场用 `0x80200000 + Image 大小` 推算搬运终点。这一步建立了"终点必须由实际 Image 大小算出"的方法——后来正是用同样的方法，从增大后的 Image（`0x1a1f600`）算出正确终点 `0x81c1f600`。*

---

## 5. 修复

### 5.1 正确的终点

```text
正确终点 = 0x80200000（Image 加载地址）+ 0x1a1f600（Image 大小）= 0x81c1f600
改前：li a2, 0x81c1c400
改后：li a2, 0x81c1f600
```

### 5.2 改源码不算数：四步落地

QEMU 真正读取的是 `output/fw/fw.bin`，不是源码。所以必须走完四步：

**第一步：用正则 + 断言改源码**（防止 `sed` 精确匹配失败时静默跳过）：

```bash
cd ~/quard_star
SZ=$(stat -c %s build/Image)
END=$(printf '0x%X' $((0x80200000+SZ)))
python3 - "$END" <<'PY'
import re, sys
end = sys.argv[1]
p = 'lowlevelboot/startup.s'
s = open(p).read()
new, n = re.subn(r'li\s+a2,\s*0x81c1[0-9a-fA-F]{4}', 'li   a2, '+end, s)
assert n == 1, '期望恰好 1 处，实际 %d —— 停下检查' % n
open(p, 'w').write(new)
PY
grep -n 'a2, 0x81' lowlevelboot/startup.s     # 确认显示 0x81c1f600
```

**第二步：重编 BL1，反汇编确认新终点进了 ELF**：

```bash
cd ~/quard_star/lowlevelboot
riscv64-linux-gnu-gcc -x assembler-with-cpp -c startup.s -o ../output/lowlevelboot/startup.o
riscv64-linux-gnu-gcc -nostartfiles -T./boot.lds -Wl,--gc-sections \
  ../output/lowlevelboot/startup.o -o ../output/lowlevelboot/lowlevel_fw.elf
riscv64-linux-gnu-objcopy -O binary -S ../output/lowlevelboot/lowlevel_fw.elf \
  ../output/lowlevelboot/lowlevel_fw.bin
cd ~/quard_star
riscv64-linux-gnu-objdump -d output/lowlevelboot/lowlevel_fw.elf | grep -iE '81c1f|lui.*a2' | head
```

**第三步：`dd` 写回固件**（`seek=0` 是 BL1，QEMU 从 pflash 加载）：

```bash
cd ~/quard_star
dd of=output/fw/fw.bin bs=1k conv=notrunc seek=0  if=output/lowlevelboot/lowlevel_fw.bin
dd of=output/fw/fw.bin bs=1k conv=notrunc seek=4K if=build/Image
```

**第四步：字节级验证**——比对 `fw.bin` 前 1KB 与新 BL1 的 md5，必须完全相同：

```bash
md5sum output/lowlevelboot/lowlevel_fw.bin | cut -d' ' -f1
dd if=output/fw/fw.bin bs=1k count=1 2>/dev/null | md5sum | cut -d' ' -f1
```

### 5.3 修复过程中的插曲：修改没落地

有一轮改完重跑，Oops 日志**逐字节完全相同**——连 `t0=ffffaf800207fa00`、`t6=ffffaf80be07d000` 这种寄存器值都没变。

判断依据：QEMU 是确定性机器，同样的固件字节流必然产生同样的寄存器初值。逐字节相同意味着**固件一个字节都没变**，不是"同一个 bug 没修好"，而是"修复根本没进固件"。

排查发现两层原因：一是当时只跑了诊断命令、没跑修复脚本；二是原先那条 `sed -i 's/li   a2, 0x81c1c400/.../'` 是精确串匹配，匹配失败时静默返回、不报错。应对办法就是上面的"正则 + `assert 替换数==1`"和"md5 字节级验证"——**让失败显式化**。

---

## 6. 验证

修复后完整启动，关键日志：

```text
[    0.163188] smp: Brought up 1 node, 8 CPUs
[    3.197181] 10000000.uart0: ttyS0 at MMIO 0x10000000 (irq = 12, base_baud = 230400) is a 16550A
[    3.200274] printk: legacy console [ttyS0] enabled
[    3.832318] Run /init as init process
=======================================
  Quard Star Linux is running!
=======================================
~ #
```

四个验收点：

1. 两个 panic（`update_vsyscall` 与 `net_alloc_generic`）**同时消失**；
2. SMP 正常：8 个 CPU 全部拉起；
3. 串口从 `earlycon`（uart8250）正常切换到 `ttyS0`，不再有乱码；
4. 执行 initramfs 中的 `/init`，进入 busybox shell，出现 `~ #` 且命令可交互。

---

## 7. 收获

**第一，观测手段优先。** 输出为零时，先确认串口参数、gdb 连接本身是对的，再去怀疑被观测对象。这次如果不是直接从内核 `__log_buf` 取日志，就会一直卡在"内核没跑起来"这个错误假设上。

**第二，证据链思维。** 每个假设都要能被证伪：怀疑源码就 md5 比对，怀疑版本就升级做对照实验，怀疑配置就 diff。从现象到根因要有一条完整的因果链，而不是碰运气。连续几次误判的代价让我立下这条规矩。

**第三，跨层定位能力。** 这次最有价值的一步，是从一条机器指令 `c104` 和一组寄存器值反推出 C 语言执行路径，定位到 `ZERO_SIZE_PTR`，再沿启动链往前追到 FSBL 的搬运地址。我真正理解了 `.data` 段、链接地址、加载地址这些概念在实际启动中是怎么相互作用的——内核里一个全局变量莫名变成 0，问题可能根本不在内核，而在把它搬进内存的那一级加载器。

---

## 附录：关键地址与常量速查

| 项目 | 值 | 说明 |
|---|---|---|
| `FW_TEXT_START` | `0x80000000` | OpenSBI 链接基址（不能动） |
| `FW_JUMP_ADDR` | `0x80200000` | OpenSBI 跳内核地址 |
| Image 加载源 | Flash `0x20400000` | `fw.bin` 的 `seek=4K` |
| Image 搬运目标 | DDR `0x80200000` | FSBL `load_data` |
| Image 大小 | `0x1a1f600` = 27391488 | 实测 |
| 正确搬运终点 | `0x81c1f600` | `0x80200000 + Image size` |
| 错误搬运终点 | `0x81c1c400` | 少搬 12800 字节，本次根因 |
| 内核链接基址 | `0xffffffff80000000` | 算符号偏移的基准 |
| `max_gen_ptrs` | `0xffffffff81a1eaf8` | 源码 = 13，运行时 = 0 |
| `ZERO_SIZE_PTR` | `0x10` | `kmalloc(0)` 返回值，本次写入地址 |
| `GFP_KERNEL` | `0xdc0` | 寄存器 `a1` 的值，佐证卡在 kmalloc 之后 |
| earlycon | `earlycon=uart8250,mmio,0x10000000,115200n8` | 是 `mmio` 不是 `mmio32` |
| gdb 连接 | `target remote :1234` | 不能写 `localhost:1234` |
