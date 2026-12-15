import QtQuick
import QtQuick.Controls.Basic as C

Rectangle {
    id: root
    required property var browser
    property bool currentPane: true
    onCurrentPaneChanged: if (!currentPane) {
        editing = false
        search.focus = false
    }
    property bool searching: false
    property alias query: search.text
    readonly property var entries: query.length ? browser.items.filter(item =>
        item.name.toLocaleLowerCase().includes(query.toLocaleLowerCase())) : browser.items
    readonly property bool modalOpen: dialog.visible || menu.visible || details.visible || transfer.visible
    readonly property string title: browser.path === browser.home ? "Accueil" : browser.path.split("/").pop() || "/"
    property string lastPath: ""
    onQueryChanged: { selected = []; origin = -1 }
    function find() {
        editing = false
        searching = true
        search.forceActiveFocus()
        search.selectAll()
    }
    function clearSearch() {
        query = ""
        searching = false
    }
    Shortcut { enabled: root.currentPane && !root.modalOpen; sequence: "Ctrl+F"; onActivated: root.find() }
    radius: 12
    color: "#202e40"
    readonly property bool inHome: browser.path === browser.home || browser.path.startsWith(browser.home + "/")
    readonly property string trail: inHome ? browser.path.slice(browser.home.length) : browser.path
    property int zoom: 52
    property bool editing: false
    readonly property int side: width < 480 ? 0 : 178
    function edit() {
        if (browser.busy) return
        editing = true
        input.text = browser.path
        input.forceActiveFocus()
        input.selectAll()
    }
    function crumbPath(index) {
        const prefix = inHome ? browser.home : ""
        return prefix + trail.split("/").slice(0, index + 1).join("/") || "/"
    }
    property real remainder: 0
    function wheelZoom(angle, pixels) {
        remainder += angle || pixels * 3
        const steps = Math.trunc(remainder / 120)
        remainder -= steps * 120
        resizeIcons(steps)
    }
    function resizeIcons(steps) {
        zoom = Math.max(28, Math.min(108, zoom + steps * 8))
    }
    property bool listMode: false
    readonly property int iconSize: listMode ? Math.round(zoom * .5) : zoom
    property var selected: []
    property int origin: -1
    readonly property bool available: currentPane && !search.activeFocus && !editing && !modalOpen && !browser.busy
    palette.window: "#243649"
    palette.windowText: "#edf5ff"
    palette.text: "#edf5ff"
    palette.buttonText: "#edf5ff"
    palette.button: "#395571"
    palette.base: "#152336"
    palette.highlight: "#416990"
    function select(index, modifiers) {
        const target = root.entries[index].target
        if ((modifiers & Qt.ShiftModifier) && origin >= 0) {
            selected = root.entries.slice(Math.min(origin,index), Math.max(origin,index)+1).map(item => item.target)
        } else {
            origin = index
            if (modifiers & Qt.ControlModifier)
                selected = selected.includes(target) ? selected.filter(t => t !== target) : selected.concat(target)
            else selected = [target]
        }
    }
    readonly property var favorites: browser.favorites.paths
    readonly property var chosen: selected.length === 1 ? entries.find(item => item.target === selected[0]) : null
    function bookmark(path) {
        if (!browser.favorites.toggle(path)) {
            dialog.action = "error"
            dialog.reason = "Impossible de modifier ce favori."
            dialog.open()
        }
    }
    function inspect(preview) {
        if (!chosen) return
        details.preview = preview
        details.target = chosen.target
        details.info = {}
        details.open()
        browser.inspect(chosen.target, preview)
    }
    HakoDetails { id: details }
    Shortcut {
        enabled: details.visible || (root.available && !!root.chosen)
        sequence: "Space"
        onActivated: details.visible ? details.close() : root.inspect(true)
    }
    Shortcut { enabled: root.available; sequence: "Alt+Return"; onActivated: root.inspect(false) }
    Shortcut { enabled: root.available; sequence: "Ctrl+D"; onActivated: root.bookmark(browser.path) }

    Rectangle {
        id: ghost
        property var paths: []
        property string sourcePath
        visible: Drag.active
        Drag.source: ghost
        width: 120; height: 32; color: "#426689"; radius: 9; z: 50
        Drag.keys: ["sora-hako"]
        Drag.hotSpot: Qt.point(0,0)
        Drag.supportedActions: Qt.CopyAction | Qt.MoveAction
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: parent.paths.length + (parent.paths.length > 1 ? " éléments" : " élément")
        }
        function offer(destination) {
            transfer.destination = destination
            transfer.paths = paths.slice()
            transfer.popup()
        }
    }
    component HakoMenu: C.Menu {
        width: 286; padding: 6; margins: 6
        background: Rectangle {
            radius: 14; color: "#18293c"; border.color: "#516982"
        }
    }
    component Option: C.MenuItem {
        id: option
        property string keyHint: ""
        property bool caution: false
        enabled: visible
        height: visible ? 33 : 0
        implicitHeight: visible ? 33 : 0
        leftPadding: 11; rightPadding: 10; spacing: 11
        font.family: "Inter"; font.pixelSize: 13
        palette.windowText: caution ? "#ffb1a6" : "#eef5ff"
        property string glyph: ""
        icon.source: glyph ? "symbols/" + glyph + ".png" : ""
        icon.width: 16; icon.height: 16
        icon.color: caution ? "#ffb1a6" : "#a8ceee"
        background: Rectangle {
            radius: 8
            color: option.highlighted ? (option.caution ? "#653e48" : "#345574") : "transparent"
            Text {
                anchors.right: parent.right; anchors.rightMargin: 11; anchors.verticalCenter: parent.verticalCenter
                text: option.keyHint; font.pixelSize: 11; color: "#b4c6da"
            }
        }
    }
    component Rule: C.MenuSeparator {
        padding: 0; height: visible ? 9 : 0; implicitHeight: visible ? 9 : 0
        contentItem: Item {
            Rectangle { anchors.centerIn: parent; height: 1; width: parent.width - 18; color: "#354b61" }
        }
    }
    HakoMenu {
        id: transfer
        property var paths: []
        property string destination
        Option { text: "Copier ici"; glyph: "edit-copy-symbolic"; onTriggered: browser.act("dropCopy", transfer.paths, transfer.destination) }
        Option { text: "Déplacer ici"; glyph: "go-next-symbolic"; onTriggered: browser.act("dropMove", transfer.paths, transfer.destination) }
        Rule {}
        Option { text: "Annuler"; keyHint: "Échap"; glyph: "window-close-symbolic" }
    }
    component Destination: DropArea {
        required property string folder
        anchors.fill: parent
        keys: ["sora-hako"]
        enabled: !!folder && !browser.busy
        onEntered: drag => {
            drag.accepted = !!drag.source && drag.source.sourcePath !== folder && !drag.source.paths.includes(folder)
        }
        onDropped: drop => {
            if (drop.source) {
                drop.source.offer(folder)
                drop.acceptProposedAction()
            }
        }
        Rectangle {
            anchors.fill: parent; radius: 8
            color: "#223c9fff"; border.color: "#87c9ff"; border.width: 2
            visible: parent.containsDrag
        }
    }
    function run(action) {
        if (action === "open" && selected.length === 1) browser.activate(selected[0])
        else if (action === "mkdir" || action === "rename" || action === "trash") {
            if (action === "rename" && selected.length !== 1) return
            dialog.action = action
            dialog.targets = selected.slice()
            field.text = action === "rename" ? selected[0].split("/").pop() : "Nouveau dossier"
            dialog.open()
        } else browser.act(action, selected, "")
    }
    Connections {
        target: browser
        function onChanged() {
            if (!browser.busy) {
                if (root.lastPath !== browser.path) {
                    root.lastPath = browser.path
                    root.clearSearch()
                    root.editing = false
                    grid.positionViewAtBeginning()
                }
                const paths = new Set(root.entries.map(item => item.target))
                root.selected = root.selected.filter(p => paths.has(p))
                root.origin = -1
            }
        }
        function onInspected(info) {
            if (details.visible && info.path === details.target) details.info = info
        }
        function onFailed(reason) {
            dialog.action = "error"
            dialog.reason = reason
            dialog.open()
        }
    }
    HakoMenu {
        id: menu
        readonly property bool empty: !root.selected.length
        readonly property bool single: !!root.chosen
        Option { visible: menu.single; text: "Ouvrir"; keyHint: "Entrée"; glyph: "document-open-symbolic"; onTriggered: root.run("open") }
        Option { visible: menu.single; text: "Aperçu"; keyHint: "Espace"; glyph: "document-print-preview-symbolic"; onTriggered: root.inspect(true) }
        Option {
            text: "Définir comme fond d’écran"; glyph: "preferences-desktop-wallpaper-symbolic"
            visible: menu.single && !!root.chosen.preview.toString()
            onTriggered: browser.wallpaper(root.chosen.target)
        }
        Option {
            readonly property string folder: root.chosen && root.chosen.folder ? root.chosen.target : browser.path
            visible: menu.empty || !!(root.chosen && root.chosen.folder)
            text: root.favorites.includes(folder) ? "Retirer des favoris" : "Ajouter aux favoris"
            glyph: "bookmark-new-symbolic"; keyHint: menu.empty ? "Ctrl+D" : ""
            onTriggered: root.bookmark(folder)
        }
        Rule { visible: menu.single || menu.empty }
        Option { visible: !menu.empty; text: "Copier"; keyHint: "Ctrl+C"; glyph: "edit-copy-symbolic"; onTriggered: root.run("copy") }
        Option { visible: !menu.empty; text: "Couper"; keyHint: "Ctrl+X"; glyph: "edit-cut-symbolic"; onTriggered: root.run("cut") }
        Option { visible: menu.empty; text: "Coller"; keyHint: "Ctrl+V"; glyph: "edit-paste-symbolic"; onTriggered: root.run("paste") }
        Option { visible: menu.empty; text: "Nouveau dossier"; keyHint: "Ctrl+Maj+N"; glyph: "folder-new-symbolic"; onTriggered: root.run("mkdir") }
        Option { visible: menu.empty; text: "Actualiser"; keyHint: "F5"; glyph: "view-refresh-symbolic"; onTriggered: browser.refresh() }
        Option { visible: menu.single; text: "Renommer"; keyHint: "F2"; glyph: "document-edit-symbolic"; onTriggered: root.run("rename") }
        Rule { visible: !menu.empty }
        Option { visible: menu.single; text: "Propriétés"; keyHint: "Alt+Entrée"; glyph: "document-properties-symbolic"; onTriggered: root.inspect(false) }
        Option { visible: !menu.empty; text: "Mettre à la corbeille"; keyHint: "Suppr"; caution: true; glyph: "user-trash-symbolic"; onTriggered: root.run("trash") }
    }
    C.Dialog {
        id: dialog
        property string action
        property string reason
        property var targets: []
        readonly property bool naming: action === "rename" || action === "mkdir"
        anchors.centerIn: parent
        width: Math.min(380, root.width - 16)
        modal: true; focus: true
        title: action === "error" ? "Opération interrompue" : action === "rename" ? "Renommer"
               : action === "trash" ? "Mettre à la corbeille ?" : "Créer un dossier"
        standardButtons: action === "error" ? C.Dialog.Ok : C.Dialog.Ok | C.Dialog.Cancel
        contentItem: Column {
            C.TextField {
                id: field
                width: parent.width; visible: dialog.naming
                onAccepted: dialog.accept()
            }
            Text {
                visible: !dialog.naming; width: parent.width; wrapMode: Text.Wrap
                color: "#edf5ff"; textFormat: Text.PlainText
                text: dialog.action === "error" ? dialog.reason : dialog.targets.length === 1 ?
                      dialog.targets[0].split("/").pop() : dialog.targets.length + " éléments"
            }
        }
        onOpened: if (naming) { field.forceActiveFocus(); field.selectAll() }
        onAccepted: if (action !== "error") browser.act(action, targets, field.text)
    }
    Shortcut { enabled: root.available; sequence: "Ctrl+L"; onActivated: root.edit() }
    Shortcut { enabled: root.available; sequence: "Alt+Left"; onActivated: browser.move(-1) }
    Shortcut { enabled: root.available; sequence: "Alt+Right"; onActivated: browser.move(1) }
    Shortcut { enabled: root.available; sequence: "Alt+Up"; onActivated: browser.open("..") }
    Shortcut { enabled: root.available; sequence: "F5"; onActivated: browser.refresh() }

    Shortcut { enabled: root.available; sequence: "Ctrl+A"; onActivated: root.selected = root.entries.map(item => item.target) }
    Shortcut { enabled: root.available; sequence: "Ctrl+C"; onActivated: root.run("copy") }
    Shortcut { enabled: root.available; sequence: "Ctrl+X"; onActivated: root.run("cut") }
    Shortcut { enabled: root.available; sequence: "Ctrl+V"; onActivated: root.run("paste") }
    Shortcut { enabled: root.available; sequence: "Ctrl+Shift+N"; onActivated: root.run("mkdir") }
    Shortcut { enabled: root.available; sequence: "F2"; onActivated: root.run("rename") }
    Shortcut { enabled: root.available; sequence: "Return"; onActivated: root.run("open") }
    Shortcut { enabled: root.available && root.selected.length > 0; sequence: "Delete"; onActivated: root.run("trash") }
    Shortcut { enabled: root.available; sequence: "Escape"; onActivated: root.searching ? root.clearSearch() : root.selected = [] }
    component Label: Text {
        color: "#e6eef7"
        font.family: "Inter"
        font.pixelSize: 13
        textFormat: Text.PlainText
        elide: Text.ElideRight
        anchors.verticalCenter: parent.verticalCenter
    }
    component Button: Rectangle {
        property string symbol
        signal clicked()
        width: 31; height: 30; radius: 7
        color: hover.hovered ? "#3c5470" : "transparent"
        opacity: enabled ? 1 : .35
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: parent.symbol; font.pixelSize: 19 }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: parent.clicked() }
    }
    Row {
        x: 10; y: 8; spacing: 3
        Button { symbol: "←"; enabled: browser.back && !browser.busy; onClicked: browser.move(-1) }
        Button { symbol: "→"; enabled: browser.forward && !browser.busy; onClicked: browser.move(1) }
        Button { symbol: "↑"; enabled: browser.path !== "/" && !browser.busy; onClicked: browser.open("..") }
    }
    Rectangle {
        x: 120; y: 8; width: parent.width - x - 80; height: 30; radius: 8
        color: "#152336"; border.color: root.editing ? "#80c6f5" : "#374b62"
        MouseArea { anchors.fill: parent; onClicked: root.edit() }
        Flickable {
            visible: !root.editing
            x: 6; width: parent.width - 44; height: 30
            clip: true; contentWidth: crumbs.width
            function showEnd() { contentX = Math.max(0, contentWidth - width) }
            onContentWidthChanged: showEnd()
            onWidthChanged: showEnd()
            Row {
                id: crumbs
                Repeater {
                    model: root.trail === "/" ? [""] : root.trail.split("/")
                    Rectangle {
                        required property int index
                        required property string modelData
                        width: crumb.width + 16; height: 30; radius: 6
                        color: over.hovered ? "#304c69" : "transparent"
                        Label {
                            id: crumb; x: 8
                            text: parent.index ? "›   " + parent.modelData : root.inHome ? "Accueil" : "/"
                            color: "#bdddfa"
                        }
                        HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                        TapHandler {
                            onTapped: browser.open(root.crumbPath(parent.index))
                        }
                    }
                }
            }
        }
        Button { anchors.right: parent.right; symbol: "✎"; onClicked: root.edit() }
        TextInput {
            id: input
            visible: root.editing
            x: 10; width: parent.width - 48; clip: true
            anchors.verticalCenter: parent.verticalCenter
            color: "#eef6ff"; font.pixelSize: 14; selectByMouse: true
            onActiveFocusChanged: if (!activeFocus) root.editing = false
            Keys.onEscapePressed: root.editing = false
            onAccepted: { root.editing = false; browser.open(text) }
        }
    }
    Row {
        x: parent.width - 74; y: 8
        Button { symbol: "+"; enabled: !browser.busy; onClicked: root.run("mkdir") }
        Button { symbol: root.listMode ? "⊞" : "☰"; onClicked: root.listMode = !root.listMode }
    }
    Rectangle {
        id: searchRow
        x: 10; y: 46; width: root.width - 20; height: root.searching ? 36 : 0
        visible: root.searching
        radius: 8; color: "#152336"; border.color: "#5985ac"
        TextInput {
            id: search
            x: 10; width: parent.width - 52; clip: true; selectByMouse: true
            anchors.verticalCenter: parent.verticalCenter; color: "#edf5ff"; font.pixelSize: 13
            Keys.onEscapePressed: root.clearSearch()
            onAccepted: {
                focus = false
                if (root.entries.length === 1) root.selected = [root.entries[0].target]
            }
        }
        Label { x: 10; visible: !search.text; text: "Rechercher dans ce dossier"; color: "#91a8c2" }
        Button { symbol: "×"; anchors.right: parent.right; onClicked: root.clearSearch() }
    }
    ListView {
        x: 8; y: searchRow.y + searchRow.height; width: Math.max(0, root.side - 16); height: parent.height - y - 6
        visible: root.side > 0; clip: true
        model: {
            const places = browser.places.slice()
            const pinned = root.favorites.map(path => ({
                label: path.split("/").pop() || "/", target: path, icon: "folder", pinned: true
            }))
            places.splice(2, 0, ...pinned)
            return places.filter(item => item.pinned || !root.favorites.includes(item.target))
        }
        delegate: Rectangle {
            required property var modelData
            readonly property bool heading: !modelData.icon
            width: ListView.view.width; height: heading ? 30 : 31; radius: 7
            enabled: !!modelData.target && !browser.busy
            color: modelData.target && modelData.target === browser.path ? "#375572"
                   : over.hovered && enabled ? "#30445b" : "transparent"
            Image {
                visible: !parent.heading
                x: 9; anchors.verticalCenter: parent.verticalCenter
                source: visible ? "image://places/" + parent.modelData.icon : ""
                sourceSize.width: 20; sourceSize.height: 20
            }
            Label {
                x: parent.heading ? 9 : 36; width: parent.width - x - (parent.modelData.pinned ? 27 : 3)
                text: parent.modelData.label
                font.pixelSize: parent.heading ? 11 : 12
                font.bold: parent.heading
                color: parent.enabled ? "#e6eef7" : "#a6bdd5"
            }
            HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
            MouseArea {
                width: parent.width - (parent.modelData.pinned ? 27 : 0); height: parent.height
                onClicked: browser.open(parent.modelData.target)
            }
            Button {
                visible: !!parent.modelData.pinned; anchors.right: parent.right; width: 26
                symbol: "×"; onClicked: root.bookmark(parent.modelData.target)
            }
            Destination { folder: parent.modelData.target }
        }
    }
    Rectangle {
        x: root.side; y: searchRow.y + searchRow.height; width: parent.width - x; height: parent.height - y
        radius: 10; color: "#25374b"
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: mouse => {
                root.selected = []
                if (mouse.button === Qt.RightButton) menu.popup()
            }
        }
        Destination { folder: browser.path }
        GridView {
            id: grid
            anchors.fill: parent; anchors.margins: 10; anchors.bottomMargin: 38
            clip: true
            cellWidth: root.listMode ? width : width / Math.max(1, Math.floor(width / (root.zoom + 62)))
            cellHeight: root.listMode ? root.iconSize + 14 : root.zoom + 50
            model: root.entries
            WheelHandler {
                target: null
                acceptedModifiers: Qt.ControlModifier
                onWheel: event => {
                    event.accepted = true
                    root.wheelZoom(event.angleDelta.y, event.pixelDelta.y)
                }
            }
            delegate: Rectangle {
                required property var modelData
                width: grid.cellWidth; height: grid.cellHeight; radius: 8
                required property int index
                color: root.selected.includes(modelData.target) ? "#406487" : hit.containsMouse ? "#344d66" : "transparent"
                Item {
                    width: root.iconSize; height: width; y: root.listMode ? 7 : 9; x: root.listMode ? 9 : (parent.width-width)/2
                    visible: modelData.folder
                    Rectangle {
                        y: parent.height * .12; width: parent.width * .49; height: parent.height * .38
                        radius: width * .16; color: "#78bced"
                    }
                    Rectangle {
                        y: parent.height * .23; width: parent.width; height: parent.height * .65
                        radius: width * .09; color: "#78bced"
                    }
                    Rectangle {
                        y: parent.height * .32; width: parent.width; height: parent.height * .58
                        radius: width * .09
                        gradient: Gradient {
                            GradientStop { position: 0; color: "#a2dafb" }
                            GradientStop { position: 1; color: "#599ad9" }
                        }
                    }
                }
                Image {
                    id: thumb
                    visible: !modelData.folder
                    width: root.iconSize; height: width
                    fillMode: Image.PreserveAspectFit
                    autoTransform: true
                    asynchronous: !!modelData.preview.toString()
                    cache: false
                    y: root.listMode ? 7 : 9; x: root.listMode ? 9 : (parent.width-width)/2
                    source: !visible ? "" : modelData.preview.toString() || "image://places/text-x-generic"
                    onStatusChanged: if (status === Image.Error && asynchronous) source = "image://places/text-x-generic"
                    sourceSize.width: root.iconSize; sourceSize.height: root.iconSize
                }
                Label {
                    anchors.verticalCenterOffset: root.listMode ? 0 : root.zoom / 2 + 10
                    x: root.listMode ? root.iconSize + 22 : 4
                    width: parent.width - x - (root.listMode ? 110 : 4)
                    horizontalAlignment: root.listMode ? Text.AlignLeft : Text.AlignHCenter
                    text: modelData.name; font.pixelSize: 12
                }
                Label {
                    visible: root.listMode; x: parent.width - 105; width: 94
                    horizontalAlignment: Text.AlignRight; font.pixelSize: 12
                    text: modelData.size; color: "#abc2d9"
                }
                Destination { folder: modelData.folder ? modelData.target : "" }
                DragHandler {
                    id: dragging
                    target: null
                    enabled: !browser.busy
                    acceptedButtons: Qt.LeftButton
                    function positionGhost() {
                        const point = root.mapFromItem(null, centroid.scenePosition.x, centroid.scenePosition.y)
                        ghost.x = point.x
                        ghost.y = point.y
                    }
                    onCentroidChanged: if (active) positionGhost()
                    onActiveChanged: {
                        if (active) {
                            if (!root.selected.includes(modelData.target)) root.select(index, 0)
                            ghost.paths = root.selected.slice()
                            ghost.sourcePath = browser.path
                            positionGhost()
                            ghost.Drag.active = true
                        } else if (ghost.Drag.active) ghost.Drag.drop()
                    }
                }
                MouseArea {
                    id: hit; anchors.fill: parent; hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: mouse => {
                        search.focus = false
                        root.editing = false
                        if (mouse.button === Qt.RightButton) {
                            if (!root.selected.includes(modelData.target)) root.select(index, 0)
                            menu.popup()
                        } else root.select(index, mouse.modifiers)
                    }
                    onDoubleClicked: mouse => {
                        if (mouse.button === Qt.LeftButton && !mouse.modifiers) browser.activate(modelData.target)
                    }
                }
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !grid.count && !browser.busy && !browser.message
                text: root.query ? "Aucun résultat" : "Dossier vide"; color: "#afc3d9"
            }
        }
        Rectangle {
            anchors.bottom: parent.bottom; width: parent.width; height: 34
            radius: 10; color: "#213247"
            Label {
                x: 13; width: parent.width - 129; font.pixelSize: 12
                color: browser.message ? "#ffb5ab" : "#bdd1e4"
                text: browser.message || (browser.busy ? "Chargement…" :
                      (root.selected.length ? root.selected.length + " / " : "") + grid.count + (grid.count > 1 ? " éléments" : " élément") + "    ·    " + browser.space)
            }
            Row {
                anchors.right: parent.right; anchors.rightMargin: 6; y: 2
                Button { symbol: "−"; enabled: root.zoom > 28; onClicked: root.resizeIcons(-1) }
                Item { width: 46; height: 30
                    Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: root.iconSize + " px"; font.pixelSize: 12 }
                }
                Button { symbol: "+"; enabled: root.zoom < 108; onClicked: root.resizeIcons(1) }
            }
        }
    }
}
