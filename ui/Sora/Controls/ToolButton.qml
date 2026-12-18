import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

// Bouton d'outil : discret, carré pour une icône seule.
T.ToolButton {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight, implicitContentHeight + topPadding + bottomPadding)
    padding: 6; spacing: 6
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    icon.width: 16; icon.height: 16
    contentItem: Row {
        spacing: control.spacing
        Image {
            visible: control.icon.source.toString() !== ""
            source: control.icon.source; width: control.icon.width; height: control.icon.height
            sourceSize: Qt.size(width * 2, height * 2); anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            visible: control.display !== T.AbstractButton.IconOnly && text.length > 0
            text: control.text; font: control.font; anchors.verticalCenter: parent.verticalCenter
            color: control.enabled ? UI.Theme.text : UI.Theme.textDisabled
        }
    }
    background: Rectangle {
        implicitWidth: 30; implicitHeight: 30; radius: UI.Theme.radiusControl
        color: control.down || control.checked ? Qt.darker(UI.Theme.control, 1.6) : control.hovered ? UI.Theme.hover : "transparent"
        Behavior on color { ColorAnimation { duration: UI.Theme.durationFast } }
        UI.FocusRing { visible: control.visualFocus }
    }
}
