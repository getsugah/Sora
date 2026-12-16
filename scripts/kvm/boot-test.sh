#!/bin/bash
set -euo pipefail
w=$(realpath "${1:?répertoire de travail}")
base=$(realpath "${2:?image QCOW2}")
mode=${3:-bios}
t=$(mktemp -d "$w/boot.XXXXXX")
echo "$t"
qemu-img create -f qcow2 -F qcow2 -b "$base" "$t/test.qcow2" >/dev/null
extra=()
if [[ $mode == uefi ]]; then
    cp /usr/share/OVMF/OVMF_VARS_4M.fd "$t/vars.fd"
    extra=(-drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd -drive "if=pflash,format=raw,file=$t/vars.fd")
fi
video=(-display none -vga none -device virtio-vga)
if [[ -n ${SORA_TEST_RENDER_NODE:-} ]]; then
    video=(-display "egl-headless,rendernode=$SORA_TEST_RENDER_NODE" -vga none -device virtio-vga-gl)
fi
qemu-system-x86_64 -machine q35,accel=kvm -cpu host -smp 4 -m 4096 -nic none \
   "${video[@]}" -device virtio-rng-pci \
   -drive "if=virtio,format=qcow2,file=$t/test.qcow2" -no-reboot \
   -monitor "unix:$t/mon,server=on,wait=off" -serial "file:$t/console" "${extra[@]}" >"$t/qemu.log" 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
monitor() { printf '%s\n' "$1" | socat -t 0.3 - UNIX-CONNECT:"$t/mon" >/dev/null; }
for n in $(seq 1 "${SORA_TEST_SHOTS:-3}"); do
    sleep 7
    kill -0 "$pid"
    if [[ -n ${SORA_TEST_RENDER_NODE:-} ]]; then continue; fi
    monitor "screendump $t/$n.ppm"
    convert "$t/$n.ppm" -resize '960x680>' "$t/$n.png"
done
monitor system_powerdown
for i in {1..10}; do kill -0 "$pid" 2>/dev/null || break; sleep 1; done
if kill -0 "$pid" 2>/dev/null; then monitor quit || true; fi
wait "$pid"
trap - EXIT
