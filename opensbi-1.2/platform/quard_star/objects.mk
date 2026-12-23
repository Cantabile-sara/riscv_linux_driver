#
# SPDX-License-Identifier: BSD-2-Clause
#

# Compiler flags
platform-cppflags-y =
# SMP / HSM trace: must use platform-cflags-y — OpenSBI compile_cc passes only
# $(CFLAGS), not $(CPPFLAGS), so -D in cppflags-y is ignored for .c files.
platform-cflags-y =
platform-cflags-y += -DDEBUG_SBI_HSM_HART_START
platform-asflags-y =
platform-ldflags-y =

# Objects to build
platform-objs-y += platform.o

# Blobs to build
FW_JUMP=y
FW_TEXT_START=0x80000000
FW_JUMP_ADDR=0x80200000