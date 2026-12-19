import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

// Interrupteur : même dessin que Sora.UI Switch.
T.Switch {
    id: control
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.windowText: UI.Theme.text
    palette.disabled.windowText: UI.Theme.textDisabled
    implicitWidth: Math.max(implicitBackgroundWidth, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitContentHeight, implicitIndicatorHeight) + topPadding + bottomPadding
    padding: 4; spacing: 10
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    indicator: Rectangle {
        x: control.text ? control.width - width - control.rightPadding : control.leftPadding
        y: (control.height - height) / 2
        implicitWidth: 34; implicitHeight: 20; radius: 10
        color: control.checked ? UI.Theme.accent : UI.Theme.track
        opacity: control.enabled ? 1 : 0.5
        Behavior on color { ColorAnimation { duration: UI.Theme.durationNormal } }
        Rectangle {
            width: 16; height: 16; radius: 8; y: 2
            x: Math.max(2, Math.min(parent.width - width - 2, control.visualPosition * parent.width - width / 2))
            color: UI.Theme.knob
            Behavior on x { enabled: !control.pressed; NumberAnimation { duration: UI.Theme.durationNormal; easing.type: Easing.OutCubic } }
        }
        UI.FocusRing { visible: control.visualFocus }
    }
    contentItem: Text {
        rightPadding: control.indicator.width + control.spacing
        text: control.text; font: control.font; verticalAlignment: Text.AlignVCenter
        color: control.palette.windowText
    }
}
