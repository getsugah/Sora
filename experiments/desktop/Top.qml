import QtQuick
import Sora.Controls as C
import Sora.UI as S
Item {
    id: root
    opacity: desktop.zen ? 0 : 1
    transform: Translate { y: desktop.zen ? -24 : 0; Behavior on y { NumberAnimation { duration: 600; easing.type: Easing.InOutCubic } } }
    Behavior on opacity { NumberAnimation { duration: 600; easing.type: Easing.InOutCubic } }
    readonly property int rightWidth: status.width
    width: Screen.width
    // Seuls 56 px sont réservés. Le masque d'entrée suit les îlots.
    height: 144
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
                c.fillStyle = S.Theme.dark ? "#ffdab0" : "#f0a860"  // fixe : dessin du soleil
                c.beginPath(); c.arc(12,11,8,Math.PI,2*Math.PI); c.fill()
                c.fillStyle = S.Theme.dark ? "#a8c9e2" : S.Theme.accent  // fixe : dessin de la lune
                c.fillRect(0,12,24,1.5); c.fillRect(5,16,14,1.5)
            }
        }
        Text { x: 47; anchors.verticalCenter: parent.verticalCenter; text: sessionSettings.numbered ? "Sora · " + sessionSettings.number : "Sora"; font.family: "Inter"; font.weight: Font.DemiBold; font.pixelSize: 14; color: S.Theme.text }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: { apps.close(); desktop.overview() } }
    }
    Strip {
        id: center
        objectName: "madoIsland"
        readonly property int room: Math.max(0, root.width - 2 * (16 + Math.max(root.leftWidth, root.rightWidth) + 10))
        property real animatedWidth: island.expanded ? 410 : island.compactWidth
        visible: (island.active || island.activityOpacity > 0 || island.groups > 0)
                 && room >= Math.min(176, island.compactWidth)
        opacity: island.groups > 0 ? 1 : island.activityOpacity
        enabled: !desktop.zen
        x: Math.round((root.width - width) / 2)
        width: Math.min(room, animatedWidth)
        height: island.panelHeight
        clip: true
        Behavior on animatedWidth { NumberAnimation { duration: 260; easing.type: Easing.InOutCubic } }
        Behavior on height { NumberAnimation { duration: 260; easing.type: Easing.InOutCubic } }

        Mado {
            id: island
            anchors.fill: parent
            activity: mado.activity
            metrics: madoMonitor.metrics
            options: sessionSettings.madoOptions
        }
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
            // Infobulle aux couleurs Sora (celle du style Basic est blanche).
            C.ToolTip {
                visible: key.hovered && key.description.length > 0
                delay: 450
                text: key.description
                y: key.height + 6
                x: Math.min(0, key.width - implicitWidth)
                padding: 0; leftPadding: 10; rightPadding: 10; topPadding: 6; bottomPadding: 6
                contentItem: Text {
                    text: key.description
                    font.family: "Inter"; font.pixelSize: 12
                    color: S.Theme.text
                }
                background: Rectangle {
                    radius: 8
                    color: S.Theme.menu
                    border.color: S.Theme.menuBorder
                }
            }
            background: Rectangle { radius: 9; color: key.hovered || key.visualFocus ? S.Theme.hover : "transparent" }
            property bool controls: false
            property bool zen: false
            property string page: ""   // page du centre de contrôle ouverte directement
            onClicked: {
                apps.close()
                if (zen) desktop.toggleZen()
                else if (page) control.open && control.page === page ? control.close() : control.show(page)
                else if (controls) control.toggle()
                else desktop.toggleSession()
            }
        }
        Row {
            id: row
            anchors.centerIn: parent
            // Zone de notification (StatusNotifierItem) : clic pour l'application, clic droit
            // pour son menu, clic du milieu pour l'action secondaire, molette transmise.
            Repeater {
                model: tray.items
                C.ToolButton {
                    id: item
                    required property var modelData
                    width: 32; height: 32
                    anchors.verticalCenter: parent.verticalCenter
                    Accessible.name: modelData.title
                    function openMenu() {
                        if (!tray.hasMenu(modelData.key)) return false
                        const rows = tray.menu(modelData.key)
                        if (!rows.length) return false
                        apps.close()
                        dockMenu.show({title: modelData.title, tray: modelData.key, rows: rows, top: true,
                                       x: Math.round(item.mapToItem(root, item.width / 2, 0).x)})
                        return true
                    }
                    Connections {
                        target: tray
                        function onMenuWanted(key) { if (key === item.modelData.key && item.pressedHere) item.openMenu() }
                    }
                    property bool pressedHere: false
                    contentItem: Image {
                        // Une seule couleur pour toutes les icônes, celle du texte du thème (claire en sombre).
                        source: item.modelData.icon + "&ink=" + encodeURIComponent(String(S.Theme.text))
                        sourceSize: Qt.size(36, 36)
                        width: 18; height: 18
                        fillMode: Image.PreserveAspectFit
                        cache: false; smooth: true
                    }
                    background: Rectangle {
                        radius: 9
                        color: item.hovered ? S.Theme.hover : "transparent"
                        Rectangle {
                            visible: !!item.modelData.attention
                            anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 4
                            width: 6; height: 6; radius: 3; color: S.Theme.warm
                        }
                    }
                    C.ToolTip {
                        visible: item.hovered && !dockMenu.open
                        delay: 450
                        y: item.height + 6
                        padding: 0; leftPadding: 10; rightPadding: 10; topPadding: 6; bottomPadding: 6
                        contentItem: Text {
                            text: item.modelData.tooltip && item.modelData.tooltip !== item.modelData.title
                                  ? item.modelData.title + " · " + item.modelData.tooltip : item.modelData.title
                            textFormat: Text.PlainText
                            font.family: "Inter"; font.pixelSize: 12
                            color: S.Theme.text
                        }
                        background: Rectangle { radius: 8; color: S.Theme.menu; border.color: S.Theme.menuBorder }
                    }
                    TapHandler {
                        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                        onTapped: (point, button) => {
                            if (button === Qt.RightButton) { item.openMenu(); return }
                            apps.close()
                            const at = item.mapToGlobal(item.width / 2, item.height)
                            if (button === Qt.MiddleButton) { tray.secondary(item.modelData.key, at.x, at.y); return }
                            item.pressedHere = true
                            releaseMark.restart()
                            tray.activate(item.modelData.key, at.x, at.y)
                        }
                    }
                    Timer { id: releaseMark; interval: 1500; onTriggered: item.pressedHere = false }
                    WheelHandler { onWheel: event => tray.scroll(item.modelData.key, event.angleDelta.y) }
                }
            }
            Rectangle {
                visible: tray.items.length > 0
                anchors.verticalCenter: parent.verticalCenter
                width: 1; height: 16; color: S.Theme.border
            }
            Item { visible: tray.items.length > 0; width: 6; height: 1 }
            // Date et heure : clic pour le calendrier.
            Text {
                id: clock
                anchors.verticalCenter: parent.verticalCenter
                Accessible.role: Accessible.Button
                Accessible.name: "Calendrier"
                Rectangle {
                    z: -1; anchors.fill: parent; anchors.topMargin: -7; anchors.bottomMargin: -7
                    anchors.leftMargin: 0; anchors.rightMargin: 6
                    radius: 9; color: clockHover.hovered ? S.Theme.hover : "transparent"
                }
                HoverHandler { id: clockHover; cursorShape: Qt.PointingHandCursor }
                TapHandler {
                    onTapped: {
                        apps.close()
                        if (control.open && control.page === "calendrier") control.close()
                        else control.show("calendrier")
                    }
                }
                text: (root.width > 660 ? Qt.locale("fr_FR").toString(root.now,"ddd d MMM") + "    " : "") +
                    Qt.formatTime(root.now, "hh:mm" + (sessionSettings.seconds ? ":ss" : "") + (sessionSettings.twelveHour ? " AP" : ""))
                font.family: "Inter"; font.pixelSize: 13; color: S.Theme.text
                leftPadding: 6; rightPadding: 13
            }
            Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 1; height: 16; color: S.Theme.border }
            Key {
                glyph: quickStatus.networkIcon
                controls: true
                description: quickStatus.network + " · Centre de contrôle"
            }
            Key {
                glyph: quickStatus.muted || quickStatus.volume <= 0 ? "audio-volume-muted-symbolic" : "audio-volume-high-symbolic"
                controls: true
                description: quickStatus.sound + " · Molette pour le volume, clic pour le centre de contrôle"
                WheelHandler { onWheel: event => quickStatus.adjust(event.angleDelta.y > 0 ? 1 : -1) }
            }
            // Ne pas déranger : blanche quand actif, grisée sinon ; clic pour l'historique.
            Key {
                glyph: "notifications-disabled-symbolic"
                page: "notifications"
                icon.color: control.quiet ? S.Theme.text : S.Theme.textDisabled
                description: (control.quiet ? "Ne pas déranger activé" : "Notifications") + " · Historique"
            }
            // Batterie : pourcentage, « + » en charge ; clic pour le détail (page Batterie).
            C.ToolButton {
                id: batteryKey
                visible: quickStatus.battery.length > 0
                readonly property bool plugged: quickStatus.batteryState !== "discharging"
                height: 32; width: batteryText.implicitWidth + 16
                anchors.verticalCenter: parent.verticalCenter
                Accessible.name: "Batterie " + quickStatus.battery + (plugged ? ", branchée" : "")
                contentItem: Text {
                    id: batteryText
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    color: S.Theme.text; font.family: "Inter"; font.pixelSize: 12
                    text: (batteryKey.plugged ? "+ " : "") + quickStatus.battery
                }
                background: Rectangle { radius: 9; color: batteryKey.hovered || batteryKey.visualFocus ? S.Theme.hover : "transparent" }
                onClicked: {
                    apps.close()
                    control.open && control.page === "batterie" ? control.close() : control.show("batterie")
                }
            }
            Key { glyph: "weather-clear-night-symbolic"; description: "Zen · Ne garder que le paysage (Super+Z)"; zen: true }
            Key { glyph: "avatar-default-symbolic"; description: quickStatus.user ? "Session de " + quickStatus.user : "Session Sora" }
            Key { glyph: "system-shutdown-symbolic"; description: "Verrouiller, se déconnecter, redémarrer ou éteindre"; icon.color: S.Theme.warm }
        }
    }
}
