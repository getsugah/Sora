#!/bin/bash
# Génère les images et polices des thèmes de démarrage de Sora (GRUB et Plymouth).
# Résultat versionné dans experiments/boot/{grub,plymouth}/sora ; à relancer après une retouche.
# Outils : qmltestrunner (Qt 6, rendu hors écran du paysage), python3-pil, grub-mkfont, police Inter.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
grub="$here/grub/sora"; ply="$here/plymouth/sora"
mkdir -p "$grub" "$ply"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
cp "$here/../../design/maquettes/Landscape.qml" "$work/"
cat >"$work/tst_fond.qml" <<'QML'
import QtQuick
import QtTest
Item {
    width: 2560; height: 1440
    Rectangle { id: bg; anchors.fill: parent; color: "#263c54"; Landscape { anchors.fill: parent } }
    TestCase { name: "fond"; when: windowShown
        function test_fond() { wait(500); grabImage(bg).save(Qt.resolvedUrl(".").toString().replace("file://", "") + "paysage.png") } }
}
QML
(cd "$work" && QT_QPA_PLATFORM=offscreen /usr/lib/qt6/bin/qmltestrunner -input tst_fond.qml >/dev/null)
/usr/bin/python3 -I - "$work" "$grub" "$ply" <<'PY'
import sys
from PIL import Image, ImageDraw
work, grub, ply = sys.argv[1:4]
S = 8  # suréchantillonnage pour des bords lisses

def logo(height):
    # Logo de Sora (îlot du haut) : demi-soleil sur deux traits, dessiné sur une grille 24×20.
    w, h = 24 * height // 20, height
    im = Image.new("RGBA", (w * S, h * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    u = w * S / 24
    d.pieslice([(12 - 8) * u, (11 - 8) * u, (12 + 8) * u, (11 + 8) * u], 180, 360, fill="#ffdab0")
    d.rectangle([0, 12 * u, 24 * u, 13.5 * u], fill="#a8c9e2")
    d.rectangle([5 * u, 16 * u, 19 * u, 17.5 * u], fill="#a8c9e2")
    return im.resize((w, h), Image.LANCZOS)

def rounded(size, radius, fill, outline=None):
    w, h = size
    im = Image.new("RGBA", (w * S, h * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.rounded_rectangle([0, 0, w * S - 1, h * S - 1], radius * S, fill=fill, outline=outline, width=S if outline else 0)
    return im.resize((w, h), Image.LANCZOS)

def slices(im, prefix, r, out):
    # Neuf morceaux pour les cadres extensibles de GRUB (styled_box).
    w, h = im.size
    boxes = {"nw": (0, 0, r, r), "n": (r, 0, w - r, r), "ne": (w - r, 0, w, r),
             "w": (0, r, r, h - r), "c": (r, r, w - r, h - r), "e": (w - r, r, w, h - r),
             "sw": (0, h - r, r, h), "s": (r, h - r, w - r, h), "se": (w - r, h - r, w, h)}
    for k, b in boxes.items():
        im.crop(b).save(f"{out}/{prefix}_{k}.png")

# GRUB : paysage de nuit assombri, logo, carte du menu, sélection.
land = Image.open(f"{work}/paysage.png").convert("RGB")
shade = Image.new("RGB", land.size, "#0d1624")
Image.blend(land, shade, 0.45).save(f"{grub}/fond.png")
logo(64).save(f"{grub}/logo.png")
slices(rounded((96, 96), 20, (42, 47, 55, 222), (255, 255, 255, 46)), "menu", 24, grub)
slices(rounded((64, 64), 10, (96, 155, 197, 90)), "select", 10, grub)

# Plymouth : logo, halo (traînée de lumière qui tourne autour du logo) et lueur qui pulse.
logo(120).save(f"{ply}/logo.png")
import math
from PIL import ImageFilter
u = 6; size = 40 * u; R = 17 * u
halo = Image.new("RGBA", (size * S, size * S), (0, 0, 0, 0)); hd = ImageDraw.Draw(halo)
c = size * S / 2; r = R * S
for i in range(90):
    a = int(255 * (i / 90) ** 2.2)
    start = -90 + i * 2.4
    hd.arc([c - r, c - r, c + r, c + r], start, start + 2.6, fill=(140, 190, 230, a), width=int(0.9 * u * S))
tip = Image.new("RGBA", halo.size, (0, 0, 0, 0))
ang = math.radians(-90 + 90 * 2.4); hx, hy = c + r * math.cos(ang), c + r * math.sin(ang)
ImageDraw.Draw(tip).ellipse([hx - 1.6 * u * S, hy - 1.6 * u * S, hx + 1.6 * u * S, hy + 1.6 * u * S], fill=(230, 245, 255, 255))
halo.alpha_composite(tip.filter(ImageFilter.GaussianBlur(0.8 * u * S)))
halo.resize((size, size), Image.LANCZOS).save(f"{ply}/halo.png")
glow = Image.new("RGBA", (80 * u, 80 * u), (96, 155, 197, 0))
ImageDraw.Draw(glow).ellipse([24 * u, 24 * u, 56 * u, 56 * u], fill=(96, 155, 197, 255))
glow.filter(ImageFilter.GaussianBlur(10 * u)).save(f"{ply}/lueur.png")
rounded((360, 48), 10, (31, 35, 42, 255), (96, 155, 197, 255)).save(f"{ply}/champ.png")
PY
inter=/usr/share/fonts/opentype/inter
grub-mkfont -s 26 -n "Sora" -o "$grub/sora-26.pf2" "$inter/Inter-Regular.otf" 2>/dev/null
grub-mkfont -s 20 -n "Sora" -o "$grub/sora-20.pf2" "$inter/Inter-Regular.otf" 2>/dev/null
grub-mkfont -s 40 -n "Sora Light" -o "$grub/sora-40.pf2" "$inter/Inter-Light.otf" 2>/dev/null
echo "Thèmes générés : $grub $ply"
