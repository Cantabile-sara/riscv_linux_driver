SHELL_FOLDER=$(cd "$(dirname "$0")";pwd)

$SHELL_FOLDER/output/qemu/bin/qemu-system-riscv64 \
-M quard-star \
-m 1G \
-smp 8 \
-drive if=pflash,bus=0,unit=0,format=raw,file=$SHELL_FOLDER/output/fw/fw.bin \
-netdev user,id=qsnet0 \
-device quard-star-net,netdev=qsnet0,mac=52:54:00:12:34:56 \
-nographic --parallel none
