# Fude 筆 — éditeur de texte

`fude [FICHIER…]` : une fenêtre par session (D-Bus `org.sora.Fude`), les lancements suivants ajoutent leurs fichiers en onglets. Session dans `~/.config/sora/fude.conf`.

Raccourcis : Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Maj+S, Ctrl+W, Ctrl+F (Entrée / Maj+Entrée, F3), Ctrl+H, Ctrl+G, Ctrl+± / Ctrl+0, Ctrl+Tab / Ctrl+PgSuiv, Ctrl+Q.

Essais : `QT_QPA_PLATFORM=offscreen fude-test` ; capture : `FUDE_ALONE=1 FUDE_NO_SESSION=1 FUDE_SIZE=1000x640 FUDE_FIND=mot FUDE_CAPTURE=x.png QT_QPA_PLATFORM=offscreen fude fichier`.
