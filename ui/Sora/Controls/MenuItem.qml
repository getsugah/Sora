import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.MenuItem {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, 33)
    leftPadding: 11; rightPadding: 11; spacing: 11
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
            text: control.text; font: control.font; anchors.verticalCenter: parent.verticalCenter
            color: control.enabled ? UI.Theme.text : UI.Theme.textDisabled
        }
    }
    indicator: Text {
        visible: control.checkable && control.checked
        x: control.width - width - control.rightPadding; y: (control.height - height) / 2
        text: "✓"; color: UI.Theme.accent; font.pixelSize: UI.Theme.fontBody
    }
    arrow: Text {
        visible: !!control.subMenu
        x: control.width - width - control.rightPadding; y: (control.height - height) / 2
        text: "›"; color: UI.Theme.textSecondary; font.pixelSize: 16
    }
    background: Rectangle {
        implicitWidth: 200; implicitHeight: 33; radius: 8
        color: control.highlighted ? UI.Theme.selection : "transparent"
    }
}
