import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.ItemDelegate {
    id: control
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.text: UI.Theme.text
    palette.disabled.text: UI.Theme.textDisabled
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, 36)
    leftPadding: 12; rightPadding: 12; spacing: 10
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    contentItem: Text {
        text: control.text; font: control.font; elide: Text.ElideRight; verticalAlignment: Text.AlignVCenter
        color: control.highlighted ? UI.Theme.selectionText : control.palette.text
    }
    background: Rectangle {
        radius: UI.Theme.radiusControl
        color: control.highlighted || control.down ? UI.Theme.selection : control.hovered ? UI.Theme.hover : "transparent"
        UI.FocusRing { visible: control.visualFocus }
    }
}
