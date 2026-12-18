import QtQuick
import "Layout.js" as Layout
import "DockLayout.js" as DockLayout
import org.kde.kwin as KWin
import org.kde.kwin.private.effects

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
        readonly property QtObject screen: KWin.SceneView.screen
        // Vue par défaut, à la GNOME : les fenêtres de cet écran s'écartent en mosaïque
        // (placement naturel ExpoLayout de KWin). « Disposer » ouvre les dispositions.
        property bool arranging: false
        property real progress: 0
        property bool metaAlone: false
        readonly property var shown: clients.filter(w => w && (!screen || !w.output || w.output === screen))
        property int picked: -1
        NumberAnimation on progress {
            id: opening
            running: false
            to: 1; duration: 260; easing.type: Easing.OutCubic
        }
        NumberAnimation on progress {
            id: closing
            running: false
            to: 0; duration: 220; easing.type: Easing.InOutCubic
            onFinished: effect.visible = false
        }
        function dismiss() {
            if (leaving) return
            announce(false)
            if (!arranging) {
                leaving = true
                opening.stop()
                closing.start()
                return
            }
            if (!branded) {
                effect.visible = false
                return
            }
            leaving = true
            closeDelay.start()
        }
        function activate(window) {
            if (!window || leaving) return
            window.minimized = false
            KWin.Workspace.activeWindow = window
            dismiss()
        }
        KWin.DBusCall {
            id: findApps
            service: "org.sora.Probe"; path: "/Applications"
            dbusInterface: "org.sora.Applications"; method: "find"
        }
        KWin.DBusCall {
            id: tellShell
            service: "org.sora.Probe"; path: "/Overview"
            dbusInterface: "org.sora.Overview"; method: "shown"
        }
        KWin.DBusCall {
            id: tellDock
            service: "org.sora.Probe"; path: "/Overview"
            dbusInterface: "org.sora.Overview"; method: "dock"
        }
        // Le dock n'est ici qu'une image : le clic est rejoué par le vrai dock de cet écran.
        function useDock(index) {
            const g = screen ? screen.geometry : Qt.rect(0, 0, 1, 1)
            tellDock.arguments = [index + " " + Math.round(g.x + g.width / 2) + " " + Math.round(g.y + g.height / 2)]
            tellDock.call()
            dismiss()
        }
        function announce(value) {
            tellShell.arguments = [value]
            tellShell.call()
        }
        function search(text) {
            findApps.arguments = [text]
            findApps.call()
            dismiss()
        }
        Timer {
            id: closeDelay
            interval: 145
            onTriggered: effect.visible = false
        }
        // Zone réservée par les îlots (56 px) ; la surface est plus haute pour les infobulles.
        readonly property int topInset: topStrip ? Math.min(topStrip.height, 56) : 0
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
            opacity: scene.arranging ? (scene.branded && scene.ready && !scene.leaving ? .72 : 0)
                                     : .62 * scene.progress
            Behavior on opacity { NumberAnimation { duration: 180 } }
        }
        Loader {
            anchors.top: parent.top
            active: !!scene.topStrip
            sourceComponent: KWin.WindowThumbnail {
                width: scene.width
                height: scene.topStrip?.height ?? 0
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
            // Plusieurs écrans : chaque vue ne prend que le fond, l'îlot et le dock de son écran.
            const shell = stack.filter(w => w.resourceClass === "sora-probe" && w.skipTaskbar &&
                                            (!screen || !w.output || w.output === screen))
            const top = screen ? screen.geometry.y : 0
            wallpaper = shell.find(w => w.width === width && w.height === height) || null
            topStrip = shell.find(w => w.y === top && w.height < height) || null
            dock = shell.find(w => w.y > top && w.width < width && w.y - top + w.height === height) || null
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
            opening.start()
            announce(true)
        }
        // Effet déchargé ou masqué sans passer par dismiss() (essais, rechargement).
        Component.onDestruction: if (!leaving) announce(false)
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
        Keys.onReleased: event => {
            if ((event.key === Qt.Key_Meta || event.key === Qt.Key_Super_L) && metaAlone) {
                metaAlone = false
                dismiss()
            }
        }
        Keys.onPressed: event => {
            event.accepted = true
            metaAlone = event.key === Qt.Key_Meta || event.key === Qt.Key_Super_L
            if (!arranging) {
                const count = shown.length
                const text = event.text
                if (event.key === Qt.Key_Escape) dismiss()
                else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                    activate(shown[Math.max(0, picked)])
                else if (count && (event.key === Qt.Key_Tab || event.key === Qt.Key_Right || event.key === Qt.Key_Down))
                    picked = (picked + 1) % count
                else if (count && (event.key === Qt.Key_Backtab || event.key === Qt.Key_Left || event.key === Qt.Key_Up))
                    picked = (picked + count - 1) % count
                else if (text.length && text.trim().length &&
                         !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)))
                    search(text)
                else event.accepted = metaAlone
                return
            }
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
            visible: scene.arranging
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
                visible: scene.arranging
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
            visible: scene.arranging && scene.canArrange
            text: scene.warning || (scene.dragging >= 0 ?
                  (scene.destination >= 0 ? "Relâchez pour échanger les deux fenêtres" : "Déposez sur une autre fenêtre") :
                  "Glissez pour échanger   ·   Maj + ← → pour déplacer" + (scene.canPromote ? "   ·   P pour choisir la principale" : ""))
        }
        Text {
            anchors { bottom: parent.bottom; bottomMargin: 156; horizontalCenter: parent.horizontalCenter }
            color: "#d6e5f1"
            font.pixelSize: 13
            visible: scene.arranging && scene.clients.length > 0
            font.family: "Inter"
            text: scene.layouts.length === 1 ? "Tab  ·  Fenêtre      Entrée  ·  Activer      Échap  ·  Retour" : "Tab  ·  Fenêtre      ← →  ·  Disposition      Entrée  ·  Appliquer      Échap  ·  Annuler"
        }
        Text {
            anchors.centerIn: parent
            visible: scene.shown.length === 0
            color: "#aec4d6"
            text: "Aucune fenêtre ouverte   ·   Échap pour revenir"
        }
        Row {
            visible: scene.arranging && scene.layouts.length > 1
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
        Item {
            id: spread
            anchors.fill: parent
            visible: !scene.arranging
            MouseArea {
                anchors.fill: parent
                onClicked: scene.dismiss()
            }
            Rectangle {
                id: searchPill
                width: 360; height: 40; radius: 20
                anchors.horizontalCenter: parent.horizontalCenter
                y: scene.topInset + 20 - 12 * (1 - scene.progress)
                opacity: scene.progress
                color: searchHover.containsMouse ? "#2b3d52" : "#e01a2838"
                border.color: "#3a4f66"
                Text {
                    anchors.centerIn: parent
                    text: "Tapez pour rechercher une application"
                    color: "#aec4d6"
                    font.family: "Inter"; font.pixelSize: 14
                }
                MouseArea {
                    id: searchHover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.IBeamCursor
                    onClicked: scene.search("")
                }
            }
            ExpoLayout {
                id: expo
                x: 48
                y: scene.topInset + 84
                width: parent.width - 96
                height: Math.max(1, parent.height - y - scene.bottomInset - 28)
                placementMode: width >= height ? ExpoLayout.Rows : ExpoLayout.Columns
                Repeater {
                    model: scene.shown
                    ExpoCell {
                        id: cell
                        required property var modelData
                        required property int index
                        layout: expo
                        naturalX: modelData.x - (scene.screen ? scene.screen.geometry.x : 0)
                        naturalY: modelData.y - (scene.screen ? scene.screen.geometry.y : 0)
                        naturalWidth: modelData.width
                        naturalHeight: modelData.height
                        persistentKey: String(modelData.internalId)
                        bottomMargin: 34
                        partialActivationFactor: scene.progress
                        readonly property bool lit: over.containsMouse || scene.picked === index
                        contentItem: Item {
                            parent: spread
                            z: cell.modelData.stackingOrder
                            opacity: cell.modelData.minimized ? scene.progress : 1
                            KWin.WindowThumbnail {
                                anchors.fill: parent
                                wId: cell.modelData.internalId
                            }
                            Rectangle {
                                anchors.fill: parent
                                anchors.margins: -5
                                radius: 12
                                color: "transparent"
                                border.width: 3
                                border.color: "#8BAEC8"
                                opacity: cell.lit ? scene.progress : 0
                                Behavior on opacity { NumberAnimation { duration: 120 } }
                            }
                            MouseArea {
                                id: over
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: scene.activate(cell.modelData)
                            }
                            Rectangle {
                                anchors { horizontalCenter: parent.horizontalCenter; top: parent.bottom; topMargin: 10 }
                                width: Math.min(caption.implicitWidth + 24, parent.width + 40)
                                height: 26; radius: 13
                                color: "#e01a2838"
                                opacity: scene.progress
                                Text {
                                    id: caption
                                    anchors.centerIn: parent
                                    width: Math.min(implicitWidth, parent.width - 24)
                                    text: cell.modelData.caption
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    color: "#E9EDF2"
                                    font.family: "Inter"; font.pixelSize: 13
                                }
                            }
                            Rectangle {
                                visible: cell.lit && cell.modelData.closeable && scene.progress > .9
                                anchors { right: parent.right; top: parent.top; margins: -12 }
                                width: 28; height: 28; radius: 14
                                color: closeOver.containsMouse ? "#c95d63" : "#2b3d52"
                                border.color: "#3a4f66"
                                Text {
                                    anchors.centerIn: parent
                                    text: "×"; color: "#E9EDF2"
                                    font.pixelSize: 18
                                }
                                MouseArea {
                                    id: closeOver
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    onClicked: cell.modelData.closeWindow()
                                }
                            }
                        }
                    }
                }
            }
            Rectangle {
                visible: scene.canArrange && scene.shown.length === scene.clients.length
                anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: scene.bottomInset + 4 }
                width: arrangeText.implicitWidth + 28; height: 28; radius: 14
                opacity: scene.progress
                color: arrangeOver.containsMouse ? "#3d5267" : "#263648"
                Text {
                    id: arrangeText
                    anchors.centerIn: parent
                    text: "Disposer les fenêtres"
                    color: "#E9EDF2"; font.family: "Inter"; font.pixelSize: 13
                }
                MouseArea {
                    id: arrangeOver
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: scene.arranging = true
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
                                    else scene.useDock(index)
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
