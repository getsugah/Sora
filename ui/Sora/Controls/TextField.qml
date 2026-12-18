import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.TextField {
    id: control
    implicitWidth: implicitBackgroundWidth + leftInset + rightInset || Math.max(contentWidth, placeholder.implicitWidth) + leftPadding + rightPadding
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    leftPadding: 10; rightPadding: 10; topPadding: 6; bottomPadding: 6
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    color: enabled ? UI.Theme.text : UI.Theme.textDisabled
    selectionColor: UI.Theme.selection; selectedTextColor: UI.Theme.text
    placeholderTextColor: UI.Theme.textDisabled
    passwordCharacter: "•"
    verticalAlignment: TextInput.AlignVCenter
    Text {
        id: placeholder
        x: control.leftPadding; y: control.topPadding
        width: control.width - control.leftPadding - control.rightPadding; height: control.height - control.topPadding - control.bottomPadding
        text: control.placeholderText; font: control.font; color: control.placeholderTextColor
        verticalAlignment: control.verticalAlignment; elide: Text.ElideRight
        visible: !control.length && !control.preeditText
    }
    background: Rectangle {
        implicitWidth: 200; implicitHeight: 32; radius: UI.Theme.radiusControl
        color: UI.Theme.field
        border.color: control.activeFocus ? UI.Theme.accent : UI.Theme.border
        opacity: control.enabled ? 1 : 0.6
    }
}
