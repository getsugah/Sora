// Rangée de réglage : libellé à gauche, contrôle à droite (propriété control).
import QtQuick
import Sora.UI

Item {
    property string label
    property string description
    property bool first: false
    default property alias control: slot.data
    width: parent ? parent.width : 300
    height: description ? 56 : Theme.rowHeight
    Rectangle { visible: !parent.first; x: 14; width: parent.width - 28; height: 1; color: Theme.line }
    Column {
        x: 14; anchors.verticalCenter: parent.verticalCenter; spacing: 2
        Label { text: parent.parent.label }
        Label { visible: text.length > 0; text: parent.parent.description; font.pixelSize: Theme.fontSmall; color: Theme.textSecondary }
    }
    Item { id: slot; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
           width: childrenRect.width; height: childrenRect.height }
}
