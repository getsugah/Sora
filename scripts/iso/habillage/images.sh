#!/bin/bash
# Images de l'ISO : bandeau de l'installeur graphique (800×75) et fond du menu BIOS (640×480).
# Reprennent le logo et le paysage de experiments/boot. Résultat versionné ici.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
/usr/bin/python3 -I - "$here" "$here/../../../experiments/boot/grub/sora" <<'PY'
import sys
from PIL import Image, ImageDraw, ImageFont
out, grub = sys.argv[1:3]
inter = "/usr/share/fonts/opentype/inter/Inter-%s.otf"
logo = Image.open(f"{grub}/logo.png").convert("RGBA")
def small(h): return logo.resize((logo.width * h // logo.height, h), Image.LANCZOS)

# Bandeau : l'installeur prolonge ses bords, donc un fond uni.
b = Image.new("RGB", (800, 75), "#1a1e25"); l = small(34)
b.paste(l, (28, 20), l)
ImageDraw.Draw(b).text((84, 38), "Sora", font=ImageFont.truetype(inter % "Light", 30), fill="#e7eaef", anchor="lm")
b.save(f"{out}/bandeau.png")

land = Image.open(f"{grub}/fond.png").convert("RGB")
w = land.height * 4 // 3; x = (land.width - w) // 2
s = land.crop((x, 0, x + w, land.height)).resize((640, 480), Image.LANCZOS); l = small(48)
s.paste(l, ((640 - l.width) // 2, 36), l)
ImageDraw.Draw(s).text((320, 112), "Sora", font=ImageFont.truetype(inter % "Light", 34), fill="#e7eaef", anchor="mm")
s.save(f"{out}/menu-bios.png")
PY
