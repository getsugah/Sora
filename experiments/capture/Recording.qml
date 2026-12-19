// Pastille d'enregistrement en cours : durée, clic pour arrêter.
import QtQuick
import Sora.UI as S

Rectangle {
    width: row.implicitWidth + 24
    height: 36
    radius: 18
    color: hover.hovered ? "#f2363c47" : "#f21b1f26"  // fixe : interface de capture toujours sombre, posée sur l'écran
    border.color: "#24ffffff"  // fixe : interface de capture toujours sombre, posée sur l'écran
    Behavior on color { ColorAnimation { duration: S.Theme.durationFast } }
    HoverHandler { id: hover }
    TapHandler { onTapped: capture.stop() }
    Row {
        id: row
        anchors.centerIn: parent
        spacing: 10
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 10; height: 10; radius: 5
            color: S.Theme.danger
            SequentialAnimation on opacity {
                running: !capture.rendering
                loops: Animation.Infinite
                NumberAnimation { to: 0.35; duration: 700; easing.type: Easing.InOutSine }
                NumberAnimation { to: 1; duration: 700; easing.type: Easing.InOutSine }
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: capture.rendering ? "Finalisation…"
                  : Math.floor(capture.elapsed / 60) + ":" + String(capture.elapsed % 60).padStart(2, "0")
            color: S.Theme.text
            font.family: S.Theme.font
            font.pixelSize: S.Theme.fontBody
            font.features: { "tnum": 1 }
        }
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            visible: !capture.rendering
            width: 12; height: 12; radius: 3
            color: S.Theme.text
        }
    }
}
