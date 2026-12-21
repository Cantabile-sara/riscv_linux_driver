#include "qemu/osdep.h"
#include "qemu/units.h"
#include "qemu/error-report.h"
#include "qemu/guest-random.h"
#include "qapi/error.h"
#include "hw/boards.h"
#include "hw/loader.h"
#include "hw/sysbus.h"
#include "hw/qdev-properties.h"
#include "hw/char/serial.h"
#include "target/riscv/cpu.h"

#include "hw/riscv/riscv_hart.h"
#include "hw/riscv/quard_star.h"
#include "hw/riscv/boot.h"
#include "hw/riscv/numa.h"
#include "hw/intc/riscv_aclint.h"
#include "hw/intc/riscv_aplic.h"
#include "hw/intc/riscv_imsic.h"
#include "hw/platform-bus.h"
#include "hw/intc/sifive_plic.h"
#include "hw/misc/sifive_test.h"
#include "hw/pci-host/gpex.h"

#include "chardev/char.h"
#include "system/blockdev.h"
#include "system/device_tree.h"
#include "system/system.h"
#include "system/kvm.h"
#include "system/tpm.h"
#include "hw/pci/pci.h"
#include "hw/pci-host/gpex.h"
#include "hw/display/ramfb.h"
#include "hw/acpi/aml-build.h"
#include "qapi/qapi-visit-common.h"
/*
    
*/
static const MemMapEntry quard_star_memmap[] = {
    [QUARD_STAR_MROM]        = {          0x0,        0x8000 },
    [QUARD_STAR_SRAM]        = {       0x8000,       0x10000 },
    [QUARD_STAR_CLINT]       = {   0x02000000,       0x10000 },
    [QUARD_STAR_PLIC]        = {   0x0c000000,     0x4000000 },
    [QUARD_STAR_UART0]       = {   0x10000000,        0x1000 },
    [QUARD_STAR_UART1]       = {   0x10001000,        0x1000 },
    [QUARD_STAR_UART2]       = {   0x10002000,        0x1000 },
    [QUARD_STAR_RTC]         = {   0x10003000,        0x1000 },
    // 在 quard_star_memmap[] 中，QUARD_STAR_FLASH 之前添加：
    [QUARD_STAR_PCIE_PIO]    = {   0x03000000,       0x10000 },   // 64KB PIO
    [QUARD_STAR_PCIE_ECAM]   = {   0x30000000,    0x10000000 },   // 256MB ECAM 配置空间
    [QUARD_STAR_PCIE_MMIO]   = {   0x40000000,    0x40000000 },   // 1GB MMIO 空间
    
    [QUARD_STAR_FLASH]       = {   0x20000000,     0x8000000 },
    [QUARD_STAR_DRAM]        = {   0x80000000,    0x40000000 }, 
};

// MachineState *machine: 指的是 整台虚拟硬件机器(即虚拟板子quard-start)
static void quard_star_cpu_create(MachineState *machine){
    int i, base_hartid, hart_count;
    char *soc_name;

    QuardStarState *s = RISCV_VIRT_MACHINE(machine);

    // 获取当前 machine 有多少个 socket/NUMA node author:wzx
    if (QUARD_STAR_SOCKETS_MAX < riscv_socket_count(machine)) {
        error_report("number of sockets/nodes should be less than %d",
            QUARD_STAR_SOCKETS_MAX);
        exit(1);
    }
    // au:wzx 开始按 socket 创建 CPU
    for (i = 0; i < riscv_socket_count(machine); i++) {
        if (!riscv_socket_check_hartids(machine, i)) {
            error_report("discontinuous hartids in socket%d", i);
            exit(1);
        }
        // 获取这个 socket 的第一个 hartid 
        base_hartid = riscv_socket_first_hartid(machine, i);
        if (base_hartid < 0) {
            error_report("can't find hartid base for socket%d", i);
            exit(1);
        }
        // 获取这个 socket 里有几个 hart
        hart_count = riscv_socket_hart_count(machine, i);
        if (hart_count < 0) {
            error_report("can't find hart count for socket%d", i);
            exit(1);
        }
        // 给这个 socket 生成一个对象名字
        soc_name = g_strdup_printf("soc%d", i);
        // 在当前 machine 对象下面创建一个子对象，名字为soci,
        // 对象类型为：TYPE_RISCV_HART_ARRAY，保存到s->soc[i]

        object_initialize_child(OBJECT(machine), soc_name, &s->soc[i],
                                TYPE_RISCV_HART_ARRAY);
        g_free(soc_name);
        object_property_set_str(OBJECT(&s->soc[i]), "cpu-type",
                                machine->cpu_type, &error_abort);
        object_property_set_int(OBJECT(&s->soc[i]), "hartid-base",
                                base_hartid, &error_abort);
        object_property_set_int(OBJECT(&s->soc[i]), "num-harts",
                                hart_count, &error_abort);
        sysbus_realize(SYS_BUS_DEVICE(&s->soc[i]), &error_abort);
    }

}

/* 创建内存 */
// 给这块虚拟板子创建基础存储空间，
// 并把 CPU 复位后第一段执行代码放到 MROM 中，
// 让 CPU 最终跳到 Flash 启动
static void quard_star_memory_create(MachineState *machine)
{
    QuardStarState *s = RISCV_VIRT_MACHINE(machine);
    // 这里的 system_memory 是整台虚拟机的物理地址空间。
    // 后面创建的 DRAM、SRAM、MROM 都会作为子区域挂到这个物理地址空间里
    MemoryRegion *system_memory = get_system_memory();
    //分配三片存储空间 dram sram mrom
    MemoryRegion *dram_mem = g_new(MemoryRegion, 1);  //DRAM
    MemoryRegion *sram_mem = g_new(MemoryRegion, 1);  //SRAM
    MemoryRegion *mask_rom = g_new(MemoryRegion, 1);  //MROM  

    // 初始化并映射
    memory_region_init_ram(dram_mem, NULL, "riscv_quard_star_board.dram",
                           quard_star_memmap[QUARD_STAR_DRAM].size, &error_fatal);
    memory_region_add_subregion(system_memory, 
                                quard_star_memmap[QUARD_STAR_DRAM].base, dram_mem);

    memory_region_init_ram(sram_mem, NULL, "riscv_quard_star_board.sram",
                           quard_star_memmap[QUARD_STAR_SRAM].size, &error_fatal);
    memory_region_add_subregion(system_memory, 
                                quard_star_memmap[QUARD_STAR_SRAM].base, sram_mem);

    memory_region_init_rom(mask_rom, NULL, "riscv_quard_star_board.mrom",
                           quard_star_memmap[QUARD_STAR_MROM].size, &error_fatal);
    memory_region_add_subregion(system_memory, 
                                quard_star_memmap[QUARD_STAR_MROM].base, mask_rom);
    /* 从0号cpu开始加载复位程序，随后跳转到 flash位置开始执行*/
    riscv_setup_rom_reset_vec(machine, &s->soc[0], 
                              quard_star_memmap[QUARD_STAR_FLASH].base,
                              quard_star_memmap[QUARD_STAR_MROM].base,
                              quard_star_memmap[QUARD_STAR_MROM].size,
                              0x0, 0x0);
}

/* 创建flash并映射 */
static void quard_star_flash_create(MachineState *machine)
{
    #define QUARD_STAR_FLASH_SECTOR_SIZE (256 * KiB)  //0x40000
    QuardStarState *s = RISCV_VIRT_MACHINE(machine);
    MemoryRegion *system_memory = get_system_memory();
    DeviceState *dev = qdev_new(TYPE_PFLASH_CFI01); // 创建 pflash 设备

    qdev_prop_set_uint64(dev, "sector-length", QUARD_STAR_FLASH_SECTOR_SIZE);
    qdev_prop_set_uint8(dev, "width", 4);
    qdev_prop_set_uint8(dev, "device-width", 2);
    qdev_prop_set_bit(dev, "big-endian", false);
    qdev_prop_set_uint16(dev, "id0", 0x89);
    qdev_prop_set_uint16(dev, "id1", 0x18);
    qdev_prop_set_uint16(dev, "id2", 0x00);
    qdev_prop_set_uint16(dev, "id3", 0x00);
    qdev_prop_set_string(dev, "name","quard-star.flash0");

    // 把 Flash 作为 machine 的子对象
    object_property_add_child(OBJECT(s), "quard-star.flash0", OBJECT(dev));
    // 添加 pflash0 别名
    object_property_add_alias(OBJECT(s), "pflash0",
                              OBJECT(dev), "drive");

    s->flash = PFLASH_CFI01(dev);
    pflash_cfi01_legacy_drive(s->flash,drive_get(IF_PFLASH, 0, 0));

    hwaddr flashsize = quard_star_memmap[QUARD_STAR_FLASH].size;
    hwaddr flashbase = quard_star_memmap[QUARD_STAR_FLASH].base;

    // 设置 Flash block 数量
    assert(QEMU_IS_ALIGNED(flashsize, QUARD_STAR_FLASH_SECTOR_SIZE));
    assert(flashsize / QUARD_STAR_FLASH_SECTOR_SIZE <= UINT32_MAX);
    qdev_prop_set_uint32(dev, "num-blocks", flashsize / QUARD_STAR_FLASH_SECTOR_SIZE);
    // realize 设备
    sysbus_realize_and_unref(SYS_BUS_DEVICE(dev), &error_fatal);

    // 映射到系统物理地址空间
    memory_region_add_subregion(system_memory, flashbase,
                                sysbus_mmio_get_region(SYS_BUS_DEVICE(dev),
                                                       0));
}
/* 创建plic */
static void quard_star_plic_create(MachineState *machine)
{
    int socket_count = riscv_socket_count(machine);
    QuardStarState *s = RISCV_VIRT_MACHINE(machine);
    int i,hart_count,base_hartid;
    for ( i = 0; i < socket_count; i++) {
    
        hart_count = riscv_socket_hart_count(machine, i);
        base_hartid = riscv_socket_first_hartid(machine, i);
        char *plic_hart_config;
        /* Per-socket PLIC hart topology configuration string */
        plic_hart_config = riscv_plic_hart_config_string(hart_count);
        
        s->plic[i] = sifive_plic_create(
            quard_star_memmap[QUARD_STAR_PLIC].base + i *quard_star_memmap[QUARD_STAR_PLIC].size ,
            plic_hart_config, hart_count , base_hartid,
            QUARD_STAR_PLIC_NUM_SOURCES,
            QUARD_STAR_PLIC_NUM_PRIORITIES,
            QUARD_STAR_PLIC_PRIORITY_BASE,
            QUARD_STAR_PLIC_PENDING_BASE,
            QUARD_STAR_PLIC_ENABLE_BASE,
            QUARD_STAR_PLIC_ENABLE_STRIDE,
            QUARD_STAR_PLIC_CONTEXT_BASE,
            QUARD_STAR_PLIC_CONTEXT_STRIDE,
            quard_star_memmap[QUARD_STAR_PLIC].size);
        g_free(plic_hart_config);
    }
}
/*  创建 aclint */
static void quard_star_aclint_create(MachineState *machine)
{
    int i , hart_count,base_hartid;
    int socket_count = riscv_socket_count(machine);
    //每个CPU都需要创建 aclint
    for ( i = 0; i < socket_count; i++) {

        base_hartid = riscv_socket_first_hartid(machine, i);
        hart_count = riscv_socket_hart_count(machine, i);
        // 软件中断
        riscv_aclint_swi_create(
        quard_star_memmap[QUARD_STAR_CLINT].base + i *quard_star_memmap[QUARD_STAR_CLINT].size,
        base_hartid, hart_count, false);
        // 定时器中断
        riscv_aclint_mtimer_create(quard_star_memmap[QUARD_STAR_CLINT].base +
             + i *quard_star_memmap[QUARD_STAR_CLINT].size+ RISCV_ACLINT_SWI_SIZE,
            RISCV_ACLINT_DEFAULT_MTIMER_SIZE, base_hartid, hart_count,
            RISCV_ACLINT_DEFAULT_MTIMECMP, RISCV_ACLINT_DEFAULT_MTIME,
            RISCV_ACLINT_DEFAULT_TIMEBASE_FREQ, true);
    }
}

 /* 创建3个 uart */
 static void quard_star_serial_create(MachineState *machine)
 {
     MemoryRegion *system_memory = get_system_memory();
     QuardStarState *s = RISCV_VIRT_MACHINE(machine);
     
     /*
        system_memory: 全局系统内存总线。这告诉 QEMU 这个串口是挂在系统总线上的。
        qdev_get_gpio_in(DEVICE(s->plic[0]), QUARD_STAR_UART0_IRQ): 
        获取与第一个串口相关联的 PLIC 中断线。这允许串口设备在需要时触发中断。
        399193: 这是串口的波特率，指定了数据传输
        DEVICE_LITTLE_ENDIAN: 字节序，RISC-V 通常使用小端。
     */
     serial_mm_init(system_memory, quard_star_memmap[QUARD_STAR_UART0].base,
         0, qdev_get_gpio_in(DEVICE(s->plic[0]), QUARD_STAR_UART0_IRQ), 399193,
         serial_hd(0), DEVICE_LITTLE_ENDIAN);
     serial_mm_init(system_memory, quard_star_memmap[QUARD_STAR_UART1].base,
         0, qdev_get_gpio_in(DEVICE(s->plic[0]), QUARD_STAR_UART1_IRQ), 399193,
         serial_hd(1), DEVICE_LITTLE_ENDIAN);
     serial_mm_init(system_memory, quard_star_memmap[QUARD_STAR_UART2].base,
         0, qdev_get_gpio_in(DEVICE(s->plic[0]), QUARD_STAR_UART2_IRQ), 399193,
         serial_hd(2), DEVICE_LITTLE_ENDIAN);
} 
/* 创建 RTC */
static void quard_star_rtc_create(MachineState *machine)
{    
    QuardStarState *s = RISCV_VIRT_MACHINE(machine);
    sysbus_create_simple("goldfish_rtc", quard_star_memmap[QUARD_STAR_RTC].base,
        qdev_get_gpio_in(DEVICE(s->plic[0]), QUARD_STAR_RTC_IRQ));
}
/* 创建 PCIe Host Bridge */
static void quard_star_pcie_create(MachineState *machine)
{
    QuardStarState *s = RISCV_VIRT_MACHINE(machine);
    DeviceState *dev;
    MemoryRegion *ecam_alias, *ecam_reg;
    MemoryRegion *mmio_alias, *mmio_reg;

    hwaddr ecam_base = quard_star_memmap[QUARD_STAR_PCIE_ECAM].base;
    hwaddr ecam_size = quard_star_memmap[QUARD_STAR_PCIE_ECAM].size;
    hwaddr mmio_base = quard_star_memmap[QUARD_STAR_PCIE_MMIO].base;
    hwaddr mmio_size = quard_star_memmap[QUARD_STAR_PCIE_MMIO].size;
    hwaddr pio_base  = quard_star_memmap[QUARD_STAR_PCIE_PIO].base;
    hwaddr pio_size  = quard_star_memmap[QUARD_STAR_PCIE_PIO].size;
    qemu_irq irq;
    int i;

    // 创建的是 PCIe Root Complex / Host Bridge
    dev = qdev_new(TYPE_GPEX_HOST);

    /* 设置 GPEX 属性 */
    object_property_set_uint(OBJECT(dev), PCI_HOST_ECAM_BASE, ecam_base, NULL);
    object_property_set_int(OBJECT(dev), PCI_HOST_ECAM_SIZE, ecam_size, NULL);
    object_property_set_uint(OBJECT(dev), PCI_HOST_BELOW_4G_MMIO_BASE, mmio_base, NULL);
    object_property_set_int(OBJECT(dev), PCI_HOST_BELOW_4G_MMIO_SIZE, mmio_size, NULL);
    object_property_set_uint(OBJECT(dev), PCI_HOST_PIO_BASE, pio_base, NULL);
    object_property_set_int(OBJECT(dev), PCI_HOST_PIO_SIZE, pio_size, NULL);

    sysbus_realize_and_unref(SYS_BUS_DEVICE(dev), &error_fatal);

    /* 映射 ECAM (PCIe 配置空间) */
    ecam_alias = g_new0(MemoryRegion, 1);
    ecam_reg = sysbus_mmio_get_region(SYS_BUS_DEVICE(dev), 0);
    memory_region_init_alias(ecam_alias, OBJECT(dev), "pcie-ecam",
                             ecam_reg, 0, ecam_size);
    memory_region_add_subregion(get_system_memory(), ecam_base, ecam_alias);

    /* 映射 MMIO (PCIe 设备 BAR 空间) */
    mmio_alias = g_new0(MemoryRegion, 1);
    mmio_reg = sysbus_mmio_get_region(SYS_BUS_DEVICE(dev), 1);
    memory_region_init_alias(mmio_alias, OBJECT(dev), "pcie-mmio",
                             mmio_reg, mmio_base, mmio_size);
    memory_region_add_subregion(get_system_memory(), mmio_base, mmio_alias);

    /* 映射 PIO */
    sysbus_mmio_map(SYS_BUS_DEVICE(dev), 2, pio_base);

    /* 连接 PCIe 中断到 PLIC（4 个 INTx 中断线） */
    for (i = 0; i < PCI_NUM_PINS; i++) {
        irq = qdev_get_gpio_in(DEVICE(s->plic[0]), QUARD_STAR_PCIE_IRQ + i);
        sysbus_connect_irq(SYS_BUS_DEVICE(dev), i, irq);
        gpex_set_irq_num(GPEX_HOST(dev), i, QUARD_STAR_PCIE_IRQ + i);
    }

    GPEX_HOST(dev)->gpex_cfg.bus = PCI_HOST_BRIDGE(dev)->bus;
}


/* quard-star 初始化各种硬件 */
static void quard_star_machine_init(MachineState *machine)
{
    //创建CPU
    quard_star_cpu_create(machine);
   // 创建主存
    quard_star_memory_create(machine);
    //创建flash
    quard_star_flash_create(machine);
    //创建PLIC
    quard_star_plic_create(machine);
    //创建RISCV_ACLINT
    quard_star_aclint_create(machine);
    // 创建串口设备
    quard_star_serial_create(machine);
    // 创建 RTC
    quard_star_rtc_create(machine);
    // // 创建 virtio 
    // quard_star_virtio_mmio_create(machine);
    quard_star_pcie_create(machine);
}

static void quard_star_machine_instance_init(Object *obj)
{

}

/* 注册 quard-star */
static void quard_star_machine_class_init(ObjectClass *oc, void *data)
{
    MachineClass *mc = MACHINE_CLASS(oc);

    mc->desc = "RISC-V Quard Star board";
    mc->init = quard_star_machine_init;
    mc->max_cpus = QUARD_STAR_CPUS_MAX;
    mc->default_cpu_type = TYPE_RISCV_CPU_BASE;
    mc->pci_allow_0_address = true;
    mc->possible_cpu_arch_ids = riscv_numa_possible_cpu_arch_ids;
    mc->cpu_index_to_instance_props = riscv_numa_cpu_index_to_props;
    mc->get_default_cpu_node_id = riscv_numa_get_default_cpu_node_id;
    mc->numa_mem_supported = true;
}

static const TypeInfo quard_star_machine_typeinfo = {
    .name       = MACHINE_TYPE_NAME("quard-star"),
    .parent     = TYPE_MACHINE,
    .class_init = quard_star_machine_class_init,
    .instance_init = quard_star_machine_instance_init,
    .instance_size = sizeof(QuardStarState),
    .interfaces = (InterfaceInfo[]) {
         { TYPE_HOTPLUG_HANDLER },
         { }
    },
};

// 注册
static void quard_star_machine_init_register_types(void)
{
    type_register_static(&quard_star_machine_typeinfo);
}

// QEMU 内部版的“模块初始化入口”
type_init(quard_star_machine_init_register_types)
