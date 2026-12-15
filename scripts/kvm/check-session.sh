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
EOT
guestfish -a "$t/session.qcow2" -m /dev/sda3 >/dev/null <<END
write /usr/lib/sora/first-login "#!/bin/bash\nprintf '[initial_session]\\ncommand = \"/usr/bin/sora-session\"\\nuser = \"sora\"\\n' >> /run/sora-greetd.toml\n"
chmod 0755 /usr/lib/sora/first-login
upload $t/renderer /usr/lib/sora/renderer
sh "sed -i '/^wait /i bash /usr/lib/sora/renderer &' /usr/lib/sora/start-desktop"
END
exec bash "$(dirname "$0")/boot-test.sh" "$w" "$t/session.qcow2" uefi
