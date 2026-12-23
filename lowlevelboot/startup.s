.macro loop,cunt
    li   t1, 0xffff
    li   t2, \cunt
1:
    nop
    addi t1, t1, -1
    bne  t1, x0, 1b
    li   t1, 0xffff
    addi t2, t2, -1
    bne  t2, x0, 1b
.endm

.macro load_data,_src_start,_dst_start,_dst_end
    bgeu \_dst_start, \_dst_end, 2f
1:
    lw   t0, (\_src_start)
    sw   t0, (\_dst_start)
    addi \_src_start, \_src_start, 4
    addi \_dst_start, \_dst_start, 4
    bltu \_dst_start, \_dst_end, 1b
2:
.endm
    .section .text
    .globl _start
    .type _start,@function

_start:
    /* ① 把 OpenSBI 从 Flash 搬到 DDR */
    /* [0x20200000:0x20400000] --> [0x80000000:0x80200000] */
    li   a0, 0x202
    slli a0, a0, 20       /* a0 = 0x20200000 */
    li   a1, 0x800
    slli a1, a1, 20       /* a1 = 0x80000000 */
    li   a2, 0x802
    slli a2, a2, 20       /* a2 = 0x80200000 */
    load_data a0,a1,a2

    /* ② 把 DTB 从 Flash 搬到 DDR（挪到 0x84000000，避开大内核覆盖）*/
    /* [0x20080000:0x20100000] --> [0x84000000:0x84080000] */
    li   a0, 0x2008
    slli a0, a0, 16       /* a0 = 0x20080000 */
    li   a1, 0x840
    slli a1, a1, 20       /* a1 = 0x84000000  ← 改 */
    li   a2, 0x8408
    slli a2, a2, 16       /* a2 = 0x84080000  ← 改 */
    load_data a0,a1,a2

    /* ③ 新增：把 Linux Image 从 Flash 搬到 DDR */
    /* [0x20400000:...] --> [0x80200000:0x81c1c400] */
    li   a0, 0x204
    slli a0, a0, 20       /* a0 = 0x20400000 (Flash 中 Image 源地址) */
    li   a1, 0x802
    slli a1, a1, 20       /* a1 = 0x80200000 (DDR 内核入口) */
    li   a2, 0x81C1F600    /* a2 = 搬运终点（第 0 步算出的值）*/
    load_data a0,a1,a2

    /* ④ 判断是不是 core0 */
    csrr a0, mhartid
    li   t0, 0x0
    beq  a0, t0, _no_wait
    loop 0x1000

_no_wait:
    /* ⑤ 设置 SBI 启动参数并跳转 */
    li   a1, 0x840
    slli a1, a1, 20       /* a1 = 0x84000000 = DTB 新地址  ← 改 */
    li   t0, 0x800
    slli t0, t0, 20       /* t0 = 0x80000000 = OpenSBI 入口 */
    jr   t0               /* 跳！a0=hartid, a1=DTB地址 */

    .end
