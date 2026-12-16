#!/bin/bash
set -euo pipefail
# Separate, offline test overlay. Use greetd initial_session with a locked
# account only in the overlay. Never export this overlay as the final image.
export LIBGUESTFS_BACKEND=direct
w=$(realpath "$1")
base=$(realpath "$2")
t=$(mktemp -d "$w/login.XXXXXX")
qemu-img create -f qcow2 -F qcow2 -b "$base" "$t/session.qcow2" >/dev/null
cat >"$t/renderer" <<'EOT'
#!/bin/bash
sleep 3
GSK_RENDERER=cairo MUSUBI_CAPTURE_DELAY=2500 MUSUBI_CAPTURE=/var/tmp/sora-ecrans.png MUSUBI_CAPTURE_THEME=dark /usr/lib/sora/musubi --sora screens 2>&1 | systemd-cat -t sora-musubi
glxinfo -B 2>&1 | systemd-cat -t sora-renderer
qdbus6 org.kde.KWin /KWin org.kde.KWin.supportInformation | grep -Ei 'renderer|opengl version|compositing type' | systemd-cat -t sora-renderer
qdbus6 org.freedesktop.ScreenSaver /ScreenSaver | head -5 | systemd-cat -t sora-lock
# Contrôles preview3, lus après l'arrêt dans /var/tmp/sora-checks.txt.
{
    echo "native=$(qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe native 2>&1)"
    echo "dossiers=$(gio mime inode/directory 2>&1 | head -1)"
    sleep 2
    echo "autostart=$(systemctl --user is-active xdg-desktop-autostart.target 2>&1) session=$(systemctl --user is-active sora-session.target graphical-session.target | tr '\n' ' ')"
    echo "autostart-test=$(ls /var/tmp/sora-autostart-ok 2>&1)"
    echo "appimage=$(command -v unsquashfs) fuse=$(ls /usr/lib/x86_64-linux-gnu/libfuse.so.2 2>&1)"
    echo "snapshot0=$(qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot 2>&1)"
} > /var/tmp/sora-checks.txt
sleep 4
gio open "$HOME" 2>>/var/tmp/sora-checks.txt
sleep 6
echo "snapshot1=$(qdbus6 org.sora.Probe /Panel org.freedesktop.DBus.Properties.Get org.sora.Probe snapshot 2>&1)" >> /var/tmp/sora-checks.txt
sleep 6
qdbus6 org.sora.Probe /Zen org.sora.Zen.toggle >> /var/tmp/sora-checks.txt 2>&1
echo "zen=$?" >> /var/tmp/sora-checks.txt
EOT
guestfish -a "$t/session.qcow2" -m /dev/sda3 >/dev/null <<END
write /usr/lib/sora/first-login "#!/bin/bash\nprintf '[initial_session]\\ncommand = \"/usr/bin/sora-session\"\\nuser = \"sora\"\\n' >> /run/sora-greetd.toml\n"
chmod 0755 /usr/lib/sora/first-login
upload $t/renderer /usr/lib/sora/renderer
write /etc/xdg/autostart/sora-test.desktop "[Desktop Entry]\nType=Application\nName=Essai autostart\nExec=/usr/bin/touch /var/tmp/sora-autostart-ok\nOnlyShowIn=Sora;\n"
sh "sed -i '/^wait /i bash /usr/lib/sora/renderer &' /usr/lib/sora/start-desktop"
END
bash "$(dirname "$0")/boot-test.sh" "$w" "$t/session.qcow2" uefi
guestfish --ro -a "$t/session.qcow2" -m /dev/sda3 <<END >"$t/checks.txt" 2>&1 || true
-cat /var/tmp/sora-checks.txt
END
cat "$t/checks.txt"
