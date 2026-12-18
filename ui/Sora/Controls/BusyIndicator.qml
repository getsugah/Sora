import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.BusyIndicator {
    id: control
    implicitWidth: 24; implicitHeight: 24
    contentItem: Canvas {
        id: arc
        opacity: control.running ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: UI.Theme.durationNormal } }
        onPaint: {
            const c = getContext("2d"); c.reset(); c.lineWidth = 2.5; c.lineCap = "round"; c.strokeStyle = UI.Theme.accent
            c.beginPath(); c.arc(width / 2, height / 2, Math.min(width, height) / 2 - 2, 0, Math.PI * 1.4); c.stroke()
        }
        RotationAnimator on rotation { running: control.running && control.visible; from: 0; to: 360; duration: 900; loops: Animation.Infinite }
    }
}
