#!/bin/bash

# Configuration
KOLIBRI_IMG="/home/matou/Documents/kolibri.img"
TEST_RAW="/home/matou/Documents/umka/test.raw"
KERNEL_DIR="/home/matou/Documents/kolibrios/kernel/trunk"

echo "--- Stopping existing QEMU processes ---"
pkill -f qemu-system-i386 || true

echo "--- Compiling Kernel ---"
cd "$KERNEL_DIR"
# Ensure lang.inc exists
echo 'lang fix en_US' > lang.inc
fasm -m 128000 kernel.asm kernel.mnt

if [ $? -ne 0 ]; then
    echo "ERROR: Compilation failed!"
    exit 1
fi

echo "--- Updating KolibriOS Image ---"
# Note: We assume room has been made in the image already.
mcopy -moi "$KOLIBRI_IMG" kernel.mnt ::KERNEL.MNT

if [ $? -ne 0 ]; then
    echo "ERROR: Disk full or mcopy failed!"
    exit 1
fi

echo "--- Launching QEMU ---"
qemu-system-i386 -m 256 \
  -fda "$KOLIBRI_IMG" \
  -drive file="$TEST_RAW",format=raw,index=1,media=disk \
  -boot a \
  -vga vmware \
  -net nic,model=rtl8139 -net user \
  -usb -usbdevice tablet \
  -enable-kvm &

echo "--- Done ---"
