set -u

OLD=${1:?需要旧二进制路径}
NEW=${2:?需要新二进制路径}
NAME=${3:-test1}
H=${4:-/tmp/cqemukit-argv-compare}

rm -rf "$H"
mkdir -p "$H/start" "$H/disks/$NAME" "$H/.vvm/firmware"

: > "$H/.vvm/firmware/QEMU_EFI.img"
: > "$H/.vvm/firmware/QEMU_VARS.img"
truncate -s 64M "$H/.vvm/firmware/QEMU_EFI.img"
truncate -s 64M "$H/.vvm/firmware/QEMU_VARS.img"
: > "$H/disks/$NAME/disk.qcow2"

cat > "$H/start/$NAME.sh" <<EOF
VM_NAME="$NAME"
VM_ARCH="aarch64"
VM_MACHINE="virt"
VM_CPU="cortex-a72"
VM_CORES=4
VM_THREADS=1
VM_MEM=2048
VM_GPU="virtio-gpu-pci"
VM_AUDIO="none"
VM_IFTYPE="virtio"
VM_NVIRT=2
VM_FIRMWARE="uefi"
VM_HDA="$H/disks/$NAME/disk.qcow2"
VM_SHARED=1
VM_SHARED_PATH="$H/disks/$NAME/share"
VM_NIC="virtio-net-pci"
VM_NET_USER=1
VM_SSH_PORT=2222
VM_DNS1="8.8.8.8"
VM_BOOT="c"
VM_BOOT_MENU=1
VM_DISPLAY="vnc"
VM_VNC_EXT=1
VM_VNC_ADDR="127.0.0.1"
VM_VNC_PORT=5901
VM_LOCALTIME=1
VM_OVERCOMMIT=1
VM_ARGS="-device virtio-balloon-pci"
EOF

HOME="$H" "$OLD" --command "$NAME" > "$H/old.txt" 2>&1 || true
HOME="$H" CQEMUKIT_HOME="$H/cqemukit" "$NEW" --command "$NAME" > "$H/new.txt" 2>&1 || true

sed -i "s|$H/cqemukit/firmware|$H/.vvm/firmware|g" "$H/new.txt"

if diff -u "$H/old.txt" "$H/new.txt"; then
    echo "argv 一致：$NAME"
    exit 0
fi
echo "argv 不一致：$NAME（差异见上）"
exit 1
