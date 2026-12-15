// Boutons de fenêtre à droite : réduire, agrandir, fermer. Monochromes,
// plus pâles quand la fenêtre est inactive ; la fermeture rougit au survol.
import QtQuick
import Sora.UI

Row {
    property bool active: true
    property bool maximized: false
    signal minimizeRequested()
    signal maximizeRequested()
    signal closeRequested()
    spacing: 8
    opacity: active ? 1 : 0.6
    IconButton { round: true; width: 22; height: 22; icon: "min"; name: "Réduire"; onClicked: minimizeRequested() }
    IconButton { round: true; width: 22; height: 22; icon: "max"; name: maximized ? "Restaurer" : "Agrandir"; onClicked: maximizeRequested() }
    IconButton { round: true; width: 22; height: 22; icon: "close"; name: "Fermer"; destructive: true; onClicked: closeRequested() }
}
