#!/usr/bin/env bash
set -euo pipefail

# build.sh — 构建 Quard Star 固件
# 默认（不带参数）：跳过 QEMU，安全增量合成 128MB fw.bin
# ./build.sh --full  ：干净环境首次构建（注意：QEMU 段用的是 qemu-6.0.0，会把 output/qemu 覆盖回 6.0.0，当前环境不要跑）
# ./build.sh --help  ：查看全部产物路径
# 日常改内核/initramfs：先 ./package.sh 再跑本脚本

# 获取当前脚本文件所在的目录
SHELL_FOLDER=$(cd "$(dirname "$0")";pwd)
CROSS_PREFIX=/usr/bin/riscv64-linux-gnu
FLASH_SIZE_MB=128          # 必须与 QEMU 板卡 memmap 的 FLASH 大小一致

usage() {
  cat <<'EOF'
用法: ./build.sh [选项]

  --help      显示本帮助并退出
  --full      全量构建：重新编译并安装 QEMU（仅干净环境首次使用；当前环境勿用）
  （不带参数）默认安全模式：跳过 QEMU，编译 BL1/OpenSBI/DTB 并合成 128MB fw.bin

产物路径：
  output/qemu/                          QEMU 安装目录（--full 时才重建）
  output/lowlevelboot/lowlevel_fw.bin   BL1
  output/opensbi/fw_jump.bin            OpenSBI 固件
  output/opensbi/quard_star_sbi.dtb     设备树
  build/Image                           Linux 内核（由 package.sh 生成）
  output/fw/fw.bin                      最终 Flash 镜像（128MB）

日常改内核/initramfs：请先 ./package.sh，再不带参数跑本脚本。
EOF
}

BUILD_QEMU=0
case "${1:-}" in
  --help|-h)  usage; exit 0 ;;
  --full)     BUILD_QEMU=1 ;;
  "")         BUILD_QEMU=0 ;;
  *)          echo "错误: 未知参数 ${1}" >&2; usage; exit 1 ;;
esac

echo "构建模式: $([ "$BUILD_QEMU" -eq 1 ] && echo '全量(含QEMU)' || echo '默认(跳过QEMU)')"

# (1) 编译 qemu（仅 --full 时才跑)
echo "[1/4] QEMU"
if [ "$BUILD_QEMU" -eq 1 ]; then
    echo "  --full 模式：重新编译并安装 QEMU（注意会覆盖成 6.0.0）"
    cd $SHELL_FOLDER/qemu-6.0.0
    if [ ! -d "$SHELL_FOLDER/output/qemu" ]; then
        ./configure --prefix=$SHELL_FOLDER/output/qemu --target-list=riscv64-softmmu --enable-gtk --enable-virtfs --disable-gio
    fi
    make -j$(nproc)
    make install
else
    echo "  跳过（沿用 output/qemu 里已验证的 QEMU）"
fi

# (2) 编译 lowlevelboot
echo "[2/4] lowlevelboot (BL1)"
if [ ! -d "$SHELL_FOLDER/output/lowlevelboot" ]; then mkdir $SHELL_FOLDER/output/lowlevelboot; fi
cd $SHELL_FOLDER/lowlevelboot
$CROSS_PREFIX-gcc -x assembler-with-cpp -c startup.s -o $SHELL_FOLDER/output/lowlevelboot/startup.o
$CROSS_PREFIX-gcc -nostartfiles -T./boot.lds -Wl,-Map=$SHELL_FOLDER/output/lowlevelboot/lowlevel_fw.map -Wl,--gc-sections $SHELL_FOLDER/output/lowlevelboot/startup.o -o $SHELL_FOLDER/output/lowlevelboot/lowlevel_fw.elf
$CROSS_PREFIX-objcopy -O binary -S $SHELL_FOLDER/output/lowlevelboot/lowlevel_fw.elf $SHELL_FOLDER/output/lowlevelboot/lowlevel_fw.bin
$CROSS_PREFIX-objdump --source --demangle --disassemble --reloc --wide $SHELL_FOLDER/output/lowlevelboot/lowlevel_fw.elf > $SHELL_FOLDER/output/lowlevelboot/lowlevel_fw.lst

# (3)【新增】编译 opensbi
echo "[3/4] OpenSBI"
if [ ! -d "$SHELL_FOLDER/output/opensbi" ]; then mkdir $SHELL_FOLDER/output/opensbi; fi
cd $SHELL_FOLDER/opensbi-1.2
make CROSS_COMPILE=$CROSS_PREFIX- PLATFORM=quard_star
cp -r $SHELL_FOLDER/opensbi-1.2/build/platform/quard_star/firmware/*.bin $SHELL_FOLDER/output/opensbi/

# (3.5)【新增】编译设备树
echo "[3.5/4] DTB"
if [ ! -d "$SHELL_FOLDER/output/opensbi" ]; then mkdir $SHELL_FOLDER/output/opensbi; fi
cd $SHELL_FOLDER/dts
dtc -I dts -O dtb -o $SHELL_FOLDER/output/opensbi/quard_star_sbi.dtb quard_star_sbi.dts

# (4)【新增/修改】合成 firmware 到 output/fw/fw.bin
echo "[4/4] 合成 ${FLASH_SIZE_MB}MB fw.bin"
if [ ! -d "$SHELL_FOLDER/output/fw" ]; then mkdir $SHELL_FOLDER/output/fw; fi
cd $SHELL_FOLDER/output/fw
rm -f fw.bin
# 造 128MB 空 Flash（原来是 count=32k 且多写了一个 if=/dev/zero）
dd if=/dev/zero of=fw.bin bs=1M count=$FLASH_SIZE_MB
dd of=fw.bin bs=1k conv=notrunc seek=0 if=$SHELL_FOLDER/output/lowlevelboot/lowlevel_fw.bin
dd of=fw.bin bs=1k conv=notrunc seek=512 if=$SHELL_FOLDER/output/opensbi/quard_star_sbi.dtb
dd of=fw.bin bs=1k conv=notrunc seek=2K if=$SHELL_FOLDER/output/opensbi/fw_jump.bin
# Linux Image：存在才写，并打印搬运终点供核对
IMG=$SHELL_FOLDER/build/Image
if [ -s "$IMG" ]; then
    dd of=fw.bin bs=1k conv=notrunc seek=4K if="$IMG"
    SZ=$(stat -c %s "$IMG")
    printf '  Image = %d 字节 (0x%X)，搬运终点应为 0x%X\n' "$SZ" "$SZ" $((0x80200000+SZ))
else
    echo "  警告: build/Image 不存在或为空，请先 ./package.sh" >&2
fi
echo "完成: $(pwd)/fw.bin ($(stat -c %s fw.bin) 字节)"

cd $SHELL_FOLDER
