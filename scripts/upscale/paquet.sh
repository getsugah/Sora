#!/usr/bin/env bash
# Paquet sora-upscale : moteur d'agrandissement haute qualité de Karakuri (Real-ESRGAN ncnn
# Vulkan, publication officielle de son auteur) et le modèle généraliste realesrgan-x4plus.
# Licences : moteur MIT, modèle et Real-ESRGAN BSD-3-Clause, ncnn BSD-3-Clause (docs/KARAKURI.md).
#   scripts/upscale/paquet.sh SORTIE
set -euo pipefail
out=${1:?dossier de sortie}
url=https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/realesrgan-ncnn-vulkan-20220424-ubuntu.zip
sum=e5aa6eb131234b87c0c51f82b89390f5e3e642b7b70f2b9bbe95b6a285a40c96
licenses=(https://raw.githubusercontent.com/xinntao/Real-ESRGAN-ncnn-vulkan/master/LICENSE
          https://raw.githubusercontent.com/xinntao/Real-ESRGAN/master/LICENSE
          https://raw.githubusercontent.com/Tencent/ncnn/master/LICENSE.txt)
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
curl -fsSL -o "$t/z.zip" "$url"
echo "$sum  $t/z.zip" | sha256sum -c --quiet
mkdir "$t/x" && unzip -q "$t/z.zip" realesrgan-ncnn-vulkan 'models/realesrgan-x4plus.*' -d "$t/x"
root=$t/pkg; lib=$root/usr/lib/sora/upscale; doc=$root/usr/share/doc/sora-upscale
mkdir -p "$lib/models" "$doc" "$root/DEBIAN"
install -m755 "$t/x/realesrgan-ncnn-vulkan" "$lib/"
install -m644 "$t/x"/models/realesrgan-x4plus.* "$lib/models/"
{
    echo "sora-upscale : Real-ESRGAN ncnn Vulkan 0.2.5.0 et modèle realesrgan-x4plus, inchangés."
    echo "Source : https://github.com/xinntao/Real-ESRGAN (publication v0.2.5.0)."
    for l in "${licenses[@]}"; do echo; echo "===== $l"; curl -fsSL "$l"; done
} > "$doc/copyright"
cat > "$root/DEBIAN/control" <<CTL
Package: sora-upscale
Version: 0.2.5.0-1sora1
Architecture: amd64
Maintainer: Sora <sora@localhost>
Depends: libvulkan1, libgomp1, mesa-vulkan-drivers | vulkan-icd
Section: graphics
Priority: optional
Installed-Size: $(du -sk "$root/usr" | cut -f1)
Description: agrandissement haute qualité des images pour Karakuri (Sora)
 Real-ESRGAN ncnn Vulkan et son modèle généraliste pour photographies,
 utilisés par les dossiers automatisés de Hako. Traitement sur la carte
 graphique (Vulkan), entièrement local.
CTL
mkdir -p "$out"
dpkg-deb --root-owner-group -Zxz --build "$root" "$out/sora-upscale_0.2.5.0-1sora1_amd64.deb"
