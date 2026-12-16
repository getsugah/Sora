import QtQuick
import "DockLayout.js" as DockLayout
import Sora.UI as S

Item {
    id: root
    opacity: desktop.zen ? 0 : 1
    transform: Translate { y: desktop.zen ? 40 : 0; Behavior on y { NumberAnimation { duration: 600; easing.type: Easing.InOutCubic } } }
    Behavior on opacity { NumberAnimation { duration: 600; easing.type: Easing.InOutCubic } }
    readonly property int count: 6 + apps.pinned.length
    width: DockLayout.widthFor(desktop.dockSize, count)
    height: 84
    // Plusieurs docks (un par écran) : seulement les fenêtres dont le centre est sur cet écran.
    readonly property var windows: JSON.parse(bridge.snapshot).filter(w => !perScreen || !w.rect || here(w.rect))
    function here(r) {
        const x = r[0] + r[2] / 2, y = r[1] + r[3] / 2
        return x >= Screen.virtualX && x < Screen.virtualX + Screen.width &&
               y >= Screen.virtualY && y < Screen.virtualY + Screen.height
    }
    readonly property var names: ["Applications", "Hako · Fichiers", "Kagami · Photos", "Fude · Éditeur de texte",
                                 "Musubi · Bureau et dock", desktop.nativeSession ? "Session et alimentation" : "Quitter la démo"]
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: { apps.close(); sessionSettings.openMusubi("desktop") }
    }
    Rectangle {
        id: bar
        anchors.centerIn: parent
        width: root.width - 20
        height: [54,66,78][desktop.dockSize]
        radius: height*.3
        color: desktop.solid ? Qt.rgba(S.Theme.dock.r, S.Theme.dock.g, S.Theme.dock.b, 1) : S.Theme.dock
        border.color: S.Theme.islandLine
        Behavior on color { ColorAnimation { duration: S.Theme.durationNormal } }
        Behavior on height { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
        Row {
            anchors.centerIn: parent
            Repeater {
                model: root.count
                Item {
                    id: icon
                    required property int index
                    readonly property int kind: index < 4 ? index : index >= root.count - 2 ? index - root.count + 6 : -1
                    readonly property var app: kind === -1 ? apps.pinned[index - 4] : null
                    readonly property string title: app ? app.name : root.names[kind] || ""
                    width: bar.width / root.count
                    height: [38,46,54][desktop.dockSize]
                    Accessible.role: Accessible.Button
                    Accessible.name: title
                    readonly property var client: root.windows.find(w => app ?
                        (w.name.toLowerCase() + ".desktop" === app.id.toLowerCase() ||
                         w.name.toLowerCase().split(".").pop() + ".desktop" === app.id.toLowerCase() ||
                         (app.wm && w.name.toLowerCase() === app.wm)) :
                        kind >= 1 && kind <= 3 && w.name === "sora-sample-" + (kind-1))
                    Glyph {
                        anchors.centerIn: parent; width: parent.height; height: width
                        kind: Math.max(0, icon.kind); visible: icon.kind >= 0; hot: hover.hovered
                    }
                    Image {
                        anchors.centerIn: parent; width: parent.height; height: width
                        sourceSize: Qt.size(64,64); fillMode: Image.PreserveAspectFit
                        source: icon.app ? icon.app.icon : ""
                        opacity: hover.hovered ? .8 : 1
                    }
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: parent.height + 2
                        width: icon.client?.active ? 14 : 5
                        height: 4; radius: 2
                        visible: desktop.indicators && !!icon.client
                        color: icon.client?.active ? S.Theme.accent : S.Theme.textSecondary
                    }
                    HoverHandler {
                        id: hover
                        cursorShape: Qt.PointingHandCursor
                        onHoveredChanged: if (!hovered && desktop.hint === icon.title) desktop.showHint("")
                    }
                    Timer {
                        interval: 450
                        running: hover.hovered && !apps.opened
                        onTriggered: desktop.showHint(icon.title)
                    }
                    TapHandler { onTapped: icon.activate() }
                    Accessible.onPressAction: activate()
                    function activate() {
                        desktop.showHint("")
                        if (kind !== 0) apps.close()
                        if (kind === 0) apps.toggle()
                        else if (kind === 4) sessionSettings.openMusubi("desktop")
                        else if (kind === 5) { if (desktop.nativeSession) desktop.toggleSession(); else desktop.leave() }
                        else if (client && client.active && bridge.native) bridge.minimize(client.id)
                        else if (client) bridge.activate(client.id)
                        else if (app) apps.start(app.id)
                        else desktop.launch(kind-1)
                    }
                }
            }
        }
    }
}
