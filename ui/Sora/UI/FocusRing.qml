// Contour d'accent autour de l'élément qui a le focus clavier.
import QtQuick
import Sora.UI

Rectangle {
    property Item target: parent
    anchors.fill: target
    anchors.margins: -3
    radius: target && target.radius !== undefined ? target.radius + 3 : Theme.radiusControl + 3
    color: "transparent"
    border.width: 2
    border.color: Theme.accent
    visible: target && target.activeFocus
    z: 100
}
