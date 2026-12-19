import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.TextArea {
    id: control
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.text: UI.Theme.text
    palette.disabled.text: UI.Theme.textDisabled
    implicitWidth: Math.max(contentWidth + leftPadding + rightPadding, implicitBackgroundWidth + leftInset + rightInset, placeholder.implicitWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(contentHeight + topPadding + bottomPadding, implicitBackgroundHeight + topInset + bottomInset)
    padding: 10
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    color: palette.text
    selectionColor: UI.Theme.selection; selectedTextColor: UI.Theme.text
    placeholderTextColor: UI.Theme.textDisabled
    wrapMode: TextEdit.Wrap
    Text {
        id: placeholder
        x: control.leftPadding; y: control.topPadding
        width: control.width - control.leftPadding - control.rightPadding
        text: control.placeholderText; font: control.font; color: control.placeholderTextColor
        wrapMode: Text.Wrap; visible: !control.length && !control.preeditText
    }
    background: Rectangle {
        implicitWidth: 200; implicitHeight: 80; radius: UI.Theme.radiusControl
        color: UI.Theme.field
        border.color: control.activeFocus ? UI.Theme.accent : UI.Theme.border
    }
}
