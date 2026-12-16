# Musubi dans la session Sora — état des lieux (16 décembre 2026)

Principe actuel de Musubi (docs/FEUILLE_DE_ROUTE.md de musubi-sora) : « compléter le bureau sans jamais le dupliquer ». Ce qu'un bureau gère déjà ouvre ses propres réglages. Dans une session Sora, il n'y a pas d'autre centre de réglages : Musubi doit donc tout prendre en charge lui-même. Sources examinées :
- musubi-sora, branche sora-integration (083e93d) : crates/musubi-gtk/src/sora.rs, pages/tsunagu.rs, pages/rich.rs, modules/sobi ;
- dans Sora : experiments/panel/settings.h et devices.cpp, le service org.sora.Settings1 qu'utilisent les pages Sora de Musubi.

## Renvois vers un autre bureau (cassés dans Sora)

| Endroit | Ce qui est appelé | Effet dans Sora |
| --- | --- | --- |
| pages/tsunagu.rs : « Ouvrir les paramètres réseau » | gnome-control-center network | ouvre GNOME s'il est installé, sinon rien |
| modules/sobi : écrans, Bluetooth, souris | gnome-control-center, systemsettings, xfce4-* selon XDG_CURRENT_DESKTOP | « Les réglages de ce bureau n'ont pas pu être trouvés » |

Correction prévue : dans une session Sora, ces boutons ouvrent la page Musubi correspondante (screens, connections, input).

## Domaines

| Domaine | Déjà dans Musubi en session Sora | Manque | Moyen | Effort |
| --- | --- | --- | --- | --- |
| Bureau et dock | fond, taille, opacité et indicateurs du dock, horloge, numéro de bureau | — | org.sora.Settings1 | fait |
| Écrans | définition, fréquence, échelle, disposition, HDR, confirmation | — | kscreen-doctor | fait |
| Réseau | Wi-Fi et Bluetooth marche/arrêt, connexion aux réseaux connus | recherche et connexion à un nouveau Wi-Fi (mot de passe), oubli d'un réseau, VPN, détails filaires | NetworkManager par D-Bus (le mot de passe ne passe pas en ligne de commande) | moyen |
| Bluetooth | marche/arrêt, connexion aux appareils associés | recherche et association d'un nouvel appareil | BlueZ par D-Bus, agent d'association | moyen |
| Son | molette de volume dans l'îlot ; Hibiki : profils de carte | choix de la sortie et de l'entrée, volume du micro, test | wpctl / PipeWire | petit à moyen |
| Clavier et souris | page Saisie : réglages du pointeur | disposition du clavier (aujourd'hui fixée à fr dans sora-session), répétition des touches | kxkbrc de KWin, KWin par D-Bus | petit à moyen |
| Apparence | — | un seul interrupteur sombre/clair pour tout Sora : Sora UI, décorations, Kotoba, Qt (qt6ct), GTK/libadwaita | ~/.config/sora/theme.conf, qt6ct.conf, gsettings color-scheme | petit à moyen |
| Énergie | — | extinction de l'écran et mise en veille après inactivité, verrouillage automatique | kscreenlockerrc (verrouillage géré par KWin) ; inactivité via ext-idle-notify (swayidle) et kscreen-doctor --dpms | moyen |
| Date et heure | format de l'horloge | fuseau horaire, synchronisation | timedatectl | petit |
| Applications par défaut | — | navigateur, courriel, fichiers, terminal | mimeapps.list (gio) | petit à moyen |
| Notifications | — | ne pas déranger, durée | configuration de mako | petit |
| Démarrage automatique | — | liste des programmes lancés à l'ouverture | ~/.config/autostart | petit |
| Utilisateurs | — | mot de passe, photo | AccountsService | plus tard |

Constat annexe : le verrouillage d'écran existe (KWin avec kscreenlocker_greet, interface org.freedesktop.ScreenSaver présente dans la VM preview3). L'extinction de l'écran et la veille automatiques n'existent pas encore dans la session Sora.

## Ordre proposé

1. Renvois cassés : ils ouvrent les pages Musubi de Sora. **Fait** (musubi-sora 76e92ce).
2. Apparence : un seul interrupteur sombre/clair cohérent pour tout Sora. **Fait** (voir docs/DECISIONS.md, 16 décembre, thème partagé).
3. Son : choix des périphériques. **Fait** (musubi-sora 7467ea3 : Hibiki dans Sora, volume du micro, icône son de la barre).
4. Réseau et Bluetooth : nouveaux réseaux, association. **Fait** (voir STATUS.md, 16 décembre, étape 4).
5. Énergie : profil d’énergie manuel, écran, veille, verrouillage automatique. **Fait** (voir STATUS.md, 16 décembre, étape 5).
6. Clavier, date et heure, applications par défaut, notifications, démarrage automatique. **Fait** (voir STATUS.md, 16 décembre, étape 6).

Méthode : les réglages propres à la session passent par org.sora.Settings1 (le shell, comme les pages existantes). Les réglages système passent par les modules Musubi existants (Tsunagu, Hibiki). Chaque étape est testée hors écran (captures GTK) et dans le KWin de test, sans VM.
