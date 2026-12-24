savedcmd_quard_star_net_drv.o := riscv64-linux-gnu-gcc -Wp,-MMD,./.quard_star_net_drv.o.d -nostdinc -I/home/dyx/quard_star/linux-6.18.3/arch/riscv/include -I/home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated -I/home/dyx/quard_star/linux-6.18.3/include -I/home/dyx/quard_star/linux-6.18.3/include -I/home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi -I/home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi -I/home/dyx/quard_star/linux-6.18.3/include/uapi -I/home/dyx/quard_star/linux-6.18.3/include/generated/uapi -include /home/dyx/quard_star/linux-6.18.3/include/linux/compiler-version.h -include /home/dyx/quard_star/linux-6.18.3/include/linux/kconfig.h -include /home/dyx/quard_star/linux-6.18.3/include/linux/compiler_types.h -D__KERNEL__ -std=gnu11 -fshort-wchar -funsigned-char -fno-common -fno-PIE -fno-strict-aliasing -mabi=lp64 -march=rv64imac_zicsr_zifencei -mno-save-restore -mcmodel=medany -fno-asynchronous-unwind-tables -fno-unwind-tables -mno-riscv-attribute -Wa,-mno-arch-attr -mstrict-align -fno-delete-null-pointer-checks -O2 -fno-allow-store-data-races -fstack-protector-strong -fno-omit-frame-pointer -fno-optimize-sibling-calls -fno-stack-clash-protection -fno-strict-overflow -fno-stack-check -fconserve-stack -fno-builtin-wcslen -Wall -Wextra -Wundef -Werror=implicit-function-declaration -Werror=implicit-int -Werror=return-type -Werror=strict-prototypes -Wno-format-security -Wno-trigraphs -Wno-frame-address -Wno-address-of-packed-member -Wmissing-declarations -Wmissing-prototypes -Wframe-larger-than=2048 -Wno-main -Wvla-larger-than=1 -Wno-pointer-sign -Wcast-function-type -Wno-array-bounds -Wno-stringop-overflow -Wno-alloc-size-larger-than -Wimplicit-fallthrough=5 -Werror=date-time -Werror=incompatible-pointer-types -Werror=designated-init -Wenum-conversion -Wunused -Wno-unused-but-set-variable -Wno-unused-const-variable -Wno-packed-not-aligned -Wno-format-overflow -Wno-format-truncation -Wno-stringop-truncation -Wno-override-init -Wno-missing-field-initializers -Wno-type-limits -Wno-shift-negative-value -Wno-maybe-uninitialized -Wno-sign-compare -Wno-unused-parameter -mstack-protector-guard=tls -mstack-protector-guard-reg=tp -mstack-protector-guard-offset=1216  -DMODULE -mno-relax  -DKBUILD_BASENAME='"quard_star_net_drv"' -DKBUILD_MODNAME='"quard_star_net_drv"' -D__KBUILD_MODNAME=kmod_quard_star_net_drv -c -o quard_star_net_drv.o quard_star_net_drv.c  

source_quard_star_net_drv.o := quard_star_net_drv.c

deps_quard_star_net_drv.o := \
  /home/dyx/quard_star/linux-6.18.3/include/linux/compiler-version.h \
    $(wildcard include/config/CC_VERSION_TEXT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kconfig.h \
    $(wildcard include/config/CPU_BIG_ENDIAN) \
    $(wildcard include/config/BOOGER) \
    $(wildcard include/config/FOO) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/compiler_types.h \
    $(wildcard include/config/DEBUG_INFO_BTF) \
    $(wildcard include/config/PAHOLE_HAS_BTF_TAG) \
    $(wildcard include/config/FUNCTION_ALIGNMENT) \
    $(wildcard include/config/CC_HAS_SANE_FUNCTION_ALIGNMENT) \
    $(wildcard include/config/X86_64) \
    $(wildcard include/config/ARM64) \
    $(wildcard include/config/LD_DEAD_CODE_DATA_ELIMINATION) \
    $(wildcard include/config/LTO_CLANG) \
    $(wildcard include/config/HAVE_ARCH_COMPILER_H) \
    $(wildcard include/config/CC_HAS_ASSUME) \
    $(wildcard include/config/CC_HAS_COUNTED_BY) \
    $(wildcard include/config/CC_HAS_MULTIDIMENSIONAL_NONSTRING) \
    $(wildcard include/config/UBSAN_INTEGER_WRAP) \
    $(wildcard include/config/CFI) \
    $(wildcard include/config/ARCH_USES_CFI_GENERIC_LLVM_PASS) \
    $(wildcard include/config/CC_HAS_ASM_INLINE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/compiler_attributes.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/compiler-gcc.h \
    $(wildcard include/config/ARCH_USE_BUILTIN_BSWAP) \
    $(wildcard include/config/SHADOW_CALL_STACK) \
    $(wildcard include/config/KCOV) \
    $(wildcard include/config/CC_HAS_TYPEOF_UNQUAL) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/module.h \
    $(wildcard include/config/MODULES) \
    $(wildcard include/config/SYSFS) \
    $(wildcard include/config/MODULES_TREE_LOOKUP) \
    $(wildcard include/config/LIVEPATCH) \
    $(wildcard include/config/STACKTRACE_BUILD_ID) \
    $(wildcard include/config/ARCH_USES_CFI_TRAPS) \
    $(wildcard include/config/MODULE_SIG) \
    $(wildcard include/config/GENERIC_BUG) \
    $(wildcard include/config/KALLSYMS) \
    $(wildcard include/config/SMP) \
    $(wildcard include/config/TRACEPOINTS) \
    $(wildcard include/config/TREE_SRCU) \
    $(wildcard include/config/BPF_EVENTS) \
    $(wildcard include/config/DEBUG_INFO_BTF_MODULES) \
    $(wildcard include/config/JUMP_LABEL) \
    $(wildcard include/config/TRACING) \
    $(wildcard include/config/EVENT_TRACING) \
    $(wildcard include/config/DYNAMIC_FTRACE) \
    $(wildcard include/config/KPROBES) \
    $(wildcard include/config/HAVE_STATIC_CALL_INLINE) \
    $(wildcard include/config/KUNIT) \
    $(wildcard include/config/PRINTK_INDEX) \
    $(wildcard include/config/MODULE_UNLOAD) \
    $(wildcard include/config/CONSTRUCTORS) \
    $(wildcard include/config/FUNCTION_ERROR_INJECTION) \
    $(wildcard include/config/DYNAMIC_DEBUG_CORE) \
    $(wildcard include/config/MITIGATION_RETPOLINE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/list.h \
    $(wildcard include/config/LIST_HARDENED) \
    $(wildcard include/config/DEBUG_LIST) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/container_of.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/build_bug.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/compiler.h \
    $(wildcard include/config/TRACE_BRANCH_PROFILING) \
    $(wildcard include/config/PROFILE_ALL_BRANCHES) \
    $(wildcard include/config/OBJTOOL) \
    $(wildcard include/config/64BIT) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/rwonce.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/rwonce.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kasan-checks.h \
    $(wildcard include/config/KASAN_GENERIC) \
    $(wildcard include/config/KASAN_SW_TAGS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/types.h \
    $(wildcard include/config/HAVE_UID16) \
    $(wildcard include/config/UID16) \
    $(wildcard include/config/ARCH_DMA_ADDR_T_64BIT) \
    $(wildcard include/config/PHYS_ADDR_T_64BIT) \
    $(wildcard include/config/ARCH_32BIT_USTAT_F_TINODE) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/types.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/types.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/types.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/int-ll64.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/int-ll64.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi/asm/bitsperlong.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitsperlong.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/bitsperlong.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/posix_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/stddef.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/stddef.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/posix_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/posix_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kcsan-checks.h \
    $(wildcard include/config/KCSAN) \
    $(wildcard include/config/KCSAN_WEAK_MEMORY) \
    $(wildcard include/config/KCSAN_IGNORE_ATOMICS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/poison.h \
    $(wildcard include/config/ILLEGAL_POINTER_VALUE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/const.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/const.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/const.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/barrier.h \
    $(wildcard include/config/RISCV_ISA_ZAWRS) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/cmpxchg.h \
    $(wildcard include/config/RISCV_ISA_ZABHA) \
    $(wildcard include/config/RISCV_ISA_ZACAS) \
    $(wildcard include/config/TOOLCHAIN_HAS_ZACAS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bug.h \
    $(wildcard include/config/PRINTK) \
    $(wildcard include/config/BUG_ON_DATA_CORRUPTION) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/bug.h \
    $(wildcard include/config/GENERIC_BUG_RELATIVE_POINTERS) \
    $(wildcard include/config/DEBUG_BUGVERBOSE) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/asm.h \
    $(wildcard include/config/AS_HAS_INSN) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bug.h \
    $(wildcard include/config/BUG) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/instrumentation.h \
    $(wildcard include/config/NOINSTR_VALIDATION) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/once_lite.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/panic.h \
    $(wildcard include/config/PANIC_TIMEOUT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/stdarg.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/printk.h \
    $(wildcard include/config/MESSAGE_LOGLEVEL_DEFAULT) \
    $(wildcard include/config/CONSOLE_LOGLEVEL_DEFAULT) \
    $(wildcard include/config/CONSOLE_LOGLEVEL_QUIET) \
    $(wildcard include/config/EARLY_PRINTK) \
    $(wildcard include/config/DYNAMIC_DEBUG) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/init.h \
    $(wildcard include/config/MEMORY_HOTPLUG) \
    $(wildcard include/config/HAVE_ARCH_PREL32_RELOCATIONS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/stringify.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kern_levels.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/linkage.h \
    $(wildcard include/config/ARCH_USE_SYM_ANNOTATIONS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/export.h \
    $(wildcard include/config/MODVERSIONS) \
    $(wildcard include/config/GENDWARFKSYMS) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/linkage.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ratelimit_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bits.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/bits.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/bits.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/overflow.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/limits.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/limits.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/limits.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/param.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/param.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/param.h \
    $(wildcard include/config/HZ) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/param.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/spinlock_types_raw.h \
    $(wildcard include/config/DEBUG_SPINLOCK) \
    $(wildcard include/config/DEBUG_LOCK_ALLOC) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/spinlock_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/spinlock_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/qspinlock_types.h \
    $(wildcard include/config/NR_CPUS) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/qrwlock_types.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi/asm/byteorder.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/byteorder/little_endian.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/byteorder/little_endian.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/swab.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/swab.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/swab.h \
    $(wildcard include/config/TOOLCHAIN_HAS_ZBB) \
    $(wildcard include/config/RISCV_ISA_ZBB) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/cpufeature-macros.h \
    $(wildcard include/config/RISCV_ALTERNATIVE) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/hwcap.h \
    $(wildcard include/config/RISCV_M_MODE) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi/asm/hwcap.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/alternative-macros.h \
    $(wildcard include/config/k) \
    $(wildcard include/config/k_1) \
    $(wildcard include/config/k_2) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/swab.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/byteorder/generic.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/lockdep_types.h \
    $(wildcard include/config/PROVE_RAW_LOCK_NESTING) \
    $(wildcard include/config/LOCKDEP) \
    $(wildcard include/config/LOCK_STAT) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/fence.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/insn-def.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/processor.h \
    $(wildcard include/config/MMU) \
    $(wildcard include/config/RISCV_ISA_ZICBOP) \
    $(wildcard include/config/RISCV_ISA_V) \
    $(wildcard include/config/RISCV_ISA_SUPM) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cache.h \
    $(wildcard include/config/ARCH_HAS_CACHE_LINE_SIZE) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/kernel.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/sysinfo.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/cache.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/cache.h \
    $(wildcard include/config/RISCV_DMA_NONCOHERENT) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/prctl.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/processor.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/vdso/processor.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/errata_list.h \
    $(wildcard include/config/ERRATA_SIFIVE_CIP_453) \
    $(wildcard include/config/ERRATA_SIFIVE_CIP_1200) \
    $(wildcard include/config/ERRATA_MIPS_P8700_PAUSE_OPCODE) \
    $(wildcard include/config/RISCV_ISA_SVPBMT) \
    $(wildcard include/config/ERRATA_THEAD_MAE) \
    $(wildcard include/config/RISCV_ISA_ZICBOM) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/csr.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/vendorid_list.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/errata_list_vendors.h \
    $(wildcard include/config/ERRATA_ANDES) \
    $(wildcard include/config/ERRATA_SIFIVE) \
    $(wildcard include/config/ERRATA_THEAD) \
    $(wildcard include/config/ERRATA_MIPS) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/vendor_extensions/mips.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/ptrace.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi/asm/ptrace.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/barrier.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/stat.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/stat.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/stat.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/stat.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/time.h \
    $(wildcard include/config/POSIX_TIMERS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/math64.h \
    $(wildcard include/config/ARCH_SUPPORTS_INT128) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/math.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/div64.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/div64.h \
    $(wildcard include/config/CC_OPTIMIZE_FOR_PERFORMANCE) \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/math64.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/time64.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/time64.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/time.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/time_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/time32.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/timex.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/timex.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/timex.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/time32.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/time.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/uidgid.h \
    $(wildcard include/config/MULTIUSER) \
    $(wildcard include/config/USER_NS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/uidgid_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/highuid.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/buildid.h \
    $(wildcard include/config/VMCORE_INFO) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cleanup.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/err.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/errno.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/errno.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/errno-base.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/args.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kmod.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/umh.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/gfp.h \
    $(wildcard include/config/HIGHMEM) \
    $(wildcard include/config/ZONE_DMA) \
    $(wildcard include/config/ZONE_DMA32) \
    $(wildcard include/config/ZONE_DEVICE) \
    $(wildcard include/config/NUMA) \
    $(wildcard include/config/COMPACTION) \
    $(wildcard include/config/CONTIG_ALLOC) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/gfp_types.h \
    $(wildcard include/config/KASAN_HW_TAGS) \
    $(wildcard include/config/SLAB_OBJ_EXT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mmzone.h \
    $(wildcard include/config/ARCH_FORCE_MAX_ORDER) \
    $(wildcard include/config/PAGE_BLOCK_MAX_ORDER) \
    $(wildcard include/config/CMA) \
    $(wildcard include/config/MEMORY_ISOLATION) \
    $(wildcard include/config/ZSMALLOC) \
    $(wildcard include/config/UNACCEPTED_MEMORY) \
    $(wildcard include/config/IOMMU_SUPPORT) \
    $(wildcard include/config/SWAP) \
    $(wildcard include/config/NUMA_BALANCING) \
    $(wildcard include/config/HUGETLB_PAGE) \
    $(wildcard include/config/TRANSPARENT_HUGEPAGE) \
    $(wildcard include/config/LRU_GEN) \
    $(wildcard include/config/LRU_GEN_STATS) \
    $(wildcard include/config/LRU_GEN_WALKS_MMU) \
    $(wildcard include/config/MEMCG) \
    $(wildcard include/config/SPARSEMEM) \
    $(wildcard include/config/MEMORY_FAILURE) \
    $(wildcard include/config/FLATMEM) \
    $(wildcard include/config/PAGE_EXTENSION) \
    $(wildcard include/config/DEFERRED_STRUCT_PAGE_INIT) \
    $(wildcard include/config/HAVE_MEMORYLESS_NODES) \
    $(wildcard include/config/SPARSEMEM_VMEMMAP) \
    $(wildcard include/config/SPARSEMEM_EXTREME) \
    $(wildcard include/config/SPARSEMEM_VMEMMAP_PREINIT) \
    $(wildcard include/config/HAVE_ARCH_PFN_VALID) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/spinlock.h \
    $(wildcard include/config/PREEMPTION) \
    $(wildcard include/config/PREEMPT_RT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/typecheck.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/preempt.h \
    $(wildcard include/config/PREEMPT_COUNT) \
    $(wildcard include/config/DEBUG_PREEMPT) \
    $(wildcard include/config/TRACE_PREEMPT_TOGGLE) \
    $(wildcard include/config/PREEMPT_NOTIFIERS) \
    $(wildcard include/config/PREEMPT_DYNAMIC) \
    $(wildcard include/config/PREEMPT_NONE) \
    $(wildcard include/config/PREEMPT_VOLUNTARY) \
    $(wildcard include/config/PREEMPT) \
    $(wildcard include/config/PREEMPT_LAZY) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/preempt.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/preempt.h \
    $(wildcard include/config/HAVE_PREEMPT_DYNAMIC_KEY) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/thread_info.h \
    $(wildcard include/config/THREAD_INFO_IN_TASK) \
    $(wildcard include/config/GENERIC_ENTRY) \
    $(wildcard include/config/ARCH_HAS_PREEMPT_LAZY) \
    $(wildcard include/config/HAVE_ARCH_WITHIN_STACK_FRAMES) \
    $(wildcard include/config/SH) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/restart_block.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/errno.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/errno.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/current.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bitops.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/generic-non-atomic.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/bitops.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/irqflags.h \
    $(wildcard include/config/PROVE_LOCKING) \
    $(wildcard include/config/TRACE_IRQFLAGS) \
    $(wildcard include/config/IRQSOFF_TRACER) \
    $(wildcard include/config/PREEMPT_TRACER) \
    $(wildcard include/config/DEBUG_IRQFLAGS) \
    $(wildcard include/config/TRACE_IRQFLAGS_SUPPORT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/irqflags_types.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/irqflags.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/percpu.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/percpu.h \
    $(wildcard include/config/HAVE_SETUP_PER_CPU_AREA) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/threads.h \
    $(wildcard include/config/BASE_SMALL) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/percpu-defs.h \
    $(wildcard include/config/ARCH_MODULE_NEEDS_WEAK_PER_CPU) \
    $(wildcard include/config/DEBUG_FORCE_WEAK_PER_CPU) \
    $(wildcard include/config/AMD_MEM_ENCRYPT) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/__ffs.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/__fls.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/ffs.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/fls.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/ffz.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/fls64.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/sched.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/arch_hweight.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/const_hweight.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/instrumented-atomic.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/instrumented.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kmsan-checks.h \
    $(wildcard include/config/KMSAN) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/instrumented-lock.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/non-atomic.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/non-instrumented-non-atomic.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/le.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/bitops/ext2-atomic.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/thread_info.h \
    $(wildcard include/config/KASAN) \
    $(wildcard include/config/THREAD_SIZE_ORDER) \
    $(wildcard include/config/VMAP_STACK) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/page.h \
    $(wildcard include/config/XIP_KERNEL) \
    $(wildcard include/config/RISCV_ISA_ZICBOZ) \
    $(wildcard include/config/DEBUG_VIRTUAL) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pfn.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/page.h \
    $(wildcard include/config/PAGE_SHIFT) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/memory_model.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/getorder.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/log2.h \
    $(wildcard include/config/ARCH_HAS_ILOG2_U32) \
    $(wildcard include/config/ARCH_HAS_ILOG2_U64) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sizes.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/thread_info_tif.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bottom_half.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/instruction_pointer.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/lockdep.h \
    $(wildcard include/config/DEBUG_LOCKING_API_SELFTESTS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/smp.h \
    $(wildcard include/config/UP_LATE_INIT) \
    $(wildcard include/config/CSD_LOCK_WAIT_DEBUG) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cpumask.h \
    $(wildcard include/config/FORCE_NR_CPUS) \
    $(wildcard include/config/HOTPLUG_CPU) \
    $(wildcard include/config/DEBUG_PER_CPU_MAPS) \
    $(wildcard include/config/CPUMASK_OFFSTACK) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kernel.h \
    $(wildcard include/config/PREEMPT_VOLUNTARY_BUILD) \
    $(wildcard include/config/HAVE_PREEMPT_DYNAMIC_CALL) \
    $(wildcard include/config/PREEMPT_) \
    $(wildcard include/config/DEBUG_ATOMIC_SLEEP) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/align.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/align.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/array_size.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/hex.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kstrtox.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/minmax.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sprintf.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/static_call_types.h \
    $(wildcard include/config/HAVE_STATIC_CALL) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/util_macros.h \
    $(wildcard include/config/FOO_SUSPEND) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/wordpart.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bitmap.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/find.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/string.h \
    $(wildcard include/config/BINARY_PRINTF) \
    $(wildcard include/config/FORTIFY_SOURCE) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/string.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/string.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bitmap-str.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cpumask_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/atomic.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/atomic.h \
    $(wildcard include/config/GENERIC_ATOMIC64) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/atomic/atomic-arch-fallback.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/atomic/atomic-long.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/atomic/atomic-instrumented.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/numa.h \
    $(wildcard include/config/NUMA_KEEP_MEMINFO) \
    $(wildcard include/config/HAVE_ARCH_NODE_DEV_GROUP) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/nodemask.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/nodemask_types.h \
    $(wildcard include/config/NODES_SHIFT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/random.h \
    $(wildcard include/config/VMGENID) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/random.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/ioctl.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/ioctl.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/ioctl.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/ioctl.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/irqnr.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/irqnr.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/smp_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/llist.h \
    $(wildcard include/config/ARCH_HAVE_NMI_SAFE_CMPXCHG) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/smp.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/irqreturn.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/jump_label.h \
    $(wildcard include/config/HAVE_ARCH_JUMP_LABEL_RELATIVE) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/jump_label.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/mmiowb.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/mmiowb.h \
    $(wildcard include/config/MMIOWB) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/mmiowb_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/spinlock_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rwlock_types.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/spinlock.h \
    $(wildcard include/config/QUEUED_SPINLOCKS) \
    $(wildcard include/config/RISCV_COMBO_SPINLOCKS) \
    $(wildcard include/config/RISCV_QUEUED_SPINLOCKS) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/ticket_spinlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/ticket_spinlock.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/qspinlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/qspinlock.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/qrwlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/qrwlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rwlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/spinlock_api_smp.h \
    $(wildcard include/config/INLINE_SPIN_LOCK) \
    $(wildcard include/config/INLINE_SPIN_LOCK_BH) \
    $(wildcard include/config/INLINE_SPIN_LOCK_IRQ) \
    $(wildcard include/config/INLINE_SPIN_LOCK_IRQSAVE) \
    $(wildcard include/config/INLINE_SPIN_TRYLOCK) \
    $(wildcard include/config/INLINE_SPIN_TRYLOCK_BH) \
    $(wildcard include/config/UNINLINE_SPIN_UNLOCK) \
    $(wildcard include/config/INLINE_SPIN_UNLOCK_BH) \
    $(wildcard include/config/INLINE_SPIN_UNLOCK_IRQ) \
    $(wildcard include/config/INLINE_SPIN_UNLOCK_IRQRESTORE) \
    $(wildcard include/config/GENERIC_LOCKBREAK) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rwlock_api_smp.h \
    $(wildcard include/config/INLINE_READ_LOCK) \
    $(wildcard include/config/INLINE_WRITE_LOCK) \
    $(wildcard include/config/INLINE_READ_LOCK_BH) \
    $(wildcard include/config/INLINE_WRITE_LOCK_BH) \
    $(wildcard include/config/INLINE_READ_LOCK_IRQ) \
    $(wildcard include/config/INLINE_WRITE_LOCK_IRQ) \
    $(wildcard include/config/INLINE_READ_LOCK_IRQSAVE) \
    $(wildcard include/config/INLINE_WRITE_LOCK_IRQSAVE) \
    $(wildcard include/config/INLINE_READ_TRYLOCK) \
    $(wildcard include/config/INLINE_WRITE_TRYLOCK) \
    $(wildcard include/config/INLINE_READ_UNLOCK) \
    $(wildcard include/config/INLINE_WRITE_UNLOCK) \
    $(wildcard include/config/INLINE_READ_UNLOCK_BH) \
    $(wildcard include/config/INLINE_WRITE_UNLOCK_BH) \
    $(wildcard include/config/INLINE_READ_UNLOCK_IRQ) \
    $(wildcard include/config/INLINE_WRITE_UNLOCK_IRQ) \
    $(wildcard include/config/INLINE_READ_UNLOCK_IRQRESTORE) \
    $(wildcard include/config/INLINE_WRITE_UNLOCK_IRQRESTORE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/list_nulls.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/wait.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/seqlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mutex.h \
    $(wildcard include/config/DEBUG_MUTEXES) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/osq_lock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/debug_locks.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mutex_types.h \
    $(wildcard include/config/MUTEX_SPIN_ON_OWNER) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/seqlock_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pageblock-flags.h \
    $(wildcard include/config/HUGETLB_PAGE_SIZE_VARIABLE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/page-flags-layout.h \
  /home/dyx/quard_star/linux-6.18.3/include/generated/bounds.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/sparsemem.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mm_types.h \
    $(wildcard include/config/HAVE_ALIGNED_STRUCT_PAGE) \
    $(wildcard include/config/HUGETLB_PMD_PAGE_TABLE_SHARING) \
    $(wildcard include/config/SLAB_FREELIST_HARDENED) \
    $(wildcard include/config/USERFAULTFD) \
    $(wildcard include/config/ANON_VMA_NAME) \
    $(wildcard include/config/PER_VMA_LOCK) \
    $(wildcard include/config/SCHED_MM_CID) \
    $(wildcard include/config/HAVE_ARCH_COMPAT_MMAP_BASES) \
    $(wildcard include/config/MEMBARRIER) \
    $(wildcard include/config/FUTEX_PRIVATE_HASH) \
    $(wildcard include/config/ARCH_HAS_ELF_CORE_EFLAGS) \
    $(wildcard include/config/AIO) \
    $(wildcard include/config/MMU_NOTIFIER) \
    $(wildcard include/config/SPLIT_PMD_PTLOCKS) \
    $(wildcard include/config/ARCH_WANT_BATCHED_UNMAP_TLB_FLUSH) \
    $(wildcard include/config/IOMMU_MM_DATA) \
    $(wildcard include/config/KSM) \
    $(wildcard include/config/MM_ID) \
    $(wildcard include/config/CORE_DUMP_DEFAULT_ELF_HEADERS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mm_types_task.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/tlbbatch.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/auxvec.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/auxvec.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi/asm/auxvec.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kref.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/refcount.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/refcount_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rbtree.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rbtree_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rcupdate.h \
    $(wildcard include/config/PREEMPT_RCU) \
    $(wildcard include/config/TINY_RCU) \
    $(wildcard include/config/RCU_STRICT_GRACE_PERIOD) \
    $(wildcard include/config/RCU_LAZY) \
    $(wildcard include/config/RCU_STALL_COMMON) \
    $(wildcard include/config/NO_HZ_FULL) \
    $(wildcard include/config/VIRT_XFER_TO_GUEST_WORK) \
    $(wildcard include/config/RCU_NOCB_CPU) \
    $(wildcard include/config/TASKS_RCU_GENERIC) \
    $(wildcard include/config/TASKS_RCU) \
    $(wildcard include/config/TASKS_TRACE_RCU) \
    $(wildcard include/config/TASKS_RUDE_RCU) \
    $(wildcard include/config/TREE_RCU) \
    $(wildcard include/config/DEBUG_OBJECTS_RCU_HEAD) \
    $(wildcard include/config/PROVE_RCU) \
    $(wildcard include/config/ARCH_WEAK_RELEASE_ACQUIRE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched.h \
    $(wildcard include/config/VIRT_CPU_ACCOUNTING_NATIVE) \
    $(wildcard include/config/SCHED_INFO) \
    $(wildcard include/config/SCHEDSTATS) \
    $(wildcard include/config/SCHED_CORE) \
    $(wildcard include/config/FAIR_GROUP_SCHED) \
    $(wildcard include/config/RT_GROUP_SCHED) \
    $(wildcard include/config/RT_MUTEXES) \
    $(wildcard include/config/UCLAMP_TASK) \
    $(wildcard include/config/UCLAMP_BUCKETS_COUNT) \
    $(wildcard include/config/KMAP_LOCAL) \
    $(wildcard include/config/MEM_ALLOC_PROFILING) \
    $(wildcard include/config/SCHED_CLASS_EXT) \
    $(wildcard include/config/CGROUP_SCHED) \
    $(wildcard include/config/CFS_BANDWIDTH) \
    $(wildcard include/config/BLK_DEV_IO_TRACE) \
    $(wildcard include/config/MEMCG_V1) \
    $(wildcard include/config/COMPAT_BRK) \
    $(wildcard include/config/CGROUPS) \
    $(wildcard include/config/BLK_CGROUP) \
    $(wildcard include/config/PSI) \
    $(wildcard include/config/PAGE_OWNER) \
    $(wildcard include/config/EVENTFD) \
    $(wildcard include/config/ARCH_HAS_CPU_PASID) \
    $(wildcard include/config/X86_BUS_LOCK_DETECT) \
    $(wildcard include/config/TASK_DELAY_ACCT) \
    $(wildcard include/config/STACKPROTECTOR) \
    $(wildcard include/config/ARCH_HAS_SCALED_CPUTIME) \
    $(wildcard include/config/VIRT_CPU_ACCOUNTING_GEN) \
    $(wildcard include/config/POSIX_CPUTIMERS) \
    $(wildcard include/config/POSIX_CPU_TIMERS_TASK_WORK) \
    $(wildcard include/config/KEYS) \
    $(wildcard include/config/SYSVIPC) \
    $(wildcard include/config/DETECT_HUNG_TASK) \
    $(wildcard include/config/IO_URING) \
    $(wildcard include/config/AUDIT) \
    $(wildcard include/config/AUDITSYSCALL) \
    $(wildcard include/config/DETECT_HUNG_TASK_BLOCKER) \
    $(wildcard include/config/UBSAN) \
    $(wildcard include/config/UBSAN_TRAP) \
    $(wildcard include/config/TASK_XACCT) \
    $(wildcard include/config/CPUSETS) \
    $(wildcard include/config/X86_CPU_RESCTRL) \
    $(wildcard include/config/FUTEX) \
    $(wildcard include/config/COMPAT) \
    $(wildcard include/config/PERF_EVENTS) \
    $(wildcard include/config/RSEQ) \
    $(wildcard include/config/DEBUG_RSEQ) \
    $(wildcard include/config/FAULT_INJECTION) \
    $(wildcard include/config/LATENCYTOP) \
    $(wildcard include/config/FUNCTION_GRAPH_TRACER) \
    $(wildcard include/config/UPROBES) \
    $(wildcard include/config/BCACHE) \
    $(wildcard include/config/SECURITY) \
    $(wildcard include/config/BPF_SYSCALL) \
    $(wildcard include/config/KSTACK_ERASE) \
    $(wildcard include/config/KSTACK_ERASE_METRICS) \
    $(wildcard include/config/X86_MCE) \
    $(wildcard include/config/KRETPROBES) \
    $(wildcard include/config/RETHOOK) \
    $(wildcard include/config/ARCH_HAS_PARANOID_L1D_FLUSH) \
    $(wildcard include/config/RV) \
    $(wildcard include/config/RV_PER_TASK_MONITORS) \
    $(wildcard include/config/USER_EVENTS) \
    $(wildcard include/config/UNWIND_USER) \
    $(wildcard include/config/SCHED_PROXY_EXEC) \
    $(wildcard include/config/MEM_ALLOC_PROFILING_DEBUG) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/sched.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pid_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sem_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/shm.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/shmparam.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/shmparam.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kmsan_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/plist_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/hrtimer_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/timerqueue_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/timer_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/seccomp_types.h \
    $(wildcard include/config/SECCOMP) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/resource.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/resource.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/resource.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/resource.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/resource.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/latencytop.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/prio.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/signal_types.h \
    $(wildcard include/config/OLD_SIGACTION) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/signal.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/signal.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/signal.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/signal.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/signal-defs.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi/asm/sigcontext.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/siginfo.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/siginfo.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/syscall_user_dispatch_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/netdevice_xmit.h \
    $(wildcard include/config/NET_EGRESS) \
    $(wildcard include/config/NET_ACT_MIRRED) \
    $(wildcard include/config/NF_DUP_NETDEV) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/task_io_accounting.h \
    $(wildcard include/config/TASK_IO_ACCOUNTING) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/posix-timers_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/rseq.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kcsan.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rv.h \
    $(wildcard include/config/RV_LTL_MONITOR) \
    $(wildcard include/config/RV_REACTORS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/tracepoint-defs.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/static_key.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/unwind_deferred_types.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/kmap_size.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/kmap_size.h \
    $(wildcard include/config/DEBUG_KMAP_LOCAL) \
  /home/dyx/quard_star/linux-6.18.3/include/generated/rq-offsets.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/ext.h \
    $(wildcard include/config/EXT_GROUP_SCHED) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/context_tracking_irq.h \
    $(wildcard include/config/CONTEXT_TRACKING_IDLE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rcutree.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/maple_tree.h \
    $(wildcard include/config/MAPLE_RCU_DISABLED) \
    $(wildcard include/config/DEBUG_MAPLE_TREE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rwsem.h \
    $(wildcard include/config/RWSEM_SPIN_ON_OWNER) \
    $(wildcard include/config/DEBUG_RWSEMS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/completion.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/swait.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/uprobes.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/timer.h \
    $(wildcard include/config/DEBUG_OBJECTS_TIMERS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ktime.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/jiffies.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/jiffies.h \
  /home/dyx/quard_star/linux-6.18.3/include/generated/timeconst.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/ktime.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/timekeeping.h \
    $(wildcard include/config/POSIX_AUX_CLOCKS) \
    $(wildcard include/config/GENERIC_CMOS_UPDATE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/clocksource_ids.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/debugobjects.h \
    $(wildcard include/config/DEBUG_OBJECTS) \
    $(wildcard include/config/DEBUG_OBJECTS_FREE) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/uprobes.h \
    $(wildcard include/config/RISCV_ISA_C) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/probes.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/text-patching.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/workqueue.h \
    $(wildcard include/config/DEBUG_OBJECTS_WORK) \
    $(wildcard include/config/FREEZER) \
    $(wildcard include/config/WQ_WATCHDOG) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/alloc_tag.h \
    $(wildcard include/config/MEM_ALLOC_PROFILING_ENABLED_BY_DEFAULT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/codetag.h \
    $(wildcard include/config/CODE_TAGGING) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/workqueue_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/percpu_counter.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/percpu.h \
    $(wildcard include/config/RANDOM_KMALLOC_CACHES) \
    $(wildcard include/config/PAGE_SIZE_4KB) \
    $(wildcard include/config/NEED_PER_CPU_PAGE_FIRST_CHUNK) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mmdebug.h \
    $(wildcard include/config/DEBUG_VM) \
    $(wildcard include/config/DEBUG_VM_IRQSOFF) \
    $(wildcard include/config/DEBUG_VM_PGFLAGS) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/mmu.h \
    $(wildcard include/config/BINFMT_ELF_FDPIC) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/page-flags.h \
    $(wildcard include/config/PAGE_IDLE_FLAG) \
    $(wildcard include/config/ARCH_USES_PG_ARCH_2) \
    $(wildcard include/config/ARCH_USES_PG_ARCH_3) \
    $(wildcard include/config/MIGRATION) \
    $(wildcard include/config/HUGETLB_PAGE_OPTIMIZE_VMEMMAP) \
    $(wildcard include/config/DEBUG_KMAP_LOCAL_FORCE_MAP) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/local_lock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/local_lock_internal.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/zswap.h \
    $(wildcard include/config/ZSWAP) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/memory_hotplug.h \
    $(wildcard include/config/ARCH_HAS_ADD_PAGES) \
    $(wildcard include/config/MEMORY_HOTREMOVE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/notifier.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/srcu.h \
    $(wildcard include/config/TINY_SRCU) \
    $(wildcard include/config/NEED_SRCU_NMI_SAFE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rcu_segcblist.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/srcutree.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rcu_node_tree.h \
    $(wildcard include/config/RCU_FANOUT) \
    $(wildcard include/config/RCU_FANOUT_LEAF) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/topology.h \
    $(wildcard include/config/USE_PERCPU_NUMA_NODE_ID) \
    $(wildcard include/config/SCHED_SMT) \
    $(wildcard include/config/GENERIC_ARCH_TOPOLOGY) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/arch_topology.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/topology.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/topology.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sysctl.h \
    $(wildcard include/config/SYSCTL) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/sysctl.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/elf.h \
    $(wildcard include/config/ARCH_HAVE_EXTRA_ELF_NOTES) \
    $(wildcard include/config/ARCH_USE_GNU_PROPERTY) \
    $(wildcard include/config/ARCH_HAVE_ELF_PROT) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/elf.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/elf.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/elf-em.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/compat.h \
    $(wildcard include/config/ARCH_HAS_SYSCALL_WRAPPER) \
    $(wildcard include/config/X86_X32_ABI) \
    $(wildcard include/config/COMPAT_OLD_SIGACTION) \
    $(wildcard include/config/HARDENED_USERCOPY) \
    $(wildcard include/config/ODD_RT_SIGACTION) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sem.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/sem.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ipc.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rhashtable-types.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/ipc.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/ipcbuf.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/ipcbuf.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/sembuf.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/sembuf.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/socket.h \
    $(wildcard include/config/PROC_FS) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/socket.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/socket.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/sockios.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/sockios.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/sockios.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/uio.h \
    $(wildcard include/config/ARCH_HAS_UACCESS_FLUSHCACHE) \
    $(wildcard include/config/ARCH_HAS_COPY_MC) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ucopysize.h \
    $(wildcard include/config/HARDENED_USERCOPY_DEFAULT_ON) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/uio.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/socket.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/if.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/libc-compat.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/hdlc/ioctl.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/fs.h \
    $(wildcard include/config/FANOTIFY_ACCESS_PERMISSIONS) \
    $(wildcard include/config/READ_ONLY_THP_FOR_FS) \
    $(wildcard include/config/FS_POSIX_ACL) \
    $(wildcard include/config/CGROUP_WRITEBACK) \
    $(wildcard include/config/IMA) \
    $(wildcard include/config/FILE_LOCKING) \
    $(wildcard include/config/FSNOTIFY) \
    $(wildcard include/config/EPOLL) \
    $(wildcard include/config/UNICODE) \
    $(wildcard include/config/FS_ENCRYPTION) \
    $(wildcard include/config/FS_VERITY) \
    $(wildcard include/config/QUOTA) \
    $(wildcard include/config/FS_DAX) \
    $(wildcard include/config/BLOCK) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/vfsdebug.h \
    $(wildcard include/config/DEBUG_VFS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/wait_bit.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kdev_t.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/kdev_t.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dcache.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rculist.h \
    $(wildcard include/config/PROVE_RCU_LIST) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rculist_bl.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/list_bl.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bit_spinlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/lockref.h \
    $(wildcard include/config/ARCH_USE_CMPXCHG_LOCKREF) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/stringhash.h \
    $(wildcard include/config/DCACHE_WORD_ACCESS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/hash.h \
    $(wildcard include/config/HAVE_ARCH_HASH) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/path.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/list_lru.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/shrinker.h \
    $(wildcard include/config/SHRINKER_DEBUG) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/xarray.h \
    $(wildcard include/config/XARRAY_MULTI) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/mm.h \
    $(wildcard include/config/MMU_LAZY_TLB_REFCOUNT) \
    $(wildcard include/config/ARCH_HAS_MEMBARRIER_CALLBACKS) \
    $(wildcard include/config/ARCH_HAS_SYNC_CORE_BEFORE_USERMODE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sync_core.h \
    $(wildcard include/config/ARCH_HAS_PREPARE_SYNC_CORE_CMD) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/sync_core.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/coredump.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/membarrier.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/radix-tree.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pid.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/capability.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/capability.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/semaphore.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/fcntl.h \
    $(wildcard include/config/ARCH_32BIT_OFF_T) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/fcntl.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/fcntl.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/asm-generic/fcntl.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/openat2.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/migrate_mode.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/percpu-rwsem.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rcuwait.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/signal.h \
    $(wildcard include/config/SCHED_AUTOGROUP) \
    $(wildcard include/config/BSD_PROCESS_ACCT) \
    $(wildcard include/config/TASKSTATS) \
    $(wildcard include/config/STACK_GROWSUP) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/signal.h \
    $(wildcard include/config/DYNAMIC_SIGFRAME) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/jobctl.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/task.h \
    $(wildcard include/config/HAVE_EXIT_THREAD) \
    $(wildcard include/config/ARCH_WANTS_DYNAMIC_TASK_STRUCT) \
    $(wildcard include/config/HAVE_ARCH_THREAD_STRUCT_WHITELIST) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/uaccess.h \
    $(wildcard include/config/ARCH_HAS_SUBPAGE_FAULTS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/fault-inject-usercopy.h \
    $(wildcard include/config/FAULT_INJECTION_USERCOPY) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/nospec.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/uaccess.h \
    $(wildcard include/config/CC_HAS_ASM_GOTO_OUTPUT) \
    $(wildcard include/config/HAVE_EFFICIENT_UNALIGNED_ACCESS) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/asm-extable.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/gpr-num.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/cpufeature.h \
    $(wildcard include/config/RISCV_SCALAR_MISALIGNED) \
    $(wildcard include/config/RISCV_MISALIGNED) \
    $(wildcard include/config/RISCV_VECTOR_MISALIGNED) \
    $(wildcard include/config/RISCV_PROBE_UNALIGNED_ACCESS) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/pgtable.h \
    $(wildcard include/config/RELOCATABLE) \
    $(wildcard include/config/PHYS_RAM_BASE) \
    $(wildcard include/config/XIP_PHYS_ADDR) \
    $(wildcard include/config/RISCV_ISA_SVNAPOT) \
    $(wildcard include/config/ARCH_SUPPORTS_PMD_PFNMAP) \
    $(wildcard include/config/ARCH_SUPPORTS_PUD_PFNMAP) \
    $(wildcard include/config/PAGE_TABLE_CHECK) \
    $(wildcard include/config/ARCH_ENABLE_THP_MIGRATION) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/pgtable-bits.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/tlbflush.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/compat.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/compat.h \
    $(wildcard include/config/COMPAT_FOR_U64_ALIGNMENT) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/pgtable-64.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/page_table_check.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/extable.h \
    $(wildcard include/config/BPF_JIT) \
    $(wildcard include/config/ARCH_RV64I) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/access_ok.h \
    $(wildcard include/config/ALTERNATE_USER_ADDRESS_SPACE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cred.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/key.h \
    $(wildcard include/config/KEY_NOTIFICATIONS) \
    $(wildcard include/config/NET) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/assoc_array.h \
    $(wildcard include/config/ASSOCIATIVE_ARRAY) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/user.h \
    $(wildcard include/config/VFIO_PCI_ZDEV_KVM) \
    $(wildcard include/config/IOMMUFD) \
    $(wildcard include/config/WATCH_QUEUE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ratelimit.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/posix-timers.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/alarmtimer.h \
    $(wildcard include/config/RTC_CLASS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/hrtimer.h \
    $(wildcard include/config/HIGH_RES_TIMERS) \
    $(wildcard include/config/TIME_LOW_RES) \
    $(wildcard include/config/TIMERFD) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/hrtimer_defs.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/timerqueue.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rcuref.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rcu_sync.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/delayed_call.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/uuid.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/errseq.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ioprio.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/rt.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/iocontext.h \
    $(wildcard include/config/BLK_ICQ) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/ioprio.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/fs_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mount.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mnt_idmapping.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/slab.h \
    $(wildcard include/config/FAILSLAB) \
    $(wildcard include/config/KFENCE) \
    $(wildcard include/config/SLUB_TINY) \
    $(wildcard include/config/SLUB_DEBUG) \
    $(wildcard include/config/SLAB_BUCKETS) \
    $(wildcard include/config/KVFREE_RCU_BATCHED) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/percpu-refcount.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kasan.h \
    $(wildcard include/config/KASAN_STACK) \
    $(wildcard include/config/KASAN_VMALLOC) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kasan-enabled.h \
    $(wildcard include/config/ARCH_DEFER_KASAN) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kasan-tags.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rw_hint.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/file_ref.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/unicode.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/fs.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/quota.h \
    $(wildcard include/config/QUOTA_NETLINK_INTERFACE) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/dqblk_xfs.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dqblk_v1.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dqblk_v2.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dqblk_qtree.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/projid.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/quota.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/aio_abi.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/unistd.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/unistd.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi/asm/unistd.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/uapi/asm/unistd_64.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/syscall_wrapper.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/uapi/asm/elf.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/cacheinfo.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cacheinfo.h \
    $(wildcard include/config/ACPI_PPTT) \
    $(wildcard include/config/ARM) \
    $(wildcard include/config/ARCH_HAS_CPU_CACHE_ALIASING) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cpuhplock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kobject.h \
    $(wildcard include/config/UEVENT_HELPER) \
    $(wildcard include/config/DEBUG_KOBJECT_RELEASE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sysfs.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kernfs.h \
    $(wildcard include/config/KERNFS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/idr.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kobject_ns.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/moduleparam.h \
    $(wildcard include/config/ALPHA) \
    $(wildcard include/config/PPC64) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rbtree_latch.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/error-injection.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/error-injection.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dynamic_debug.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/module.h \
    $(wildcard include/config/MODULE_SECTIONS) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/module.h \
    $(wildcard include/config/HAVE_MOD_ARCH_SPECIFIC) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pci.h \
    $(wildcard include/config/PCI_IOV) \
    $(wildcard include/config/PCIEAER) \
    $(wildcard include/config/PCIEPORTBUS) \
    $(wildcard include/config/PCIEASPM) \
    $(wildcard include/config/HOTPLUG_PCI_PCIE) \
    $(wildcard include/config/PCIE_PTM) \
    $(wildcard include/config/PCI_MSI) \
    $(wildcard include/config/PCIE_DPC) \
    $(wildcard include/config/PCI_ATS) \
    $(wildcard include/config/PCI_PRI) \
    $(wildcard include/config/PCI_PASID) \
    $(wildcard include/config/PCI_P2PDMA) \
    $(wildcard include/config/PCI_DOE) \
    $(wildcard include/config/PCI_NPEM) \
    $(wildcard include/config/PCIE_TPH) \
    $(wildcard include/config/PCI_DOMAINS_GENERIC) \
    $(wildcard include/config/PCI) \
    $(wildcard include/config/HOTPLUG_PCI) \
    $(wildcard include/config/DEBUG_FS) \
    $(wildcard include/config/PCI_DOMAINS) \
    $(wildcard include/config/ACPI) \
    $(wildcard include/config/PCI_QUIRKS) \
    $(wildcard include/config/PCI_MMCONFIG) \
    $(wildcard include/config/ACPI_MCFG) \
    $(wildcard include/config/OF) \
    $(wildcard include/config/X86) \
    $(wildcard include/config/EEH) \
    $(wildcard include/config/S390) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mod_devicetable.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/mei.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/mei_uuid.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ioport.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/device.h \
    $(wildcard include/config/GENERIC_MSI_IRQ) \
    $(wildcard include/config/ENERGY_MODEL) \
    $(wildcard include/config/PINCTRL) \
    $(wildcard include/config/ARCH_HAS_DMA_OPS) \
    $(wildcard include/config/DMA_DECLARE_COHERENT) \
    $(wildcard include/config/DMA_CMA) \
    $(wildcard include/config/SWIOTLB) \
    $(wildcard include/config/SWIOTLB_DYNAMIC) \
    $(wildcard include/config/ARCH_HAS_SYNC_DMA_FOR_DEVICE) \
    $(wildcard include/config/ARCH_HAS_SYNC_DMA_FOR_CPU) \
    $(wildcard include/config/ARCH_HAS_SYNC_DMA_FOR_CPU_ALL) \
    $(wildcard include/config/DMA_OPS_BYPASS) \
    $(wildcard include/config/DMA_NEED_SYNC) \
    $(wildcard include/config/IOMMU_DMA) \
    $(wildcard include/config/PM) \
    $(wildcard include/config/PM_SLEEP) \
    $(wildcard include/config/DEVTMPFS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dev_printk.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/energy_model.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/cpufreq.h \
    $(wildcard include/config/CPU_FREQ) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/topology.h \
    $(wildcard include/config/SCHED_CLUSTER) \
    $(wildcard include/config/SCHED_MC) \
    $(wildcard include/config/CPU_FREQ_GOV_SCHEDUTIL) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/idle.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sched/sd_flags.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/klist.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pm.h \
    $(wildcard include/config/VT_CONSOLE_SLEEP) \
    $(wildcard include/config/CXL_SUSPEND) \
    $(wildcard include/config/PM_CLK) \
    $(wildcard include/config/PM_GENERIC_DOMAINS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/device/bus.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/device/class.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/device/devres.h \
    $(wildcard include/config/HAS_IOMEM) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/device/driver.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/device.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/device.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pm_wakeup.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/interrupt.h \
    $(wildcard include/config/IRQ_FORCED_THREADING) \
    $(wildcard include/config/GENERIC_IRQ_PROBE) \
    $(wildcard include/config/IRQ_TIMINGS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/hardirq.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/context_tracking_state.h \
    $(wildcard include/config/CONTEXT_TRACKING_USER) \
    $(wildcard include/config/CONTEXT_TRACKING) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ftrace_irq.h \
    $(wildcard include/config/HWLAT_TRACER) \
    $(wildcard include/config/OSNOISE_TRACER) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/vtime.h \
    $(wildcard include/config/VIRT_CPU_ACCOUNTING) \
    $(wildcard include/config/IRQ_TIME_ACCOUNTING) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/hardirq.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/hardirq.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/irq.h \
    $(wildcard include/config/GENERIC_IRQ_EFFECTIVE_AFF_MASK) \
    $(wildcard include/config/GENERIC_IRQ_IPI) \
    $(wildcard include/config/IRQ_DOMAIN_HIERARCHY) \
    $(wildcard include/config/DEPRECATED_IRQ_CPU_ONOFFLINE) \
    $(wildcard include/config/GENERIC_IRQ_MIGRATION) \
    $(wildcard include/config/GENERIC_PENDING_IRQ) \
    $(wildcard include/config/HARDIRQS_SW_RESEND) \
    $(wildcard include/config/GENERIC_IRQ_CHIP) \
    $(wildcard include/config/GENERIC_IRQ_MULTI_HANDLER) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/irqhandler.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/io.h \
    $(wildcard include/config/HAS_IOPORT_MAP) \
    $(wildcard include/config/STRICT_DEVMEM) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/io.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pgtable.h \
    $(wildcard include/config/PGTABLE_LEVELS) \
    $(wildcard include/config/HIGHPTE) \
    $(wildcard include/config/ARCH_HAS_NONLEAF_PMD_YOUNG) \
    $(wildcard include/config/ARCH_HAS_HW_PTE_YOUNG) \
    $(wildcard include/config/GUP_GET_PXX_LOW_HIGH) \
    $(wildcard include/config/ARCH_WANT_PMD_MKWRITE) \
    $(wildcard include/config/HAVE_ARCH_TRANSPARENT_HUGEPAGE_PUD) \
    $(wildcard include/config/HAVE_ARCH_SOFT_DIRTY) \
    $(wildcard include/config/HAVE_ARCH_HUGE_VMAP) \
    $(wildcard include/config/X86_ESPFIX64) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/pgtable_uffd.h \
    $(wildcard include/config/HAVE_ARCH_USERFAULTFD_WP) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/early_ioremap.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/early_ioremap.h \
    $(wildcard include/config/GENERIC_EARLY_IOREMAP) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/mmio.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/io.h \
    $(wildcard include/config/GENERIC_IOMAP) \
    $(wildcard include/config/TRACE_MMIO_ACCESS) \
    $(wildcard include/config/HAS_IOPORT) \
    $(wildcard include/config/GENERIC_IOREMAP) \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/pci_iomap.h \
    $(wildcard include/config/NO_GENERIC_PCI_IOPORT_MAP) \
    $(wildcard include/config/GENERIC_PCI_IOMAP) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/logic_pio.h \
    $(wildcard include/config/INDIRECT_PIO) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/fwnode.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/irq.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/irq.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/irq_regs.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/irq_regs.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/irqdesc.h \
    $(wildcard include/config/GENERIC_IRQ_STAT_SNAPSHOT) \
    $(wildcard include/config/GENERIC_IRQ_DEBUGFS) \
    $(wildcard include/config/SPARSE_IRQ) \
    $(wildcard include/config/IRQ_DOMAIN) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/hw_irq.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/hw_irq.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/sections.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/sections.h \
    $(wildcard include/config/HAVE_FUNCTION_DESCRIPTORS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mm.h \
    $(wildcard include/config/HAVE_ARCH_MMAP_RND_BITS) \
    $(wildcard include/config/HAVE_ARCH_MMAP_RND_COMPAT_BITS) \
    $(wildcard include/config/MEM_SOFT_DIRTY) \
    $(wildcard include/config/ARCH_USES_HIGH_VMA_FLAGS) \
    $(wildcard include/config/ARCH_HAS_PKEYS) \
    $(wildcard include/config/ARCH_PKEY_BITS) \
    $(wildcard include/config/X86_USER_SHADOW_STACK) \
    $(wildcard include/config/ARM64_GCS) \
    $(wildcard include/config/PARISC) \
    $(wildcard include/config/SPARC64) \
    $(wildcard include/config/ARM64_MTE) \
    $(wildcard include/config/HAVE_ARCH_USERFAULTFD_MINOR) \
    $(wildcard include/config/PPC32) \
    $(wildcard include/config/FIND_NORMAL_PAGE) \
    $(wildcard include/config/SHMEM) \
    $(wildcard include/config/HAVE_GIGANTIC_FOLIOS) \
    $(wildcard include/config/ARCH_HAS_PTE_SPECIAL) \
    $(wildcard include/config/SPLIT_PTE_PTLOCKS) \
    $(wildcard include/config/DEBUG_VM_RB) \
    $(wildcard include/config/PAGE_POISONING) \
    $(wildcard include/config/INIT_ON_ALLOC_DEFAULT_ON) \
    $(wildcard include/config/INIT_ON_FREE_DEFAULT_ON) \
    $(wildcard include/config/DEBUG_PAGEALLOC) \
    $(wildcard include/config/ARCH_WANT_OPTIMIZE_DAX_VMEMMAP) \
    $(wildcard include/config/HUGETLBFS) \
    $(wildcard include/config/MAPPING_DIRTY_HELPERS) \
    $(wildcard include/config/MSEAL_SYSTEM_MAPPINGS) \
    $(wildcard include/config/PAGE_POOL) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pgalloc_tag.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mmap_lock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/range.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/page_ext.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/stacktrace.h \
    $(wildcard include/config/ARCH_STACKWALK) \
    $(wildcard include/config/STACKTRACE) \
    $(wildcard include/config/HAVE_RELIABLE_STACKTRACE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/page_ref.h \
    $(wildcard include/config/DEBUG_PAGE_REF) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/memremap.h \
    $(wildcard include/config/DEVICE_PRIVATE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/huge_mm.h \
    $(wildcard include/config/PGTABLE_HAS_HUGE_LEAVES) \
    $(wildcard include/config/PERSISTENT_HUGE_ZERO_FOLIO) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/vmstat.h \
    $(wildcard include/config/VM_EVENT_COUNTERS) \
    $(wildcard include/config/DEBUG_TLBFLUSH) \
    $(wildcard include/config/PER_VMA_LOCK_STATS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/vm_event_item.h \
    $(wildcard include/config/MEMORY_BALLOON) \
    $(wildcard include/config/BALLOON_COMPACTION) \
    $(wildcard include/config/DEBUG_STACK_USAGE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/resource_ext.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/msi_api.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/pci.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/pci_regs.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pci_ids.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dmapool.h \
    $(wildcard include/config/HAS_DMA) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/scatterlist.h \
    $(wildcard include/config/NEED_SG_DMA_LENGTH) \
    $(wildcard include/config/NEED_SG_DMA_FLAGS) \
    $(wildcard include/config/DEBUG_SG) \
    $(wildcard include/config/SGL_ALLOC) \
    $(wildcard include/config/ARCH_NO_SG_CHAIN) \
    $(wildcard include/config/SG_POOL) \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/pci.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dma-mapping.h \
    $(wildcard include/config/DMA_API_DEBUG) \
    $(wildcard include/config/NEED_DMA_MAP_STATE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dma-direction.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/pci.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/etherdevice.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/if_ether.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/skbuff.h \
    $(wildcard include/config/NF_CONNTRACK) \
    $(wildcard include/config/BRIDGE_NETFILTER) \
    $(wildcard include/config/NET_TC_SKB_EXT) \
    $(wildcard include/config/MAX_SKB_FRAGS) \
    $(wildcard include/config/NET_SOCK_MSG) \
    $(wildcard include/config/SKB_EXTENSIONS) \
    $(wildcard include/config/NET_XGRESS) \
    $(wildcard include/config/WIRELESS) \
    $(wildcard include/config/IPV6_NDISC_NODETYPE) \
    $(wildcard include/config/IP_VS) \
    $(wildcard include/config/NETFILTER_XT_TARGET_TRACE) \
    $(wildcard include/config/NF_TABLES) \
    $(wildcard include/config/NET_SWITCHDEV) \
    $(wildcard include/config/NET_REDIRECT) \
    $(wildcard include/config/NETFILTER_SKIP_EGRESS) \
    $(wildcard include/config/SKB_DECRYPTED) \
    $(wildcard include/config/IP_SCTP) \
    $(wildcard include/config/NET_SCHED) \
    $(wildcard include/config/NET_RX_BUSY_POLL) \
    $(wildcard include/config/XPS) \
    $(wildcard include/config/NETWORK_SECMARK) \
    $(wildcard include/config/DEBUG_NET) \
    $(wildcard include/config/FAIL_SKB_REALLOC) \
    $(wildcard include/config/NETWORK_PHY_TIMESTAMPING) \
    $(wildcard include/config/XFRM) \
    $(wildcard include/config/MPTCP) \
    $(wildcard include/config/MCTP_FLOWS) \
    $(wildcard include/config/INET_PSP) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bvec.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/highmem.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cacheflush.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/cacheflush.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/cacheflush.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kmsan.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/highmem-internal.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/checksum.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/checksum.h \
    $(wildcard include/config/32BIT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/in6.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/in6.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/checksum.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/netdev_features.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/flow_dissector.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/siphash.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/if_ether.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/pkt_cls.h \
    $(wildcard include/config/NET_CLS_ACT) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/pkt_sched.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/if_packet.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/page_frag_cache.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/flow.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/inet_dscp.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/netfilter/nf_conntrack_common.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/netfilter/nf_conntrack_common.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/net_debug.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/dropreason-core.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netmem.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/netdevice.h \
    $(wildcard include/config/DCB) \
    $(wildcard include/config/HYPERV_NET) \
    $(wildcard include/config/WLAN) \
    $(wildcard include/config/AX25) \
    $(wildcard include/config/MAC80211_MESH) \
    $(wildcard include/config/NET_IPIP) \
    $(wildcard include/config/NET_IPGRE) \
    $(wildcard include/config/IPV6_SIT) \
    $(wildcard include/config/IPV6_TUNNEL) \
    $(wildcard include/config/NETPOLL) \
    $(wildcard include/config/XDP_SOCKETS) \
    $(wildcard include/config/BQL) \
    $(wildcard include/config/RFS_ACCEL) \
    $(wildcard include/config/FCOE) \
    $(wildcard include/config/XFRM_OFFLOAD) \
    $(wildcard include/config/NET_POLL_CONTROLLER) \
    $(wildcard include/config/LIBFCOE) \
    $(wildcard include/config/NET_SHAPER) \
    $(wildcard include/config/NETFILTER_EGRESS) \
    $(wildcard include/config/WIRELESS_EXT) \
    $(wildcard include/config/NET_L3_MASTER_DEV) \
    $(wildcard include/config/IPV6) \
    $(wildcard include/config/TLS_DEVICE) \
    $(wildcard include/config/VLAN_8021Q) \
    $(wildcard include/config/NET_DSA) \
    $(wildcard include/config/TIPC) \
    $(wildcard include/config/ATALK) \
    $(wildcard include/config/CFG80211) \
    $(wildcard include/config/IEEE802154) \
    $(wildcard include/config/6LOWPAN) \
    $(wildcard include/config/MPLS_ROUTING) \
    $(wildcard include/config/MCTP) \
    $(wildcard include/config/NETFILTER_INGRESS) \
    $(wildcard include/config/PCPU_DEV_REFCNT) \
    $(wildcard include/config/GARP) \
    $(wildcard include/config/MRP) \
    $(wildcard include/config/NET_DROP_MONITOR) \
    $(wildcard include/config/CGROUP_NET_PRIO) \
    $(wildcard include/config/MACSEC) \
    $(wildcard include/config/DPLL) \
    $(wildcard include/config/DIMLIB) \
    $(wildcard include/config/RPS) \
    $(wildcard include/config/NET_FLOW_LIMIT) \
    $(wildcard include/config/NET_DEV_REFCNT_TRACKER) \
    $(wildcard include/config/ETHTOOL_NETLINK) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/delay.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/delay.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/prefetch.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/local.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/local.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/dynamic_queue_limits.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/net_namespace.h \
    $(wildcard include/config/NF_FLOW_TABLE) \
    $(wildcard include/config/UNIX) \
    $(wildcard include/config/IEEE802154_6LOWPAN) \
    $(wildcard include/config/NETFILTER) \
    $(wildcard include/config/WEXT_CORE) \
    $(wildcard include/config/MPLS) \
    $(wildcard include/config/CAN) \
    $(wildcard include/config/CRYPTO_USER) \
    $(wildcard include/config/SMC) \
    $(wildcard include/config/DEBUG_NET_SMALL_RTNL) \
    $(wildcard include/config/NET_NS) \
    $(wildcard include/config/NET_NS_REFCNT_TRACKER) \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/core.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/mib.h \
    $(wildcard include/config/XFRM_STATISTICS) \
    $(wildcard include/config/TLS) \
  /home/dyx/quard_star/linux-6.18.3/include/net/snmp.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/snmp.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/u64_stats_sync.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/local64.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/local64.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/unix.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/packet.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/ipv4.h \
    $(wildcard include/config/IP_ROUTE_MULTIPATH) \
    $(wildcard include/config/NET_UDP_TUNNEL) \
    $(wildcard include/config/IP_MULTIPLE_TABLES) \
    $(wildcard include/config/IP_ROUTE_CLASSID) \
    $(wildcard include/config/IP_MROUTE) \
    $(wildcard include/config/IP_MROUTE_MULTIPLE_TABLES) \
  /home/dyx/quard_star/linux-6.18.3/include/net/inet_frag.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/ipv6.h \
    $(wildcard include/config/IPV6_MULTIPLE_TABLES) \
    $(wildcard include/config/IPV6_SUBTREES) \
    $(wildcard include/config/IPV6_MROUTE) \
    $(wildcard include/config/IPV6_MROUTE_MULTIPLE_TABLES) \
    $(wildcard include/config/NF_DEFRAG_IPV6) \
  /home/dyx/quard_star/linux-6.18.3/include/net/dst_ops.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/icmpv6.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/nexthop.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/ieee802154_6lowpan.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/sctp.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/netfilter.h \
    $(wildcard include/config/LWTUNNEL) \
    $(wildcard include/config/NETFILTER_FAMILY_ARP) \
    $(wildcard include/config/NETFILTER_FAMILY_BRIDGE) \
    $(wildcard include/config/NF_DEFRAG_IPV4) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/netfilter_defs.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/netfilter.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/in.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/in.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/conntrack.h \
    $(wildcard include/config/NF_CT_PROTO_SCTP) \
    $(wildcard include/config/NF_CT_PROTO_GRE) \
    $(wildcard include/config/NF_CONNTRACK_EVENTS) \
    $(wildcard include/config/NF_CONNTRACK_LABELS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/netfilter/nf_conntrack_tcp.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/netfilter/nf_conntrack_tcp.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/netfilter/nf_conntrack_sctp.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/netfilter/nf_conntrack_sctp.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/netfilter/nf_conntrack_tuple_common.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/nftables.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/xfrm.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/xfrm.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/mpls.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/can.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/xdp.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/smc.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/bpf.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netns/mctp.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/hashtable.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/net_trackers.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ref_tracker.h \
    $(wildcard include/config/REF_TRACKER) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/stackdepot.h \
    $(wildcard include/config/STACKDEPOT) \
    $(wildcard include/config/STACKDEPOT_MAX_FRAMES) \
    $(wildcard include/config/STACKDEPOT_ALWAYS_INIT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ns_common.h \
    $(wildcard include/config/IPC_NS) \
    $(wildcard include/config/PID_NS) \
    $(wildcard include/config/TIME_NS) \
    $(wildcard include/config/UTS_NS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/seq_file_net.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/seq_file.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/string_helpers.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/ctype.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/string_choices.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/netprio_cgroup.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cgroup.h \
    $(wildcard include/config/DEBUG_CGROUP_REF) \
    $(wildcard include/config/CGROUP_CPUACCT) \
    $(wildcard include/config/SOCK_CGROUP_DATA) \
    $(wildcard include/config/CGROUP_DATA) \
    $(wildcard include/config/CGROUP_BPF) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/cgroupstats.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/taskstats.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/nsproxy.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/user_namespace.h \
    $(wildcard include/config/INOTIFY_USER) \
    $(wildcard include/config/FANOTIFY) \
    $(wildcard include/config/BINFMT_MISC) \
    $(wildcard include/config/PERSISTENT_KEYRINGS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rculist_nulls.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kernel_stat.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cgroup-defs.h \
    $(wildcard include/config/CGROUP_NET_CLASSID) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bpf-cgroup-defs.h \
    $(wildcard include/config/BPF_LSM) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/psi_types.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kthread.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cgroup_subsys.h \
    $(wildcard include/config/CGROUP_DEVICE) \
    $(wildcard include/config/CGROUP_FREEZER) \
    $(wildcard include/config/CGROUP_PERF) \
    $(wildcard include/config/CGROUP_HUGETLB) \
    $(wildcard include/config/CGROUP_PIDS) \
    $(wildcard include/config/CGROUP_RDMA) \
    $(wildcard include/config/CGROUP_MISC) \
    $(wildcard include/config/CGROUP_DMEM) \
    $(wildcard include/config/CGROUP_DEBUG) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cgroup_namespace.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cgroup_refcnt.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/neighbour.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/netlink.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/scm.h \
    $(wildcard include/config/SECURITY_NETWORK) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/net.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/once.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/sockptr.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/net.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/file.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/security.h \
    $(wildcard include/config/SECURITY_INFINIBAND) \
    $(wildcard include/config/SECURITY_NETWORK_XFRM) \
    $(wildcard include/config/SECURITY_PATH) \
    $(wildcard include/config/SECURITYFS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kernel_read_file.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bpf.h \
    $(wildcard include/config/DEBUG_KERNEL) \
    $(wildcard include/config/FINEIBT) \
    $(wildcard include/config/BPF_JIT_ALWAYS_ON) \
    $(wildcard include/config/INET) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/bpf.h \
    $(wildcard include/config/BPF_LIRC_MODE2) \
    $(wildcard include/config/EFFICIENT_UNALIGNED_ACCESS) \
    $(wildcard include/config/BPF_KPROBE_OVERRIDE) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/bpf_common.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/filter.h \
  /home/dyx/quard_star/linux-6.18.3/include/crypto/sha2.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/kallsyms.h \
    $(wildcard include/config/KALLSYMS_ALL) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bpfptr.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/btf.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bsearch.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/btf_ids.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/btf.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/rcupdate_trace.h \
    $(wildcard include/config/TASKS_TRACE_RCU_READ_MB) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/static_call.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cpu.h \
    $(wildcard include/config/GENERIC_CPU_DEVICES) \
    $(wildcard include/config/PM_SLEEP_SMP) \
    $(wildcard include/config/PM_SLEEP_SMP_NONZERO_CPU) \
    $(wildcard include/config/ARCH_HAS_CPU_FINALIZE_INIT) \
    $(wildcard include/config/CPU_MITIGATIONS) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/node.h \
    $(wildcard include/config/HMEM_REPORTING) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cpuhotplug.h \
    $(wildcard include/config/HOTPLUG_CORE_SYNC_DEAD) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cpu_smt.h \
    $(wildcard include/config/HOTPLUG_SMT) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/memcontrol.h \
    $(wildcard include/config/MEMCG_NMI_SAFETY_REQUIRES_ATOMIC) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/page_counter.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/vmpressure.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/eventfd.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/eventfd.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/writeback.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/flex_proportions.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/backing-dev-defs.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/blk_types.h \
    $(wildcard include/config/FAIL_MAKE_REQUEST) \
    $(wildcard include/config/BLK_CGROUP_IOCOST) \
    $(wildcard include/config/BLK_INLINE_ENCRYPTION) \
    $(wildcard include/config/BLK_DEV_INTEGRITY) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/pagevec.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bio.h \
    $(wildcard include/config/BLK_DEV_ZONED) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/mempool.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/cfi.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/asm/cfi.h \
  /home/dyx/quard_star/linux-6.18.3/arch/riscv/include/generated/asm/rqspinlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/asm-generic/rqspinlock.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bpf_types.h \
    $(wildcard include/config/NETFILTER_BPF_LINK) \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/lsm.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/lsm/selinux.h \
    $(wildcard include/config/SECURITY_SELINUX) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/lsm/smack.h \
    $(wildcard include/config/SECURITY_SMACK) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/lsm/apparmor.h \
    $(wildcard include/config/SECURITY_APPARMOR) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/lsm/bpf.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/compat.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/netlink.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/netdevice.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/if_link.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/if_link.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/if_bonding.h \
  /home/dyx/quard_star/linux-6.18.3/include/uapi/linux/netdev.h \
  /home/dyx/quard_star/linux-6.18.3/include/net/neighbour_tables.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/crc32.h \
    $(wildcard include/config/CRC32_ARCH) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/bitrev.h \
    $(wildcard include/config/HAVE_ARCH_BITREVERSE) \
  /home/dyx/quard_star/linux-6.18.3/include/linux/unaligned.h \
  /home/dyx/quard_star/linux-6.18.3/include/linux/unaligned/packed_struct.h \
  /home/dyx/quard_star/linux-6.18.3/include/vdso/unaligned.h \
  quard_star_net.h \

quard_star_net_drv.o: $(deps_quard_star_net_drv.o)

$(deps_quard_star_net_drv.o):
