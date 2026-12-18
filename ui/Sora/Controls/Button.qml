import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

// Bouton : « highlighted » = action principale (accent), « flat » = discret sans fond au repos.
T.Button {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding, 32)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: 6; leftPadding: 14; rightPadding: 14; spacing: 6
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody; font.weight: Font.Medium
    icon.width: 16; icon.height: 16
    icon.color: label.color
    contentItem: Item {
        implicitWidth: row.implicitWidth; implicitHeight: Math.max(20, row.implicitHeight)
        Row {
            id: row
            anchors.centerIn: parent; spacing: control.spacing
            Image {
                visible: control.icon.source.toString() !== "" && control.display !== T.AbstractButton.TextOnly
                source: control.icon.source; width: control.icon.width; height: control.icon.height
                sourceSize: Qt.size(width * 2, height * 2); anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                id: label
                visible: control.display !== T.AbstractButton.IconOnly && text.length > 0
                text: control.text; font: control.font; anchors.verticalCenter: parent.verticalCenter
                color: !control.enabled ? UI.Theme.textDisabled : control.highlighted ? UI.Theme.accentText : UI.Theme.text
            }
        }
    }
    background: Rectangle {
        implicitWidth: 88; implicitHeight: 32
        radius: UI.Theme.radiusControl
        color: !control.enabled ? (control.flat ? "transparent" : UI.Theme.control)
             : control.highlighted ? (control.down ? Qt.darker(UI.Theme.accent, 1.2) : control.hovered ? Qt.lighter(UI.Theme.accent, 1.08) : UI.Theme.accent)
             : control.down || control.checked ? Qt.darker(UI.Theme.control, 1.6) : control.hovered ? UI.Theme.hover
             : control.flat ? "transparent" : UI.Theme.control
        Behavior on color { ColorAnimation { duration: UI.Theme.durationFast } }
        UI.FocusRing { visible: control.visualFocus }
    }
}
