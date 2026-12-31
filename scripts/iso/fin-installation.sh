#!/bin/sh
# Lancé par l'installeur Debian (preseed/late_command), système installé dans /target.
# in-target envoie la sortie au journal de l'installeur (console Alt+F4 en direct), copié ensuite
# dans /var/log/installer/syslog ; installer-sora.sh tient aussi /var/log/sora-installation.log.
mkdir -p /target/root/sora
cp /cdrom/sora/*.deb /cdrom/sora/installer-sora.sh /cdrom/sora/sora-instantanes /cdrom/sora/configurer.sh /cdrom/sora/sora-archive-key.asc /target/root/sora/
in-target bash /root/sora/installer-sora.sh /root/sora
code=$?
# Réglage écrit par l'installeur (base-installer/install-recommends=false) : il ne vaut que pour
# l'installation, APT garde ensuite son comportement habituel.
rm -f /target/etc/apt/apt.conf.d/00InstallRecommends
exit $code
