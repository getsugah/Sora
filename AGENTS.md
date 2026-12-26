# Sora — Guide commun Codex / Claude Code

Sora (空, ciel) est un environnement de bureau Linux natif, fluide, sobre et cohérent. Getsugah définit la direction du produit. Le shell est la priorité absolue ; les applications et l’ISO viennent ensuite.

## Travail sur Kaji
La machine de développement est dédiée et les agents disposent de tous les droits nécessaires. Ils peuvent installer les dépendances, compiler, configurer les services, utiliser sudo, expérimenter et corriger librement. Privilégier les solutions simples et éprouvées ; ne pas multiplier les validations humaines pour les décisions ordinaires d’implémentation. Les choix structurants sont documentés dans docs/DECISIONS.md ; si un obstacle impose de les remettre en cause, expliquer le compromis et en discuter avec Getsugah.

Codex et Claude Code travaillent alternativement sur le même dépôt Git, sans répartition imposée. Lire STATUS.md et les documents pertinents, inspecter git status et les derniers commits, puis reprendre la tâche en cours. Préserver les modifications existantes. En fin de session, consigner le commit, les commandes de build/test, les résultats réels, les problèmes et la prochaine tâche dans STATUS.md. Ne pas présenter un test non exécuté comme réussi.

## Direction technique
Debian 13 + Backports ciblés ; KWin Wayland autonome sans Plasma Shell ni fork initial ; Qt6/QML, Rust pour les backends lorsque pertinent, C++ pour les ponts Qt/KWin si nécessaire ; OpenGL via Qt Quick RHI. Sessions Linux standards PAM/logind/systemd utilisateur, D-Bus et XDG. Pas de pile propriétaire parallèle. Construire d’abord un bureau installable sur Debian, pas une ISO. Voir docs/ARCHITECTURE.md et docs/ROADMAP.md.

## Design
Suivre design/DESIGN_SYSTEM.md et design/INTERACTIONS.md. Les futures maquettes validées sont les références visuelles. Toute fenêtre, boîte ou confirmation, y compris dans les applications maison distribuées à part (Shinka, Takumi, Tomo…), suit l'interface de Sora : voir « Toutes les fenêtres suivent l'interface de Sora » dans design/DESIGN_SYSTEM.md. Les valeurs proposées sont ajustables. Super seul ouvre les fenêtres existantes, jamais la grille des applications. Le tiling est une extension du shell, pas un remplacement imposé du mode flottant.

À chaque reprise, lire REPRISE.md et y ajouter après chaque étape les modifications, méthodes, commandes, résultats et limites, en complément de STATUS.md.

## Publication
Ne publier un paquet (`scripts/depot/publier.sh`) qu’à partir d’un commit : jamais depuis un arbre de travail non enregistré. Avant toute publication de `sora-session`, compiler entièrement, faire passer `ctest` et la suite complète `experiments/desktop/check.sh` jusqu’à son fichier `success`, au moins deux fois de suite, puisque certaines étapes dépendent du minutage. Ne jamais déclarer une suite verte sur un passage interrompu par une limite de temps. Consigner la commande et le résultat réel dans STATUS.md et REPRISE.md.
