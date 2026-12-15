# Validation

- Session : démarrage, connexion/déconnexion, logind actif, bus utilisateur, arrêt propre, absence de plasmashell.
- Fenêtres : Qt/GTK/XWayland, focus, Alt+Tab, Super, espaces, tiling, tailles minimales, plein écran et fenêtres modales.
- Affichage : 120 Hz, HiDPI, écrans multiples, branchement/débranchement, veille/reprise.
- Intégration : Polkit graphique, Musubi, notifications, MPRIS, USB, réseau, audio, Bluetooth, portails Firefox/Flatpak.
- Sécurité : verrouillage effectif, authentification PAM, permissions des opérations privilégiées.
- Robustesse : redémarrage du shell si possible, application absente ou plantée, erreurs lisibles, absence de processus orphelins.
- Packaging : installation/désinstallation sur Debian propre, dépendances runtime, pas d’outils de développement inutiles.

Les tests peuvent être automatisés ou manuels selon pertinence. Indiquer clairement les tests non exécutés et les limites des tests en VM/headless. Les mesures sur Kaji ne remplacent pas la validation Zen 4 sur le PC cible.
