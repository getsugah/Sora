#!/bin/bash
set -euo pipefail
w=$(realpath "${1:?répertoire de travail}")
out=${2:?répertoire de livraison}
mkdir -p "$out"
cd "$out"
name=Sora-Debian13-amd64.qcow2
test ! -e "$name"
qemu-img convert -f qcow2 -O qcow2 -c -m 8 "$w/final.qcow2" "$name"
qemu-img check "$name"
qemu-img info --output=json "$name" | python3 -c 'import json,sys; i=json.load(sys.stdin); assert "backing-filename" not in i and i["virtual-size"]==32*1024**3 and i["format"]=="qcow2"'
sha256sum "$name" >SHA256SUMS
sha256sum -c SHA256SUMS
