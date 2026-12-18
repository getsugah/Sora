#!/usr/bin/env python3
"""Icônes d'applications de Sora : carré arrondi, dégradé, symbole blanc.
Écrit les SVG dans le dossier donné (par défaut ./scalable)."""
import os, sys

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "scalable")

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
  # Réseau : ondes Wi-Fi
  "nm-connection-editor": ("#6aa8ff", "#2f5fd6", f'''
    <g fill="none" stroke="{W}" stroke-width="9" stroke-linecap="round">
      <path d="M30 56 a48 48 0 0 1 68 0"/>
      <path d="M42 69 a31 31 0 0 1 44 0"/>
    </g>
    <circle cx="64" cy="86" r="8" fill="{W}"/>'''),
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
}

os.makedirs(OUT, exist_ok=True)
for name, (top, bottom, glyph) in icons.items():
    with open(os.path.join(OUT, name + ".svg"), "w") as f:
        f.write(tile(name, top, bottom, glyph))
print(" ".join(icons))
