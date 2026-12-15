import QtQuick
import "Layout.js" as Layout
import "DockLayout.js" as DockLayout
import org.kde.kwin as KWin

KWin.SceneEffect {
    id: effect
    Component.onCompleted: visible = true

    delegate: Rectangle {
        id: scene
        color: "#151D28"
        focus: true
        enabled: !leaving
        property var clients: []
        property var original: ({})
        property string key: ""
        readonly property var layouts: Layout.choices(clients.length)
        property var wallpaper
        property var topStrip
        property var dock
        readonly property bool branded: !!wallpaper
        property bool leaving: false
        function dismiss() {
            if (!branded) {
                effect.visible = false
                return
            }
            leaving = true
            closeDelay.start()
        }
        Timer {
            id: closeDelay
            interval: 145
            onTriggered: effect.visible = false
        }
        readonly property int topInset: topStrip ? topStrip.height : 0
        readonly property int bottomInset: dock ? (branded ? dock.height : 64) : 0
        Loader {
            anchors.fill: parent
            active: scene.branded
            sourceComponent: KWin.WindowThumbnail {
                wId: scene.wallpaper?.internalId ?? ""
            }
        }
        Rectangle {
            anchors.fill: parent
            color: "#101c2c"
            opacity: scene.branded && scene.ready && !scene.leaving ? .72 : 0
            Behavior on opacity { NumberAnimation { duration: 180 } }
        }
        Loader {
            anchors.top: parent.top
            active: !!scene.topStrip
            sourceComponent: KWin.WindowThumbnail {
                width: scene.width
                height: scene.topInset
                wId: scene.topStrip?.internalId ?? ""
                TapHandler { onTapped: scene.dismiss() }
            }
        }
        property int choice: 0
        property int selected: 0
        property var assignments: []
        property int dragging: -1
        property int destination: -1
        property point pointer
        property string warning: ""
        readonly property bool canArrange: clients.length >= 2 && clients.length <= 4
        readonly property bool canPromote: clients.length === 2 || clients.length === 3

        function clearDrag() {
            dragging = -1
            destination = -1
        }
        function resetPreview() {
            clearDrag()
            warning = ""
            assignments = clients.map((_,i) => i)
            choice = 0
        }
        onChoiceChanged: {
            warning = ""
            clearDrag()
            if (!choice) assignments = clients.map((_,i) => i)
        }
        function exchange(source, target) {
            if (!canArrange) return
            const next = Layout.swap(assignments, source, target)
            if (next === assignments) return
            if (!choice) choice = 1
            assignments = next
            selected = source
            warning = ""
        }
        function promote(index) {
            if (!canPromote || !clients[index]) return
            choice = 2
            exchange(index, assignments.indexOf(0))
            selected = index
        }
        function moveSelection(delta) {
            if (!canArrange) return
            const count = clients.length
            exchange(selected, assignments.indexOf((assignments[selected] + delta + count) % count))
        }
        function updateDrag(index, pos) {
            if (!canArrange || !clients[index]) return
            pointer = pos
            dragging = index
            const target = Layout.hit(clients.map((_,i) => cards.itemAt(i)), pos.x, pos.y)
            destination = target === index ? -1 : target
        }
        function drop() {
            const from = dragging, to = destination
            clearDrag()
            exchange(from, to)
        }
        property bool ready: false
        property int intermediateWidths: 0
        readonly property real fraction: [0, 0.5, 2/3][choice]
        // Both preview rectangles share a single animated boundary.
        property real boundary: width * (fraction || 0.5)
        Behavior on boundary {
            enabled: scene.ready
            NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
        }

        function refresh() {
            const stack = KWin.Workspace.stackingOrder
            watchers.model = stack.filter(w => w.normalWindow)
            // KWin 6.3 reports the same resourceClass for all layer surfaces.
            const shell = stack.filter(w => w.resourceClass === "sora-probe" && w.skipTaskbar)
            wallpaper = shell.find(w => w.width === width && w.height === height) || null
            topStrip = shell.find(w => w.y === 0 && w.height < height) || null
            dock = shell.find(w => w.y > 0 && w.width < width && w.y + w.height === height) || null
            const next = stack.filter(w => w.normalWindow && !w.skipTaskbar && !w.deleted &&
                                       (!w.desktops.length || w.desktops.includes(KWin.Workspace.currentDesktop)))
                              .sort((a,b) => String(a.internalId).localeCompare(String(b.internalId)))
            const ids = next.map(w => String(w.internalId)).join("|")
            if (ready && key === ids) return
            const focused = clients[selected] || KWin.Workspace.activeWindow
            key = ids
            const positions = {}
            for (const w of next) {
                const id = String(w.internalId)
                positions[id] = original[id] || Qt.rect(w.x, w.y, w.width, w.height)
            }
            original = positions
            clients = next
            resetPreview()
            selected = Math.max(0, next.indexOf(focused))
            console.log("SORA_VIEW", width, height, cards.count,
                        dock ? dock.width : 0, dock ? dock.height : 0)
        }
        Connections {
            target: KWin.Workspace
            function onCurrentDesktopChanged() { Qt.callLater(scene.refresh) }
            function onWindowAdded() { Qt.callLater(scene.refresh) }
            function onWindowRemoved() { Qt.callLater(scene.refresh) }
        }
        Instantiator {
            id: watchers
            model: []
            delegate: Connections {
                required property var modelData
                target: modelData
                function onDesktopsChanged() { Qt.callLater(scene.refresh) }
                function onSkipTaskbarChanged() { Qt.callLater(scene.refresh) }
            }
        }
        Component.onCompleted: {
            refresh()
            ready = true
            forceActiveFocus()
        }
        function applyLayout() {
            if (clients.some(w => !w)) return
            const rects = clients.map((w,i) => {
                if (!choice) return original[String(w.internalId)]
                const zone = Layout.zone(clients.length, assignments[i], choice, fraction)
                const r = Layout.geometry(zone, width, height - topInset - bottomInset)
                return Qt.rect(r.x, r.y + topInset, r.width, r.height)
            })
            if (choice && clients.some((w,i) => w.fullScreen || !w.resizeable || !w.moveable ||
                rects[i].width > w.maxSize.width || rects[i].height > w.maxSize.height ||
                rects[i].width < w.minSize.width || rects[i].height < w.minSize.height)) {
                warning = "Une fenêtre ne peut pas prendre cette taille. Choisissez une autre disposition."
                return false
            }
            clients.forEach((w,i) => { w.frameGeometry = rects[i] })
            return true
        }
        function accept(index) {
            const target = clients[index]
            if (!target) return
            if (choice && !applyLayout()) return
            target.minimized = false
            KWin.Workspace.activeWindow = target
            dismiss()
        }
        Keys.onPressed: event => {
            event.accepted = true
            if (dragging >= 0 && event.key !== Qt.Key_Escape) return
            const shift = event.modifiers & Qt.ShiftModifier
            switch (event.key) {
            case Qt.Key_Escape: resetPreview(); dismiss(); break
            case Qt.Key_P: promote(selected); break
            case Qt.Key_Return: case Qt.Key_Enter: accept(selected); break
            case Qt.Key_Left: case Qt.Key_Right: {
                const delta = event.key === Qt.Key_Left ? -1 : 1
                if (shift) moveSelection(delta)
                else choice = (choice + layouts.length + delta) % layouts.length
                break
            }
            case Qt.Key_Tab: case Qt.Key_Backtab:
                if (clients.length) {
                    const direction = (event.key === Qt.Key_Backtab || shift) ? -1 : 1
                    selected = assignments.indexOf((assignments[selected] + clients.length + direction) % clients.length)
                }
                break
            case Qt.Key_1: case Qt.Key_2: case Qt.Key_3: if (event.key - Qt.Key_1 < layouts.length) choice = event.key - Qt.Key_1; break
            default: event.accepted = false
            }
        }
        Text {
            anchors { top: parent.top; topMargin: 36; horizontalCenter: parent.horizontalCenter }
            text: scene.branded ? "Fenêtres" : "S O R A     /     Fenêtres"
            font.family: "Inter"
            font.weight: Font.DemiBold
            color: "#E9EDF2"
            font.pixelSize: 20
        }
        Repeater {
            id: cards
            model: scene.clients
            Rectangle {
                id: card
                required property int index
                required property var modelData
                readonly property int slotIndex: scene.assignments[index] ?? index
                readonly property var zone: Layout.zone(scene.clients.length, slotIndex, scene.choice,
                                                        scene.boundary / Math.max(1, scene.width))
                width: Math.max(1, (zone[2]-zone[0]) * scene.width * 0.76 - 12)
                height: Math.max(1, (zone[3]-zone[1]) * (scene.height * 0.52 + 16) - 16)
                x: scene.width * (0.12 + zone[0] * 0.76) + (scene.clients.length === 2 ? slotIndex * 12 : 6)
                y: scene.height * 0.16 + zone[1] * (scene.height * 0.52 + 16)
                radius: 14
                color: scene.destination === index ? "#375368" : "#e3162232"
                scale: scene.ready && !scene.leaving ? 1 : .965
                Behavior on opacity { NumberAnimation { duration: 125 } }
                Behavior on scale { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
                opacity: scene.leaving ? 0 : scene.dragging === index ? 0.46 : 1
                border.color: scene.destination === index ? "#ffdaac" : scene.selected === index ? "#8BAEC8" : mouse.containsMouse ? "#526F84" : "transparent"
                border.width: 2
                onWidthChanged: {
                    if (index === 0 && width > scene.width * 0.38 - 11 && width < scene.width * 0.76 * 2/3 - 13)
                        scene.intermediateWidths++
                }
                KWin.WindowThumbnail {
                    anchors.fill: parent
                    anchors.margins: 10
                    anchors.topMargin: 34
                    wId: card.modelData ? card.modelData.internalId : ""
                }
                Text {
                    anchors { left: parent.left; leftMargin: 14; right: parent.right; rightMargin: scene.canPromote ? 121 : 12 }
                    height: 34
                    verticalAlignment: Text.AlignVCenter
                    text: card.modelData ? card.modelData.caption : ""
                    textFormat: Text.PlainText
                    color: "#e9edf2"
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
                MouseArea {
                    id: mouse
                    anchors.fill: parent
                    hoverEnabled: true
                    preventStealing: true
                    cursorShape: scene.dragging === card.index ? Qt.ClosedHandCursor :
                                 scene.canArrange ? Qt.OpenHandCursor : Qt.PointingHandCursor
                    property point start
                    onPressed: e => {
                        start = mapToItem(scene, e.x, e.y)
                        scene.selected = card.index
                    }
                    onPositionChanged: e => {
                        if (!pressed || !scene.canArrange) return
                        const pos = mapToItem(scene, e.x, e.y)
                        if (scene.dragging === card.index ||
                            Math.hypot(pos.x-start.x, pos.y-start.y) >= Qt.styleHints.startDragDistance)
                            scene.updateDrag(card.index, pos)
                    }
                    onReleased: e => {
                        if (scene.dragging === card.index) {
                            scene.updateDrag(card.index, mapToItem(scene,e.x,e.y))
                            scene.drop()
                        } else if (containsMouse) scene.accept(card.index)
                    }
                    onCanceled: scene.clearDrag()
                }
                Rectangle {
                    visible: scene.canPromote
                    anchors { right: parent.right; rightMargin: 9; top: parent.top; topMargin: 6 }
                    width: 108; height: 24; radius: 8
                    readonly property bool mainSlot: scene.choice === 2 && card.slotIndex === 0
                    color: mainSlot ? "#a8c9e2" : promoteHover.containsMouse ? "#425f79" : "#2b4056"
                    Text {
                        anchors.centerIn: parent
                        color: parent.mainSlot ? "#151D28" : "#e9edf2"
                        font.pixelSize: 12
                        text: parent.mainSlot ? "Principale" : "Mettre à gauche"
                    }
                    MouseArea {
                        id: promoteHover
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: scene.promote(card.index)
                    }
                }
            }
        }
        Loader {
            active: scene.dragging >= 0 && !!scene.clients[scene.dragging]
            z: 5
            x: scene.pointer.x - width/2
            y: scene.pointer.y - height/2
            sourceComponent: Rectangle {
                width: 174; height: 116; radius: 12
                color: "#ef142235"
                border.color: scene.destination >= 0 ? "#ffdaac" : "#8baec8"
                KWin.WindowThumbnail {
                    anchors.fill: parent
                    anchors.margins: 8
                    wId: scene.clients[scene.dragging]?.internalId ?? ""
                }
            }
        }
        Text {
            anchors { top: parent.top; topMargin: 73; horizontalCenter: parent.horizontalCenter }
            font.pixelSize: 13
            color: scene.warning || scene.destination >= 0 ? "#ffdaac" : "#aec4d6"
            visible: scene.canArrange
            text: scene.warning || (scene.dragging >= 0 ?
                  (scene.destination >= 0 ? "Relâchez pour échanger les deux fenêtres" : "Déposez sur une autre fenêtre") :
                  "Glissez pour échanger   ·   Maj + ← → pour déplacer" + (scene.canPromote ? "   ·   P pour choisir la principale" : ""))
        }
        Text {
            anchors { bottom: parent.bottom; bottomMargin: 156; horizontalCenter: parent.horizontalCenter }
            color: "#d6e5f1"
            font.pixelSize: 13
            visible: scene.clients.length > 0
            font.family: "Inter"
            text: scene.layouts.length === 1 ? "Tab  ·  Fenêtre      Entrée  ·  Activer      Échap  ·  Retour" : "Tab  ·  Fenêtre      ← →  ·  Disposition      Entrée  ·  Appliquer      Échap  ·  Annuler"
        }
        Text {
            anchors.centerIn: parent
            visible: scene.clients.length === 0
            color: "#aec4d6"
            text: "Aucune fenêtre ouverte   ·   Échap pour revenir"
        }
        Row {
            visible: scene.layouts.length > 1
            anchors { bottom: parent.bottom; bottomMargin: 96; horizontalCenter: parent.horizontalCenter }
            spacing: 8
            Repeater {
                model: scene.layouts
                Rectangle {
                    required property int index
                    required property string modelData
                    property bool selected: index === scene.choice
                    width: 184
                    height: 44
                    radius: 12
                    color: selected ? "#8BAEC8" : over.hovered ? "#3d5267" : "#263648"
                    Text {
                        anchors.centerIn: parent
                        text: parent.modelData
                        color: parent.selected ? "#151D28" : "#E9EDF2"
                        font.pixelSize: 15
                    }
                    HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: scene.choice = index }
                }
            }
        }
        Loader {
            anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
            active: !!scene.dock
            sourceComponent: KWin.WindowThumbnail {
                wId: scene.dock?.internalId ?? ""
                width: scene.dock?.width ?? 0
                height: scene.dock?.height ?? 0
                Row {
                    visible: !scene.branded
                    anchors.centerIn: parent
                    spacing: Math.min(6, 200 / Math.max(1, scene.clients.length))
                    Repeater {
                        model: scene.clients.length
                        Item {
                            required property int index
                            width: Math.min(204, (414 - parent.spacing * (scene.clients.length - 1)) / Math.max(1, scene.clients.length))
                            height: 40
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: scene.accept(index) }
                        }
                    }
                }
                Row {
                    visible: scene.branded
                    anchors.centerIn: parent
                    readonly property real barWidth: parent.width - 20
                    readonly property int buttons: DockLayout.countFor(parent.width)
                    Repeater {
                        model: parent.buttons
                        Item {
                            required property int index
                            width: parent.barWidth / parent.buttons
                            height: 60
                            readonly property int target: scene.clients.findIndex(w =>
                                w && w.resourceClass === "sora-sample-" + (index-1))
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                            TapHandler {
                                onTapped: {
                                    if (target >= 0) scene.accept(target)
                                    else scene.dismiss()
                                }
                            }
                        }
                    }
                }
            }
        }
        // TEST_DRIVER
    }
}
