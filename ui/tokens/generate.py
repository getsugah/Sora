#!/usr/bin/env python3
"""Génère toutes les copies du design de Sora depuis ui/tokens/sora.json.

    python3 ui/tokens/generate.py          # réécrit les fichiers générés
    python3 ui/tokens/generate.py --check  # échoue si un fichier n'est plus à jour (ctest)

Une valeur de couleur est soit « #RRGGBB » / « #AARRGGBB », soit {dark, light}, soit le nom
d'un autre jeton de « color » (référence). Les fichiers produits portent la mention
« Généré par ui/tokens/generate.py » : ne pas les modifier à la main.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOKENS = json.loads((ROOT / "ui/tokens/sora.json").read_text())
COLOR = TOKENS["color"]
VARIANTS = ("dark", "light")
STAMP = "Généré par ui/tokens/generate.py depuis ui/tokens/sora.json : ne pas modifier à la main."


def resolve(value, variant, seen=()):
    """Valeur « #AARRGGBB » (minuscules) d'une couleur, d'un couple dark/light ou d'une référence."""
    if isinstance(value, dict):
        value = value[variant]
    if not value.startswith("#"):
        if value in seen:
            raise ValueError("référence circulaire : " + value)
        return resolve(COLOR[value], variant, seen + (value,))
    h = value[1:].lower()
    if len(h) == 6:
        h = "ff" + h
    if len(h) != 8:
        raise ValueError("couleur invalide : " + value)
    return "#" + h


def rgba(value, variant):
    h = resolve(value, variant)[1:]
    return tuple(int(h[i:i + 2], 16) for i in (2, 4, 6, 0))  # r, g, b, a


def qml_color(value, variant):
    h = resolve(value, variant)
    return "#" + h[3:] if h[1:3] == "ff" else h


def variants_differ(value):
    return resolve(value, "dark") != resolve(value, "light")


# ---------------------------------------------------------------- Theme.qml

def theme_qml():
    out = [
        "// Jetons de Sora UI : couleurs, rayons, espacements, typographie, mouvement.",
        "// " + STAMP,
        "pragma Singleton",
        "import QtQuick",
        "",
        "QtObject {",
        "    property bool dark: true",
        "",
    ]
    width = max(len(k) for k in COLOR) + 1
    for key, value in COLOR.items():
        name = (key + ":").ljust(width + 1)
        if variants_differ(value):
            out.append(f'    readonly property color {name}dark ? "{qml_color(value, "dark")}" : "{qml_color(value, "light")}"')
        else:
            out.append(f'    readonly property color {name}"{qml_color(value, "dark")}"')
    names = ", ".join(f'"{k}"' for k in COLOR)
    out += ["", "    // Noms des couleurs (Gallery, essais)", f"    readonly property var colorNames: [{names}]"]
    tints = ", ".join(f'{k}: "{v}"' for k, v in TOKENS["tints"].items())
    out += ["", "    // Pastels des rubriques (Musubi, réglages)", f"    readonly property var tints: ({{ {tints} }})"]
    series = ", ".join(f'"{v}"' for v in TOKENS["series"])
    out += ["", "    // Couleurs catégorielles ordonnées (avatars, courbes)", f"    readonly property var series: [{series}]", ""]
    r, s, f, m = TOKENS["radius"], TOKENS["size"], TOKENS["font"], TOKENS["motion"]
    out += [f"    readonly property int radius{k[0].upper() + k[1:]}: {v}" for k, v in r.items()]
    out += [f"    readonly property int {k}: {v}" for k, v in s.items()]
    out += ["", f'    readonly property string font: "{f["family"]}"', f'    readonly property string fontMono: "{f["mono"]}"']
    out += [f"    readonly property int font{k[0].upper() + k[1:]}: {f[k]}" for k in ("small", "body", "title", "page")]
    out += [""] + [f"    readonly property int duration{k[0].upper() + k[1:]}: {v}" for k, v in m.items()]
    out += ["}", ""]
    return "\n".join(out)


# ---------------------------------------------------------------- C++

QT_ROLES = ["WindowText", "Button", "Light", "Midlight", "Dark", "Mid", "Text", "BrightText", "ButtonText",
            "Base", "Window", "Shadow", "Highlight", "HighlightedText", "Link", "LinkVisited", "AlternateBase",
            "NoRole", "ToolTipBase", "ToolTipText", "PlaceholderText"]


def qt_role(role, variant, group="active"):
    palette = TOKENS["qtPalette"]
    if group == "disabled" and role in palette["disabled"]:
        return resolve(palette["disabled"][role], variant)
    return resolve(palette["roles"][role], variant)


def cpp_header():
    def rgb(value, variant):
        return "0x" + resolve(value, variant)[1:]
    out = ["#pragma once", "// " + STAMP, "#include <QColor>", "#include <QPalette>", "", "namespace SoraTokens {", ""]
    out.append("struct Colors {")
    out += [f"    QRgb {k};" for k in COLOR]
    out.append("};")
    for variant in VARIANTS:
        values = ", ".join(rgb(v, variant) for v in COLOR.values())
        out.append(f"inline constexpr Colors {variant}{{{values}}};")
    out += ["inline const Colors &colors(bool isDark) { return isDark ? dark : light; }", ""]
    deco = TOKENS["decoration"]
    out.append("// Barre de titre (module KWin).")
    out.append("struct Decoration { QRgb " + ", ".join(deco) + "; };")
    for variant in VARIANTS:
        values = ", ".join(rgb(v, variant) for v in deco.values())
        out.append(f"inline constexpr Decoration decoration{variant.capitalize()}{{{values}}};")
    out.append("")
    for group, items in (("radius", TOKENS["radius"]), ("size", TOKENS["size"]), ("font", TOKENS["font"]), ("motion", TOKENS["motion"])):
        for k, v in items.items():
            name = group + k[0].upper() + k[1:]
            if isinstance(v, str):
                out.append(f'inline constexpr const char *{name} = "{v}";')
            else:
                out.append(f"inline constexpr int {name} = {v};")
    out += ["", "// Palette Qt Widgets (mêmes rôles que les palettes qt6ct de Sora).",
            "inline QPalette qtPalette(bool isDark) {", "    QPalette p;"]
    for variant in VARIANTS:
        out.append(f"    if ({'' if variant == 'dark' else '!'}isDark) {{")
        for role in QT_ROLES:
            if role == "NoRole":
                continue
            active = qt_role(role, variant)
            disabled = qt_role(role, variant, "disabled")
            out.append(f"        p.setColor(QPalette::{role}, QColor::fromRgba(0x{active[1:]}));")
            if disabled != active:
                out.append(f"        p.setColor(QPalette::Disabled, QPalette::{role}, QColor::fromRgba(0x{disabled[1:]}));")
        out.append("    }")
    out += ["    return p;", "}", "", "} // namespace SoraTokens", ""]
    return "\n".join(out)


# ---------------------------------------------------------------- qt6ct, KDE

def qt6ct(variant):
    def line(group):
        return ", ".join(qt_role(r, variant, group) for r in QT_ROLES)
    return "\n".join(["# " + STAMP, "[ColorScheme]",
                      "active_colors=" + line("active"),
                      "disabled_colors=" + line("disabled"),
                      "inactive_colors=" + line("active"), ""])


def from_template(name, variant, extra):
    text = (ROOT / "ui/tokens/templates" / name).read_text()

    def rep(m):
        kind, key = m.group(1), m.group(2)
        if kind == "rgb":
            r, g, b, _ = rgba(key, variant)
            return f"{r},{g},{b}"
        if kind == "hex":
            return qml_color(key, variant)
        if kind == "css":
            r, g, b, a = rgba(key, variant)
            return f"#{r:02x}{g:02x}{b:02x}" if a == 255 else f"rgba({r}, {g}, {b}, {round(a / 255, 3)})"
        if kind == "var":
            return extra[key]
        raise ValueError(m.group(0))
    return re.sub(r"\{\{(rgb|hex|css|var):([A-Za-z]+)\}\}", rep, text)


def targets():
    names = {"dark": ("SoraSombre", "Sora sombre", "Sora-sombre"), "light": ("SoraClair", "Sora clair", "Sora-clair")}
    yield "ui/Sora/UI/Theme.qml", theme_qml()
    yield "experiments/common/soratokens.h", cpp_header()
    for variant in VARIANTS:
        scheme, title, qt = names[variant]
        yield f"scripts/kvm/share/qt6ct/colors/{qt}.conf", qt6ct(variant)
        yield (f"scripts/kvm/share/color-schemes/{scheme}.colors",
               "# " + STAMP + "\n" + from_template("kde.colors.in", variant, {"scheme": scheme, "title": title}))
        gtk = "Sora-sombre" if variant == "dark" else "Sora"
        yield f"scripts/kvm/share/gtk-4.0/{qt}.css", gtk4_css(variant)
        yield (f"scripts/kvm/share/themes/{gtk}/gtk-3.0/gtk.css",
               "/* " + STAMP + " */\n" + from_template("gtk3.css.in", variant, {"title": title, "suffix": "-dark" if variant == "dark" else ""}))


def gtk4_css(variant):
    """Couleurs de libadwaita (GTK4), variables CSS. GTK 4.18 ignore @media (prefers-color-scheme) :
    une feuille par variante, importée par ~/.config/gtk-4.0/gtk.css selon le thème (shell, toolkits.cpp)."""
    return ("/* " + STAMP + " */\n"
            "/* Applications GTK4 et libadwaita aux couleurs de Sora. */\n"
            ":root {\n" + from_template("gtk4.colors.in", variant, {}) + "}\n")


def main():
    check = "--check" in sys.argv
    stale = []
    for path, content in targets():
        file = ROOT / path
        if file.exists() and file.read_text() == content:
            continue
        if check:
            stale.append(path)
        else:
            file.write_text(content)
            print("écrit", path)
    if stale:
        print("Fichiers générés périmés (lancer python3 ui/tokens/generate.py) :", *stale, sep="\n  ")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
