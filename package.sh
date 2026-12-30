#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
KDIR="$ROOT/linux-6.18.3"
DRIVER_DIR="$ROOT/driver"
INITRAMFS_SRC="$ROOT/initramfs"
INITRAMFS_STAGE="$ROOT/build/initramfs-root"
DEV_LIST="$ROOT/build/initramfs-devices.list"
ARCH=riscv
CROSS_COMPILE=riscv64-linux-gnu-

mkdir -p "$ROOT/build"
printf '%s\n' 'dir /dev 755 0 0' 'nod /dev/console 600 0 0 c 5 1' 'nod /dev/null 666 0 0 c 1 3' > "$DEV_LIST"

# 1) 基础配置（首次）
if [ ! -f "$KDIR/.config" ]; then
    make -C "$KDIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE defconfig
fi
make -C "$KDIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE olddefconfig

# 2) 先编内核：外部模块需要内核的 Module.symvers 和 generated 头文件
make -C "$KDIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE -j"$(nproc)"

# 2.5) 编译 driver/ 下的外部内核模块（.ko）
make -C "$KDIR" M="$DRIVER_DIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE modules

# 3) 准备 staging（不再直接打包源目录，因为要往里塞 .ko）
rm -rf "$INITRAMFS_STAGE"
mkdir -p "$INITRAMFS_STAGE"
cp -a "$INITRAMFS_SRC/." "$INITRAMFS_STAGE/"

# 3.2) 把驱动模块装进 initramfs 的 /lib/modules/<release>/extra
KREL="$(make -s -C "$KDIR" kernelrelease)"
MODDST="$INITRAMFS_STAGE/lib/modules/$KREL/extra"
mkdir -p "$MODDST"
cp -f "$DRIVER_DIR/"*.ko "$MODDST/"

# 4) 打包 initramfs（源从 $ROOT/initramfs 改为 $INITRAMFS_STAGE）
cd "$KDIR"
usr/gen_initramfs.sh -u squash -g squash "$DEV_LIST" "$INITRAMFS_STAGE" \
    | gzip > "$ROOT/initramfs.cpio.gz"

# 5) 打开 initramfs 支持并指向 cpio.gz
scripts/config --file "$KDIR/.config" --enable BLK_DEV_INITRD
scripts/config --file "$KDIR/.config" --set-str INITRAMFS_SOURCE "$ROOT/initramfs.cpio.gz"
make -C "$KDIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE olddefconfig

# 6) 重编内核嵌入最新 initramfs，更新产物
make -C "$KDIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE -j"$(nproc)"
cp "$KDIR/arch/riscv/boot/Image" "$ROOT/build/Image"
echo "内核已生成: $ROOT/build/Image"
