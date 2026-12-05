#!/bin/sh
# Boots the QNX 8.0 QEMU image (built with mkqnximage --type=qemu) with a
# virtio-net device so the guest gets networking (vtnet0, DHCP 10.0.2.15
# under QEMU user networking). Port forwards: host 2222 -> guest 22 (sshd),
# host 4840 -> guest 4840 (OPC UA). Serial console on telnet port 4444.
#
# Usage: QNXVM_DIR=/path/to/mkqnximage/output ./scripts/run-qemu.sh
set -e
: "${QNXVM_DIR:?Set QNXVM_DIR to the mkqnximage output directory (contains ifs.bin and disk-qemu)}"
exec qemu-system-x86_64 -cpu max -m 1024 -display none \
  -serial telnet:127.0.0.1:4444,server,nowait -monitor none \
  -netdev user,id=net0,hostfwd=tcp:127.0.0.1:2222-:22,hostfwd=tcp:127.0.0.1:4840-:4840 \
  -device virtio-net-pci,netdev=net0 \
  -drive file="$QNXVM_DIR/disk-qemu",format=raw,if=ide \
  -kernel "$QNXVM_DIR/ifs.bin"
