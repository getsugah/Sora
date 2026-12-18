#pragma once
// Réglages lus par les applications GTK (GSettings org.gnome.desktop.interface, relayés aux
// applications Flatpak, Firefox et Electron par le portail Settings).
// Appliqués à l'ouverture de session et à chaque bascule clair/sombre.
void syncGtk(bool dark);
