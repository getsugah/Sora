#!/bin/bash
# Radios virtuelles pour tester Wi-Fi et Bluetooth sans matériel (Kaji, root par sudo).
#   start : point d'accès WPA2 « Sora-Test » (mot de passe sakura2026, DHCP) sur une carte
#           mac80211_hwsim, l'autre carte restant à NetworkManager ; contrôleurs btvirt avec
#           un faux casque « Casque-Test » visible, associable sans saisie, sans association
#           précédente (comme un vrai appareil mis en mode association).
#   reset-bt : efface les associations entre l'ordinateur et le faux casque ; à lancer avant
#           chaque test, comme on remet un vrai appareil en mode association.
#   stop  : retire tout (profil Wi-Fi de test compris).
# Puis : SORA_WIFI_SSID=Sora-Test SORA_WIFI_PASSWORD=sakura2026 SORA_BT_ADDRESS=<adresse affichée> \
#        bash experiments/desktop/check.sh <compilation>
# Prérequis Debian : hostapd, dnsmasq-base, wpasupplicant, iw, bluez, bluez-test-tools.
# En dehors d'une session locale active, polkit refuse NetworkManager : une règle de test
# temporaire est alors nécessaire (voir REPRISE.md, 16 décembre).
set -eu
state=${XDG_RUNTIME_DIR:-/tmp}/sora-test-radios
# Le contrôleur par défaut (celui de Sora) joue l'ordinateur, l'autre le casque.
roles() {
    host=$(bluetoothctl list | awk '/\[default\]/ {print $2}')
    device=$(bluetoothctl list | awk '!/\[default\]/ && /^Controller/ {print $2; exit}')
    for h in /sys/class/bluetooth/hci*; do
        h=${h##*/}
        a=$(busctl get-property org.bluez /org/bluez/$h org.bluez.Adapter1 Address 2>/dev/null | cut -d'"' -f2)
        if [[ $a == "$host" ]]; then host_hci=$h; fi
        if [[ $a == "$device" ]]; then device_hci=$h; fi
    done
}
reset_bt() {
    roles
    busctl call org.bluez /org/bluez/$host_hci org.bluez.Adapter1 RemoveDevice o "/org/bluez/$host_hci/dev_${device//:/_}" 2>/dev/null || true
    busctl call org.bluez /org/bluez/$device_hci org.bluez.Adapter1 RemoveDevice o "/org/bluez/$device_hci/dev_${host//:/_}" 2>/dev/null || true
}
case ${1:-} in
start)
    mkdir -p "$state"
    sudo modprobe mac80211_hwsim radios=2
    sleep 2
    sudo nmcli device set wlan0 managed no
    cat > "$state/hostapd.conf" <<'EOF'
interface=wlan0
driver=nl80211
ssid=Sora-Test
hw_mode=g
channel=6
wpa=2
wpa_key_mgmt=WPA-PSK
rsn_pairwise=CCMP
wpa_passphrase=sakura2026
EOF
    sleep 3  # NetworkManager doit avoir lâché wlan0, sinon le point d'accès retombe
    sudo hostapd -B -P "$state/hostapd.pid" "$state/hostapd.conf" >/dev/null
    for i in {1..20}; do ip link show wlan0 | grep -q LOWER_UP && break; sleep .5; done
    ip link show wlan0 | grep -q LOWER_UP || { echo "Point d'accès inactif" >&2; exit 1; }
    sudo ip addr add 10.42.99.1/24 dev wlan0 2>/dev/null || true
    sudo dnsmasq --interface=wlan0 --bind-interfaces --except-interface=lo --port=0 \
        --dhcp-range=10.42.99.10,10.42.99.50,12h --pid-file="$state/dnsmasq.pid"
    sudo modprobe hci_vhci
    sudo systemctl start bluetooth
    sudo bash -c "btvirt -l2 >'$state/btvirt.log' 2>&1 & echo \$! >'$state/btvirt.pid'"
    sleep 3
    bluetoothctl power on >/dev/null
    bluetoothctl reset-alias >/dev/null 2>&1 || true  # ancien nom gardé par BlueZ
    roles
    # Faux casque : agent sans saisie, visible et associable en permanence.
    # Groupe de processus propre (setsid) : « stop » l'arrête sans chercher de nom.
    setsid bash -c "(printf 'select %s\npower on\nsystem-alias Casque-Test\npairable on\ndiscoverable-timeout 0\ndiscoverable on\n' $device
        sleep 3; printf 'default-agent\n'; sleep 86400) | bluetoothctl --agent NoInputNoOutput" >"$state/casque.log" 2>&1 &
    echo $! > "$state/casque.pid"
    sleep 4
    reset_bt
    echo "$device" > "$state/casque"
    echo "Radios de test prêtes : Wi-Fi « Sora-Test », Bluetooth SORA_BT_ADDRESS=$device."
    ;;
reset-bt) reset_bt ;;
stop)
    [[ -f $state/casque.pid ]] && kill -- -"$(cat "$state/casque.pid")" 2>/dev/null || true
    if [[ -d /sys/class/bluetooth/hci0 ]]; then reset_bt; fi
    nmcli -t -f NAME connection show | grep -qx Sora-Test && nmcli connection delete id Sora-Test >/dev/null || true
    for f in hostapd dnsmasq btvirt; do
        [[ -f $state/$f.pid ]] && sudo kill "$(cat "$state/$f.pid")" 2>/dev/null || true
    done
    sleep 1
    sudo modprobe -r mac80211_hwsim 2>/dev/null || true
    rm -rf "$state"
    echo "Radios de test retirées."
    ;;
*) echo "Usage : $0 start|reset-bt|stop" >&2; exit 2 ;;
esac
