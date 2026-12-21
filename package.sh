#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
KDIR="$ROOT/linux-6.18.3"
ARCH=riscv
CROSS_COMPILE=riscv64-linux-gnu-

mkdir -p "$ROOT/build"

# 1) 基础配置（首次）
if [ ! -f "$KDIR/.config" ]; then
    make -C "$KDIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE defconfig
fi

# 2) 打包 initramfs
printf '%s\n' 'dir /dev 755 0 0' 'nod /dev/console 600 0 0 c 5 1' 'nod /dev/null 666 0 0 c 1 3' \
    > "$ROOT/build/initramfs-devices.list"
cd "$KDIR"
usr/gen_initramfs.sh -u squash -g squash "$ROOT/build/initramfs-devices.list" "$ROOT/initramfs" \
    | gzip > "$ROOT/initramfs.cpio.gz"

# 3) 打开 initramfs 支持并指向 cpio.gz
scripts/config --file "$KDIR/.config" --enable BLK_DEV_INITRD
scripts/config --file "$KDIR/.config" --set-str INITRAMFS_SOURCE "$ROOT/initramfs.cpio.gz"
make -C "$KDIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE olddefconfig

# 4) 编译内核（Image 内嵌 initramfs）
make -C "$KDIR" ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE -j"$(nproc)"

# 5) 更新产物
cp "$KDIR/arch/riscv/boot/Image" "$ROOT/build/Image"
echo "内核已生成: $ROOT/build/Image"
