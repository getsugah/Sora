// Boutons latéraux de la souris (retour, suivant), sur toute la surface du parent.
// Les autres boutons, la molette et le survol continuent vers les éléments dessous.
import QtQuick

MouseArea {
    signal back()
    signal forward()
    anchors.fill: parent
    z: 1000
    acceptedButtons: Qt.BackButton | Qt.ForwardButton
    onPressed: mouse => mouse.button === Qt.BackButton ? back() : forward()
}
