# Cohésion et communication

Utiliser D-Bus, activation à la demande, notifications Freedesktop, MPRIS, XDG MIME et portails avant d’ajouter des protocoles Sora. Définir les interfaces spécifiques seulement lorsque nécessaire. Prévoir versionnement, erreurs, délais et absence d’un service. Ne pas faire transiter les gros fichiers ou images par D-Bus si un descripteur ou une URI suffit. Respecter les permissions et ne pas exposer de service privilégié sans contrôle.

Exemples futurs : Espace dans Hako ouvre un aperçu photo/vidéo/PDF ; archives dans le menu contextuel ; date ouvre Koyomi ; lecture MPRIS dans le centre de contrôle ; mail et Hashi notifient le shell ; capture vers presse-papiers ou Kagami ; problème système ouvre Musubi ; thème et ne-pas-déranger partagés. Aucun de ces exemples ne justifie de développer les applications avant le shell.

Une application fermée ne doit pas nécessiter un processus résident sans raison fonctionnelle. Une panne ou désinstallation d’une application ne doit pas bloquer le bureau.

## Musubi et les réglages de la session

Dans une session Sora, Musubi regroupe les réglages de la machine et du bureau. Les pages « Bureau et dock », « Connexions », « Écrans » et « Clavier et souris » figurent dans la barre latérale et la recherche. Les liens directs utilisent `musubi --sora` suivi de `desktop`, `connections`, `screens` ou `input`. Tsunagu accède directement à Connexions. Les autres bureaux gardent leur fonctionnement habituel.

Le client GTK échange des commandes et des états JSON avec la méthode `org.sora.Settings1.Request` sur le bus de session, service `org.sora.Settings1`, objet `/org/sora/Settings`. Sora applique les réglages dans les limites des permissions de la session et assure le retour automatique après 15 secondes sans confirmation d’un changement d’affichage. Les nouveaux profils Wi-Fi et le premier appairage Bluetooth dépendent encore d’outils externes facultatifs.
