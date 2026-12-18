import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.TabButton {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: 5; leftPadding: 16; rightPadding: 16
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    contentItem: Text {
        text: control.text; font: control.font; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        color: !control.enabled ? UI.Theme.textDisabled : control.checked ? UI.Theme.text : UI.Theme.textSecondary
    }
    background: Rectangle {
        implicitHeight: 26; radius: UI.Theme.radiusControl - 2
        color: !control.checked && control.hovered ? UI.Theme.hover : "transparent"
        UI.FocusRing { visible: control.visualFocus }
    }
}
