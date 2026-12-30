KERN_DIR ?= $(abspath ../linux-6.18.3)
CROSS_COMPILE ?= riscv64-linux-gnu-
ARCH ?= riscv

obj-m := quard_star_dma_drv.o my_test_dev.o quard_star_net_drv.o

all: modules qs_dma_test qs_dma_stress

modules:
	make -C $(KERN_DIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

# 用户态测试程序（交叉编译给 guest 用，-static 不依赖动态库）
qs_dma_test: qs_dma_test.c
	$(CROSS_COMPILE)gcc -static -o $@ $< -Wall

# 用户态 DMA 压测程序
qs_dma_stress: qs_dma_stress.c
	$(CROSS_COMPILE)gcc -static -o $@ $< -Wall


clean:
	make -C $(KERN_DIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean
	@rm -f qs_dma_test qs_dma_stress

.PHONY: all clean distclean install modules qs_dma_test qs_dma_stress

# 额外清理：把外部模块目录里残留的杂项也删掉（更“干净”）
distclean: clean
	@rm -f *.o *.ko *.mod *.mod.c modules.order Module.symvers
	@rm -f .*.cmd .*.d
	@rm -rf .tmp_versions

# 安装模块到 rootfs（BusyBox 根文件系统目录）
# 用法示例：
#   make install INSTALL_MOD_PATH=/path/to/rootfs
install: all
	@mkdir -p "$(INSTALL_MOD_PATH)/lib/modules"
	@make -C $(KERN_DIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) \
		modules_install INSTALL_MOD_PATH="$(INSTALL_MOD_PATH)"
