import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.CheckBox {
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
        implicitWidth: 18; implicitHeight: 18; radius: 5
        color: control.checkState !== Qt.Unchecked ? UI.Theme.accent : UI.Theme.field
        border.color: control.checkState !== Qt.Unchecked ? UI.Theme.accent : UI.Theme.border
        opacity: control.enabled ? 1 : 0.5
        Behavior on color { ColorAnimation { duration: UI.Theme.durationFast } }
        Canvas {
            anchors.fill: parent; visible: control.checkState !== Qt.Unchecked
            onPaint: {
                const c = getContext("2d"); c.reset(); c.strokeStyle = UI.Theme.accentText; c.lineWidth = 2; c.lineCap = "round"; c.lineJoin = "round"
                c.beginPath()
                if (control.checkState === Qt.PartiallyChecked) { c.moveTo(5, 9); c.lineTo(13, 9) }
                else { c.moveTo(4.5, 9.5); c.lineTo(7.5, 12.5); c.lineTo(13.5, 5.5) }
                c.stroke()
            }
            Connections { target: control; function onCheckStateChanged() { parent.requestPaint() } }
        }
        UI.FocusRing { visible: control.visualFocus }
    }
    contentItem: Text {
        leftPadding: control.indicator.width + control.spacing
        text: control.text; font: control.font; verticalAlignment: Text.AlignVCenter
        color: control.palette.windowText
    }
}
