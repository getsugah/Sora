import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.RadioButton {
    id: control
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.windowText: UI.Theme.text
    palette.disabled.windowText: UI.Theme.textDisabled
    implicitWidth: Math.max(implicitBackgroundWidth, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitContentHeight, implicitIndicatorHeight) + topPadding + bottomPadding
    padding: 4; spacing: 8
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    indicator: Rectangle {
        x: control.leftPadding; y: (control.height - height) / 2
        implicitWidth: 18; implicitHeight: 18; radius: 9
        color: control.checked ? UI.Theme.accent : UI.Theme.field
        border.color: control.checked ? UI.Theme.accent : UI.Theme.border
        opacity: control.enabled ? 1 : 0.5
        Rectangle { anchors.centerIn: parent; width: 7; height: 7; radius: 3.5; color: UI.Theme.knob; visible: control.checked }
        UI.FocusRing { visible: control.visualFocus }
    }
    contentItem: Text {
        leftPadding: control.indicator.width + control.spacing
        text: control.text; font: control.font; verticalAlignment: Text.AlignVCenter
        color: control.palette.windowText
    }
}
