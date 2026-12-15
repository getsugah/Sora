#!/bin/bash
# Vérifie si KWin accorde org_kde_plasma_window_management à un client déclaré
# par X-KDE-Wayland-Interfaces dans son fichier .desktop. Session KWin virtuelle
# isolée, HOME temporaire, aucune modification du compte.
# Prérequis : kwin-wayland, plasma-wayland-protocols, libwayland-dev, weston, x11-utils.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
if [[ ${1:-} != --client ]]; then
    root=$(mktemp -d)
    echo "Résultats dans $root"
    xml=/usr/share/plasma-wayland-protocols/plasma-window-management.xml
    wayland-scanner client-header "$xml" "$root/plasma-window-management-client.h" 2>/dev/null
    wayland-scanner private-code "$xml" "$root/pwm.c" 2>/dev/null
    mkdir -p "$root/bin" "$root/.local/share/applications"
    cc -O2 -Wall -I"$root" "$here/probe.c" "$root/pwm.c" -o "$root/bin/probe-refuse" $(pkg-config --cflags --libs wayland-client)
    cp "$root/bin/probe-refuse" "$root/bin/probe-autorise"
    cat > "$root/.local/share/applications/sora-probe.desktop" <<DESK
[Desktop Entry]
Type=Application
Name=Sonde Sora
Exec=$root/bin/probe-autorise
X-KDE-Wayland-Interfaces=org_kde_plasma_window_management
DESK
    # Sora fournira /etc/xdg/menus/sora-applications.menu ; ici dans XDG_CONFIG_HOME.
    mkdir -p "$root/.config/menus"
    cp "$here/sora-applications.menu" "$root/.config/menus/"
    envs=(PATH=/usr/bin:/bin HOME="$root" XDG_RUNTIME_DIR="$root" LANG=C.UTF-8 XDG_MENU_PREFIX=sora-)
    env -i "${envs[@]}" kbuildsycoca6 --noincremental >/dev/null 2>&1
    env -i "${envs[@]}" QT_LOGGING_RULES="KWIN_UTILS.debug=true" timeout -k 3 30 dbus-run-session -- kwin_wayland --virtual --xwayland \
        --exit-with-session "/bin/bash $here/check.sh --client" 2>"$root/kwin.log" || true
    cat "$root/result"
    grep -q '^refusé: SORA_WM_GLOBAL absent' "$root/result"
    grep -q '^autorisé: SORA_WM_ACTIVATE_OK' "$root/result"
    echo "Accès accordé uniquement au client déclaré."
    exit 0
fi
cd "$HOME"
weston-simple-shm & a=$!
xmessage Sora & b=$!
trap 'kill $a $b 2>/dev/null || true' EXIT
sleep 1.5
{ bin/probe-refuse || true; } | sed 's/^/refusé: /' > result
{ bin/probe-autorise || true; } | sed 's/^/autorisé: /' >> result
