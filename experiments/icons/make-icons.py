#!/usr/bin/env python3
"""Icônes d'applications de Sora : carré arrondi, dégradé, symbole blanc.
Usage : make-icons.py [dossier des SVG] [--theme] [--dock <dossier>]
Avec --theme, le dossier est <thème>/scalable/apps et index.theme est écrit dans <thème>."""
import os, sys

OUT = sys.argv[1] if len(sys.argv) > 1 and not sys.argv[1].startswith("--") else os.path.join(os.path.dirname(__file__), "scalable")

def tile(name, top, bottom, glyph):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 128 128">
  <defs>
    <linearGradient id="bg" x1="0" y1="0" x2="0.35" y2="1">
      <stop offset="0" stop-color="{top}"/>
      <stop offset="1" stop-color="{bottom}"/>
    </linearGradient>
    <linearGradient id="hl" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#fff" stop-opacity=".28"/>
      <stop offset=".5" stop-color="#fff" stop-opacity="0"/>
    </linearGradient>
    <filter id="sh" x="-20%" y="-20%" width="140%" height="140%">
      <feDropShadow dx="0" dy="2" stdDeviation="2.5" flood-color="#000" flood-opacity=".22"/>
    </filter>
  </defs>
  <rect x="8" y="9" width="112" height="112" rx="28" fill="#000" opacity=".18"/>
  <rect x="8" y="8" width="112" height="112" rx="28" fill="url(#bg)"/>
  <rect x="8.5" y="8.5" width="111" height="111" rx="27.5" fill="none" stroke="url(#hl)"/>
  <rect x="8.5" y="8.5" width="111" height="111" rx="27.5" fill="none" stroke="#fff" stroke-opacity=".08"/>
  <g filter="url(#sh)">
{glyph}
  </g>
</svg>
'''

W = "#ffffff"
icons = {
  # Hako (箱) : boîte de rangement, couvercle soulevé
  "org.sora.Hako": ("#ffbf5e", "#e2782f", f'''
    <path d="M30 50 h68 v40 a10 10 0 0 1 -10 10 h-48 a10 10 0 0 1 -10 -10 z" fill="{W}"/>
    <path d="M26 36 a6 6 0 0 1 6 -6 h64 a6 6 0 0 1 6 6 v6 a4 4 0 0 1 -4 4 h-68 a4 4 0 0 1 -4 -4 z" fill="{W}" opacity=".78"/>
    <rect x="52" y="60" width="24" height="7" rx="3.5" fill="#e2782f" opacity=".85"/>'''),
  # Kotoba (言葉) : invite de commande
  "org.sora.Kotoba": ("#4a6382", "#1b2636", f'''
    <path d="M36 46 l18 16 l-18 16" fill="none" stroke="#8baec8" stroke-width="9" stroke-linecap="round" stroke-linejoin="round"/>
    <rect x="62" y="76" width="30" height="9" rx="4.5" fill="{W}"/>'''),
  # Capture d'écran : viseur et déclencheur
  "org.sora.Capture": ("#5fd3d0", "#1f86a6", f'''
    <g fill="none" stroke="{W}" stroke-width="8" stroke-linecap="round" stroke-linejoin="round">
      <path d="M32 50 v-8 a10 10 0 0 1 10 -10 h8"/>
      <path d="M78 32 h8 a10 10 0 0 1 10 10 v8"/>
      <path d="M96 78 v8 a10 10 0 0 1 -10 10 h-8"/>
      <path d="M50 96 h-8 a10 10 0 0 1 -10 -10 v-8"/>
    </g>
    <circle cx="64" cy="64" r="14" fill="{W}"/>'''),
  # Réseau : prise Ethernet (filaire) et ondes (Wi-Fi), une seule app pour les deux
  "nm-connection-editor": ("#6aa8ff", "#2f5fd6", f'''
    <g fill="none" stroke="{W}" stroke-width="7" stroke-linecap="round">
      <path d="M22 56 a34 34 0 0 1 48 0"/>
      <path d="M32 67 a20 20 0 0 1 28 0"/>
    </g>
    <circle cx="46" cy="80" r="6" fill="{W}"/>
    <path d="M74 48 a6 6 0 0 1 6 -6 h20 a6 6 0 0 1 6 6 v26 a6 6 0 0 1 -6 6 h-4 v7 h-12 v-7 h-4 a6 6 0 0 1 -6 -6 z" fill="{W}"/>
    <g stroke="#2f5fd6" stroke-width="3" stroke-linecap="round" opacity=".8">
      <path d="M83 50 v9"/><path d="M90 50 v9"/><path d="M97 50 v9"/>
    </g>'''),
  # Bluetooth
  "blueman": ("#8f8cff", "#4d3fc4", f'''
    <path d="M46 46 L80 78 L64 94 V34 L80 50 L46 82" fill="none" stroke="{W}" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/>'''),
  # Éditeur de texte (Mousepad)
  "org.xfce.mousepad": ("#7ddc95", "#2c9a68", f'''
    <path d="M36 28 h40 l16 16 v50 a6 6 0 0 1 -6 6 h-50 a6 6 0 0 1 -6 -6 v-60 a6 6 0 0 1 6 -6 z" fill="{W}"/>
    <path d="M76 28 v12 a4 4 0 0 0 4 4 h12" fill="#2c9a68" opacity=".35"/>
    <g stroke="#2c9a68" stroke-width="5" stroke-linecap="round" opacity=".8">
      <path d="M42 58 h36"/><path d="M42 70 h36"/><path d="M42 82 h22"/>
    </g>'''),
  # Apparence des applications Qt (qt6ct) : réglettes
  "qt6ct": ("#8fa3b8", "#4a5d72", f'''
    <g stroke="{W}" stroke-width="7" stroke-linecap="round" opacity=".55">
      <path d="M34 44 h60"/><path d="M34 64 h60"/><path d="M34 84 h60"/>
    </g>
    <g fill="{W}">
      <circle cx="78" cy="44" r="10"/><circle cx="48" cy="64" r="10"/><circle cx="70" cy="84" r="10"/>
    </g>'''),
  # Grille des applications (dock)
  "org.sora.Applications": ("#6a7f99", "#2c394b", f'''
    <g fill="{W}">
      <circle cx="42" cy="42" r="8"/><circle cx="64" cy="42" r="8"/><circle cx="86" cy="42" r="8"/>
      <circle cx="42" cy="64" r="8"/><circle cx="64" cy="64" r="8"/><circle cx="86" cy="64" r="8"/>
      <circle cx="42" cy="86" r="8"/><circle cx="64" cy="86" r="8"/><circle cx="86" cy="86" r="8"/>
    </g>'''),
  # Kagami (鏡) : photos, montagnes et soleil dans un cadre
  "org.sora.Kagami": ("#ff86b8", "#c43d8c", f'''
    <rect x="28" y="34" width="72" height="60" rx="10" fill="{W}"/>
    <circle cx="80" cy="52" r="7" fill="#c43d8c" opacity=".75"/>
    <path d="M34 88 l20 -26 l14 17 l8 -9 l18 18 z" fill="#c43d8c" opacity=".85"/>'''),
  # Eiga (映画) : pellicule et triangle de lecture
  "org.sora.Eiga": ("#8f8cff", "#4b3fc4", f'''
    <rect x="26" y="34" width="76" height="60" rx="10" fill="{W}"/>
    <g fill="#4b3fc4" opacity=".55">
      <rect x="32" y="40" width="8" height="7" rx="2"/><rect x="32" y="60" width="8" height="7" rx="2"/><rect x="32" y="80" width="8" height="7" rx="2"/>
      <rect x="88" y="40" width="8" height="7" rx="2"/><rect x="88" y="60" width="8" height="7" rx="2"/><rect x="88" y="80" width="8" height="7" rx="2"/>
    </g>
    <path d="M56 50 l22 14 l-22 14 z" fill="#4b3fc4"/>'''),
  # Fude (筆) : pinceau à encre sur papier
  "org.sora.Fude": ("#f6ead4", "#d2b98e", '''
    <path d="M86 28 a7 7 0 0 1 10 10 l-30 34 l-10 -10 z" fill="#2b313c"/>
    <path d="M54 64 l10 10 c-4 10 -14 16 -28 16 c4 -6 4 -12 8 -18 c3 -5 6 -7 10 -8 z" fill="#2b313c"/>
    <path d="M40 100 h48" stroke="#2b313c" stroke-width="5" stroke-linecap="round" opacity=".35"/>'''),
  # Tsutsumi (包) : baluchon noué (furoshiki)
  "org.sora.Tsutsumi": ("#a7d36f", "#4c8a3c", f'''
    <path d="M64 50 c22 0 36 14 36 32 c0 11 -7 16 -18 16 h-36 c-11 0 -18 -5 -18 -16 c0 -18 14 -32 36 -32 z" fill="{W}"/>
    <path d="M61 50 c-9 -1 -24 -6 -26 -16 c-1 -7 10 -8 30 10 z" fill="{W}" opacity=".85"/>
    <path d="M67 50 c9 -1 24 -6 26 -16 c1 -7 -10 -8 -30 10 z" fill="{W}" opacity=".85"/>
    <circle cx="64" cy="49" r="7" fill="{W}"/>
    <circle cx="64" cy="49" r="7" fill="#4c8a3c" opacity=".35"/>'''),
  # Tana (棚) : étagère garnie (logithèque)
  "org.sora.Tana": ("#ffc66e", "#d9772e", f'''
    <rect x="30" y="38" width="20" height="22" rx="4" fill="{W}"/>
    <rect x="54" y="32" width="16" height="28" rx="4" fill="{W}" opacity=".9"/>
    <rect x="74" y="42" width="24" height="18" rx="4" fill="{W}"/>
    <circle cx="44" cy="80" r="10" fill="{W}" opacity=".9"/>
    <rect x="60" y="72" width="30" height="18" rx="4" fill="{W}"/>
    <path d="M24 64 h80 M24 94 h80" stroke="{W}" stroke-width="6" stroke-linecap="round"/>
    <path d="M28 64 v34 M100 64 v34" stroke="{W}" stroke-width="4" stroke-linecap="round" opacity=".6"/>'''),
  # Myaku (脈) : pouls sur un écran de mesure (moniteur système)
  "org.sora.Myaku": ("#7fd0c4", "#2f7f9c", f'''
    <rect x="26" y="32" width="76" height="62" rx="10" fill="{W}" opacity=".22"/>
    <path d="M26 54 h76 M26 74 h76" stroke="{W}" stroke-width="2" opacity=".35"/>
    <path d="M30 66 h16 l7 -20 l10 38 l9 -28 l6 10 h22" fill="none" stroke="{W}" stroke-width="7"
          stroke-linecap="round" stroke-linejoin="round"/>'''),
  # Activités (Kioku, dock) : disposition de fenêtres mémorisée
  "org.sora.Activities": ("#8fb6ff", "#3d5fb0", f'''
    <rect x="28" y="32" width="40" height="64" rx="8" fill="{W}"/>
    <rect x="74" y="32" width="26" height="29" rx="7" fill="{W}" opacity=".8"/>
    <rect x="74" y="67" width="26" height="29" rx="7" fill="{W}" opacity=".6"/>'''),
  # Session et alimentation (dock)
  "org.sora.Session": ("#7a8394", "#3b424f", f'''
    <g fill="none" stroke="{W}" stroke-width="8" stroke-linecap="round" stroke-linejoin="round">
      <path d="M60 34 h-18 a8 8 0 0 0 -8 8 v44 a8 8 0 0 0 8 8 h18"/>
      <path d="M56 64 h38"/><path d="M80 50 l14 14 l-14 14"/>
    </g>'''),
}

# Icônes fixes du dock (DockGlyph.qml), dans l'ordre des emplacements
DOCK = ["org.sora.Applications", "org.sora.Hako", "org.sora.Kagami", "org.sora.Fude", "org.musubi.Musubi", "org.sora.Session", "org.sora.Activities"]
MUSUBI = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "musubi-sora", "data", "icons", "org.musubi.Musubi.svg")

# Noms génériques utilisés par les fichiers .desktop (alias dans le thème Sora)
ALIASES = {
  "system-file-manager": "org.sora.Hako",
  "utilities-terminal": "org.sora.Kotoba",
  "utilities-system-monitor": "org.sora.Myaku",
  "org.gnome.SystemMonitor": "org.sora.Myaku",
  "applets-screenshooter": "org.sora.Capture",
  "preferences-system-network": "nm-connection-editor",
  "preferences-desktop-theme": "qt6ct",
}

INDEX = """[Icon Theme]
Name=Sora
Comment=Icônes d'applications de Sora, le reste vient d'Adwaita
Inherits=Adwaita,hicolor
Directories=scalable/apps

[scalable/apps]
Context=Applications
Size=128
MinSize=16
MaxSize=512
Type=Scalable
"""

os.makedirs(OUT, exist_ok=True)
for name, (top, bottom, glyph) in icons.items():
    with open(os.path.join(OUT, name + ".svg"), "w") as f:
        f.write(tile(name, top, bottom, glyph))
for alias, target in ALIASES.items():
    link = os.path.join(OUT, alias + ".svg")
    if os.path.lexists(link): os.remove(link)
    os.symlink(target + ".svg", link)
with open(os.path.join(OUT, "..", "..", "index.theme") if "--theme" in sys.argv else os.devnull, "w") as f:
    f.write(INDEX)
# --dock <dossier> : copies des icônes fixes du dock, à côté des QML du shell
if "--dock" in sys.argv:
    import shutil
    dock = sys.argv[sys.argv.index("--dock") + 1]
    os.makedirs(dock, exist_ok=True)
    for i, name in enumerate(DOCK):
        src = MUSUBI if name == "org.musubi.Musubi" else os.path.join(OUT, name + ".svg")
        shutil.copyfile(src, os.path.join(dock, f"{i}.svg"))
print(" ".join(icons))
