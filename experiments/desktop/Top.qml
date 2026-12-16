import QtQuick
import QtQuick.Controls.Basic as C
import Sora.UI as S
Item {
    id: root
    opacity: desktop.zen ? 0 : 1
    transform: Translate { y: desktop.zen ? -24 : 0; Behavior on y { NumberAnimation { duration: 600; easing.type: Easing.InOutCubic } } }
    Behavior on opacity { NumberAnimation { duration: 600; easing.type: Easing.InOutCubic } }
    readonly property int rightWidth: status.width
    width: Screen.width
    height: 56
    readonly property int extra: (sessionSettings.twelveHour ? 30 : 0) + (sessionSettings.seconds ? 24 : 0)
    property date now: new Date()
    Timer {
        interval: sessionSettings.seconds ? 1000 : Math.max(1000, (60 - parent.now.getSeconds()) * 1000)
        running: true
        repeat: true
        onTriggered: parent.now = new Date()
    }
    component Strip: Rectangle {
        y: 10
        height: 36
        radius: 12
        color: S.Theme.island
        border.color: S.Theme.islandLine
        Behavior on color { ColorAnimation { duration: S.Theme.durationNormal } }
    }
    // Application active, suivie par le dock (titre de la fenêtre active).
    readonly property var activeWindow: JSON.parse(bridge.snapshot).find(w => w.active) || null
    readonly property int leftWidth: (sessionSettings.numbered ? 128 : 96)
        + (activeWindow ? Math.min(activeName.implicitWidth, 220) + 21 : 0)
    Strip {
        x: 16
        width: root.leftWidth
        Rectangle { visible: !!root.activeWindow; x: (sessionSettings.numbered ? 128 : 96) - 6; y: 10; width: 1; height: 16; color: S.Theme.border }
        Text {
            id: activeName
            visible: !!root.activeWindow
            x: (sessionSettings.numbered ? 128 : 96) + 6; width: Math.min(implicitWidth, 220)
            anchors.verticalCenter: parent.verticalCenter
            text: {
                if (!root.activeWindow) return ""
                void apps.pinned  // réévalue quand le catalogue change
                return apps.nameFor(root.activeWindow.name) || root.activeWindow.title
            }
            elide: Text.ElideRight; textFormat: Text.PlainText
            font.family: "Inter"; font.weight: Font.Medium; font.pixelSize: 14; color: S.Theme.text
        }
        Canvas {
            id: logo
            x: 14; y: 8; width: 24; height: 20
            Connections { target: S.Theme; function onDarkChanged() { logo.requestPaint() } }
            onPaint: {
                const c = getContext("2d")
                c.fillStyle = S.Theme.dark ? "#ffdab0" : "#f0a860"
                c.beginPath(); c.arc(12,11,8,Math.PI,2*Math.PI); c.fill()
                c.fillStyle = S.Theme.dark ? "#a8c9e2" : S.Theme.accent
                c.fillRect(0,12,24,1.5); c.fillRect(5,16,14,1.5)
            }
        }
        Text { x: 47; anchors.verticalCenter: parent.verticalCenter; text: sessionSettings.numbered ? "Sora · " + sessionSettings.number : "Sora"; font.family: "Inter"; font.weight: Font.DemiBold; font.pixelSize: 14; color: S.Theme.text }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: { apps.close(); desktop.overview() } }
    }
    Strip {
        id: status
        anchors.right: parent.right; anchors.rightMargin: 16
        width: row.width + 20
        component Key: C.ToolButton {
            id: key
            property string description
            width: 34; height: 32
            property string glyph: ""
            icon.source: glyph ? "symbols/" + glyph + ".png" : ""
            icon.width: 17; icon.height: 17; icon.color: S.Theme.text
            Accessible.name: description
            C.ToolTip.visible: hovered
            C.ToolTip.delay: 450
            C.ToolTip.text: description
            background: Rectangle { radius: 9; color: key.hovered || key.visualFocus ? S.Theme.hover : "transparent" }
            property bool connections: false
            property bool sound: false
            property bool zen: false
            onClicked: {
                apps.close()
                if (zen) desktop.toggleZen()
                else if (sound) audio.toggle()
                else if (connections) {
                    if (desktop.sessionOpen()) desktop.toggleSession()
                    audio.close()
                    sessionSettings.openMusubi("connections")
                } else desktop.toggleSession()
            }
        }
        Row {
            id: row
            anchors.centerIn: parent
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: (root.width > 660 ? Qt.locale("fr_FR").toString(root.now,"ddd d MMM") + "    " : "") +
                    Qt.formatTime(root.now, "hh:mm" + (sessionSettings.seconds ? ":ss" : "") + (sessionSettings.twelveHour ? " AP" : ""))
                font.family: "Inter"; font.pixelSize: 13; color: S.Theme.text
                leftPadding: 6; rightPadding: 13
            }
            Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 1; height: 16; color: S.Theme.border }
            Key {
                glyph: quickStatus.networkIcon
                connections: true
                description: quickStatus.network + " · Connexions"
            }
            Key {
                glyph: quickStatus.muted || quickStatus.volume <= 0 ? "audio-volume-muted-symbolic" : "audio-volume-high-symbolic"
                sound: true
                description: quickStatus.sound + " · Molette pour le volume, clic pour choisir la sortie et le micro"
                WheelHandler { onWheel: event => quickStatus.adjust(event.angleDelta.y > 0 ? 1 : -1) }
            }
            Text {
                visible: quickStatus.battery.length > 0
                anchors.verticalCenter: parent.verticalCenter
                color: S.Theme.text; font.pixelSize: 12; text: quickStatus.battery
            }
            Key { glyph: "weather-clear-night-symbolic"; description: "Zen · Ne garder que le paysage (Super+Z)"; zen: true }
            Key { glyph: "avatar-default-symbolic"; description: quickStatus.user ? "Session de " + quickStatus.user : "Session Sora" }
            Key { glyph: "system-shutdown-symbolic"; description: "Verrouiller, se déconnecter, redémarrer ou éteindre"; icon.color: S.Theme.warm }
        }
    }
}
