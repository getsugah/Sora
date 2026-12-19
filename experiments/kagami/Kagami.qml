// Kagami 鏡 — visionneuse de photos de Sora.
// Deux vues : la grille du dossier (amorce de la future photothèque) et la visionneuse.
// Contexte C++ : photos (Photos::PhotoModel), kagami (actions), startPath, testFlags.
import QtQuick
import QtQuick.Window
import Sora.UI

Rectangle {
    id: root
    color: Theme.window
    focus: true

    property bool viewing: false
    property int current: -1
    property string currentPath: ""
    property int revision: 0                 // rotation : nouvelle lecture de l'image
    property bool infoShown: false
    property bool slideshow: false
    readonly property bool fullscreen: Window.window ? Window.window.visibility === Window.FullScreen : false
    readonly property var stageColor: Theme.dark ? "#16191f" : "#eceff4"  // fixe : fond de scène des photos

    readonly property string windowTitle: (viewing && currentPath ? currentPath.split("/").pop() + " — " : "") + "Kagami"
    onWindowTitleChanged: if (Window.window) Window.window.title = windowTitle
    Window.onWindowChanged: if (Window.window) Window.window.title = windowTitle

    function select(i) {
        if (photos.count === 0) { current = -1; currentPath = ""; viewing = false; return }
        current = Math.max(0, Math.min(i, photos.count - 1))
        currentPath = photos.path(current)
        stage.fit()
        grid.currentIndex = current
        strip.currentIndex = current
    }
    function open(i) { select(i); viewing = true; root.forceActiveFocus() }
    function leave() {
        if (fullscreen) { Window.window.showNormal(); return }
        if (slideshow) { slideshow = false; return }
        viewing = false
        infoShown = false
        grid.positionViewAtIndex(current, GridView.Contain)
    }
    function step(delta) { if (photos.count > 0) select((current + delta + photos.count) % photos.count) }
    function toggleFullscreen() {
        if (fullscreen) Window.window.showNormal(); else Window.window.showFullScreen()
    }
    function rotate(clockwise) {
        const error = kagami.rotate(currentPath, clockwise)
        if (error) toast.show(error, false)
        else { revision++; stage.fit() }
    }
    function trash() {
        if (!currentPath) return
        const original = currentPath, index = current
        const trashed = kagami.trash(original)
        if (!trashed) { toast.show("Impossible de placer l'image dans la corbeille.", false); return }
        toast.show("Image placée dans la corbeille.", true, () => {
            if (kagami.untrash(trashed, original)) open(photos.indexOf(original))
        })
        if (photos.count === 0) { viewing = false; current = -1; currentPath = ""; return }
        select(Math.min(index, photos.count - 1))
    }

    Connections {
        target: photos
        // Dossier modifié ailleurs : on reste sur la même image si elle existe encore.
        function onChangedOnDisk() {
            const i = photos.indexOf(root.currentPath)
            if (i >= 0) { root.current = i; grid.currentIndex = i; strip.currentIndex = i }
            else if (root.viewing) root.select(root.current)
        }
        function onSortChanged() { const i = photos.indexOf(root.currentPath); if (i >= 0) root.select(i) }
    }

    Component.onCompleted: {
        if (startPath && photos.indexOf(startPath) >= 0) open(photos.indexOf(startPath))
        else if (photos.count > 0) select(0)
        // Contrôles hors écran.
        if (testFlags.indexOf("info") >= 0) infoShown = true
        if (testFlags.indexOf("menu") >= 0) menuTimer.start()
        if (testFlags.indexOf("zoom") >= 0) Qt.callLater(() => stage.zoomTo(1, stage.width / 2, stage.height / 2))
        if (testFlags.indexOf("toast") >= 0) toast.show("Image placée dans la corbeille.", true, () => {})
    }

    Timer { id: menuTimer; interval: 300; onTriggered: menu.openAt(moreButton) }

    Keys.onPressed: (e) => {
        const ctrl = e.modifiers & Qt.ControlModifier, shift = e.modifiers & Qt.ShiftModifier
        if (menu.visible) { if (e.key === Qt.Key_Escape) menu.visible = false; e.accepted = true; return }
        if (viewing) {
            switch (e.key) {
            case Qt.Key_Left: case Qt.Key_PageUp: case Qt.Key_Backspace: step(-1); break
            case Qt.Key_Right: case Qt.Key_PageDown: case Qt.Key_Space: step(1); break
            case Qt.Key_Home: select(0); break
            case Qt.Key_End: select(photos.count - 1); break
            case Qt.Key_Escape: leave(); break
            case Qt.Key_Delete: trash(); break
            case Qt.Key_I: infoShown = !infoShown; break
            case Qt.Key_R: rotate(!shift); break
            case Qt.Key_F: case Qt.Key_F11: toggleFullscreen(); break
            case Qt.Key_F5: slideshow = !slideshow; if (slideshow && !fullscreen) Window.window.showFullScreen(); break
            case Qt.Key_Plus: case Qt.Key_Equal: stage.zoomBy(1.25); break
            case Qt.Key_Minus: stage.zoomBy(0.8); break
            case Qt.Key_0: stage.fit(); break
            case Qt.Key_1: stage.zoomTo(1, stage.width / 2, stage.height / 2); break
            case Qt.Key_C: if (ctrl) kagami.copy(currentPath); else return; break
            default: return
            }
            e.accepted = true
            return
        }
        const columns = Math.max(1, Math.floor(grid.width / grid.cellWidth))
        switch (e.key) {
        case Qt.Key_Left: select(current - 1); break
        case Qt.Key_Right: select(current + 1); break
        case Qt.Key_Up: select(current - columns); break
        case Qt.Key_Down: select(current + columns); break
        case Qt.Key_Home: select(0); break
        case Qt.Key_End: select(photos.count - 1); break
        case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Space: if (current >= 0) open(current); break
        default: return
        }
        grid.positionViewAtIndex(current, GridView.Contain)
        e.accepted = true
    }

    // ── En-tête ─────────────────────────────────────────────────────────────
    Rectangle {
        id: header
        visible: !root.fullscreen
        width: parent.width; height: visible ? Theme.headerHeight : 0
        color: Theme.window
        z: 2
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
        Row {
            anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            IconButton { visible: root.viewing; icon: "back"; name: "Retour à la grille (Échap)"; anchors.verticalCenter: parent.verticalCenter; onClicked: root.leave() }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                leftPadding: root.viewing ? 0 : 6
                Label {
                    text: root.viewing ? root.currentPath.split("/").pop() : kagami.folderName(photos.folder)
                    font.pixelSize: Theme.fontTitle; font.weight: Font.DemiBold
                    width: Math.min(implicitWidth, header.width - 420); elide: Text.ElideMiddle
                }
                Label {
                    text: root.viewing ? (root.current + 1) + " sur " + photos.count
                                       : photos.count === 0 ? "" : photos.count === 1 ? "1 image" : photos.count + " images"
                    font.pixelSize: Theme.fontSmall; color: Theme.textSecondary
                    visible: text.length > 0
                }
            }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            Segmented {
                visible: !root.viewing && photos.count > 1
                anchors.verticalCenter: parent.verticalCenter
                name: "Tri"
                options: ["Nom", "Date"]
                segmentWidth: 52
                currentIndex: photos.sort === "date" ? 1 : 0
                onActivated: (i) => photos.sort = i === 1 ? "date" : "name"
            }
            Item { width: 8; height: 1; visible: !root.viewing }
            IconButton { visible: root.viewing; icon: "rotate-left"; name: "Tourner à gauche (Maj+R)"; onClicked: root.rotate(false) }
            IconButton { visible: root.viewing; icon: "rotate-right"; name: "Tourner à droite (R)"; onClicked: root.rotate(true) }
            IconButton { visible: root.viewing; icon: "info"; name: "Informations (I)"; onClicked: root.infoShown = !root.infoShown
                         color: root.infoShown ? Theme.control : "transparent" }
            IconButton { visible: root.viewing; icon: "trash"; name: "Mettre à la corbeille (Suppr)"; destructive: true; onClicked: root.trash() }
            IconButton { id: moreButton; visible: root.viewing; icon: "more"; name: "Plus"; onClicked: menu.openAt(moreButton) }
        }
    }

    // ── Grille du dossier ───────────────────────────────────────────────────
    GridView {
        id: grid
        visible: !root.viewing
        anchors { top: header.bottom; left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        clip: true
        readonly property int columns: Math.max(1, Math.floor(width / 190))
        cellWidth: Math.floor(width / columns)
        cellHeight: cellWidth + 22
        model: photos
        currentIndex: root.current
        boundsBehavior: Flickable.StopAtBounds
        delegate: Item {
            id: cell
            required property int index
            required property string path
            required property string name
            required property int revision
            width: grid.cellWidth; height: grid.cellHeight
            Rectangle {
                id: frame
                x: 6; y: 6; width: parent.width - 12; height: width
                radius: Theme.radiusCard
                color: hover.hovered ? Theme.cardHover : Theme.card
                border.width: cell.index === root.current ? 2 : 0
                border.color: Theme.accent
                Image {
                    anchors.fill: parent; anchors.margins: 8
                    source: kagami.source(cell.path, cell.revision, true)
                    sourceSize: Qt.size(256, 256)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    smooth: true
                    opacity: status === Image.Ready ? 1 : 0
                    Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
                }
            }
            Label {
                anchors { top: frame.bottom; topMargin: 4; left: frame.left; right: frame.right }
                horizontalAlignment: Text.AlignHCenter
                text: cell.name; elide: Text.ElideMiddle
                font.pixelSize: Theme.fontSmall; color: Theme.textSecondary
            }
            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: root.open(cell.index) }
        }
        Label {
            anchors.centerIn: parent
            visible: photos.count === 0
            text: "Aucune image dans ce dossier."
            color: Theme.textSecondary
        }
    }

    // ── Visionneuse ─────────────────────────────────────────────────────────
    Rectangle {
        id: viewer
        visible: root.viewing
        anchors { top: header.bottom; left: parent.left; bottom: parent.bottom; right: info.left }
        color: root.fullscreen ? "#000000" : root.stageColor  // fixe : plein écran noir

        Item {
            id: stage
            anchors { top: parent.top; left: parent.left; right: parent.right; bottom: strip.top }
            clip: true
            // Taille naturelle de l'image (orientation appliquée), connue avant le décodage.
            readonly property size natural: root.currentPath ? kagami.dimensions(root.currentPath, root.revision) : Qt.size(0, 0)
            readonly property real naturalWidth: natural.width > 0 ? natural.width : photo.sourceSize.width
            readonly property real naturalHeight: natural.height > 0 ? natural.height : photo.sourceSize.height
            readonly property real fitZoom: naturalWidth > 0 ? Math.min(1, (width - 32) / naturalWidth, (height - 32) / naturalHeight) : 1
            property bool fitted: true
            property real zoom: 1
            property real panX: 0
            property real panY: 0
            readonly property real shownZoom: fitted ? fitZoom : zoom
            readonly property real shownWidth: naturalWidth * shownZoom
            readonly property real shownHeight: naturalHeight * shownZoom

            function fit() { fitted = true; panX = 0; panY = 0 }
            function clampPan() {
                const mx = Math.max(0, (shownWidth - width) / 2), my = Math.max(0, (shownHeight - height) / 2)
                panX = Math.max(-mx, Math.min(mx, panX))
                panY = Math.max(-my, Math.min(my, panY))
            }
            // Zoom centré sur un point de la scène (pointeur, pincement, centre).
            function zoomTo(value, px, py) {
                if (naturalWidth <= 0) return
                const before = shownZoom
                const next = Math.max(Math.min(fitZoom, 0.05), Math.min(16, value))
                if (next <= fitZoom + 0.0001) { fit(); zoomHint.show(); return }
                const ratio = next / before
                const cx = px - width / 2 - panX, cy = py - height / 2 - panY
                panX -= cx * (ratio - 1); panY -= cy * (ratio - 1)
                zoom = next; fitted = false
                clampPan()
                zoomHint.show()
            }
            function zoomBy(factor) { zoomTo(shownZoom * factor, width / 2, height / 2) }
            onWidthChanged: clampPan()
            onHeightChanged: clampPan()

            // Miniature affichée pendant la lecture de la photo : changement d'image immédiat.
            Image {
                id: placeholder
                visible: photo.status !== Image.Ready && !anim.visible
                x: (stage.width - width) / 2 + stage.panX; y: (stage.height - height) / 2 + stage.panY
                width: stage.shownWidth; height: stage.shownHeight
                source: root.currentPath ? kagami.source(root.currentPath, root.revision, true) : ""
                asynchronous: true
                smooth: true
            }
            Image {
                id: photo
                visible: !anim.visible
                x: Math.round((stage.width - width) / 2 + stage.panX); y: Math.round((stage.height - height) / 2 + stage.panY)
                width: stage.shownWidth; height: stage.shownHeight
                source: root.currentPath && !anim.visible ? kagami.source(root.currentPath, root.revision, false) : ""
                asynchronous: true
                cache: false
                smooth: true
                mipmap: true
            }
            AnimatedImage {
                id: anim
                visible: root.currentPath !== "" && kagami.animated(root.currentPath)
                x: (stage.width - width) / 2 + stage.panX; y: (stage.height - height) / 2 + stage.panY
                width: stage.shownWidth; height: stage.shownHeight
                source: visible ? kagami.fileUrl(root.currentPath) : ""
                onStatusChanged: if (status === AnimatedImage.Ready && photo.sourceSize.width <= 0) stage.fit()
            }
            Label {
                anchors.centerIn: parent
                visible: photo.status === Image.Error && !anim.visible
                text: "Impossible d'afficher cette image."
                color: Theme.textSecondary
            }

            WheelHandler {
                acceptedModifiers: Qt.ControlModifier
                onWheel: (e) => stage.zoomTo(stage.shownZoom * Math.pow(1.0015, e.angleDelta.y), point.position.x, point.position.y)
            }
            WheelHandler {
                id: wheelNav
                acceptedModifiers: Qt.NoModifier
                property real pending: 0
                onWheel: (e) => {
                    if (!stage.fitted) {  // image agrandie : la molette déplace
                        stage.panX += e.angleDelta.x / 2; stage.panY += e.angleDelta.y / 2; stage.clampPan(); return
                    }
                    pending += e.angleDelta.y !== 0 ? e.angleDelta.y : e.angleDelta.x
                    if (Math.abs(pending) >= 120) { root.step(pending > 0 ? -1 : 1); pending = 0 }
                }
            }
            PinchHandler {
                target: null
                property real startZoom: 1
                onActiveChanged: if (active) startZoom = stage.shownZoom
                onActiveScaleChanged: stage.zoomTo(startZoom * activeScale, centroid.position.x, centroid.position.y)
            }
            DragHandler {
                target: null
                enabled: !stage.fitted
                property real startX: 0
                property real startY: 0
                onActiveChanged: if (active) { startX = stage.panX; startY = stage.panY }
                onTranslationChanged: { stage.panX = startX + translation.x; stage.panY = startY + translation.y; stage.clampPan() }
                cursorShape: active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
            }
            TapHandler {
                onDoubleTapped: (point) => {
                    if (stage.fitted && stage.fitZoom < 1) stage.zoomTo(1, point.position.x, point.position.y)
                    else if (!stage.fitted) stage.fit()
                    else root.toggleFullscreen()
                }
                onTapped: if (root.slideshow) root.slideshow = false
            }
            HoverHandler { id: stageHover }

            // Flèches précédent / suivant au survol.
            Repeater {
                model: [-1, 1]
                Rectangle {
                    required property int modelData
                    visible: stageHover.hovered && photos.count > 1 && !root.slideshow
                    width: 40; height: 40; radius: 20
                    anchors.verticalCenter: parent.verticalCenter
                    x: modelData < 0 ? 16 : stage.width - width - 16
                    color: arrowHover.hovered ? Qt.rgba(0, 0, 0, 0.55) : Qt.rgba(0, 0, 0, 0.35)
                    Glyph { anchors.centerIn: parent; width: 16; height: 16; kind: parent.modelData < 0 ? "back" : "fwd"; ink: "#ffffff" }  // fixe : bouton posé sur la photo
                    HoverHandler { id: arrowHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: root.step(parent.modelData) }
                }
            }
            // Niveau de zoom, affiché brièvement.
            Rectangle {
                id: zoomHint
                anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 16 }
                width: zoomText.implicitWidth + 20; height: 26; radius: 13
                color: Qt.rgba(0, 0, 0, 0.6)
                opacity: 0
                function show() { opacity = 1; hideTimer.restart() }
                Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
                Timer { id: hideTimer; interval: 1200; onTriggered: zoomHint.opacity = 0 }
                Label {
                    id: zoomText; anchors.centerIn: parent; color: "#ffffff"; font.pixelSize: Theme.fontSmall  // fixe : bouton posé sur la photo
                    text: Math.round(stage.shownZoom * 100) + " %"
                }
            }
        }

        // Bande de miniatures du dossier.
        ListView {
            id: strip
            visible: !root.fullscreen && photos.count > 1
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: visible ? 72 : 0
            orientation: ListView.Horizontal
            spacing: 6
            leftMargin: 12; rightMargin: 12
            clip: true
            model: photos
            currentIndex: root.current
            highlightRangeMode: ListView.ApplyRange
            preferredHighlightBegin: width / 2 - 30; preferredHighlightEnd: width / 2 + 30
            highlightMoveDuration: Theme.durationNormal
            boundsBehavior: Flickable.StopAtBounds
            delegate: Rectangle {
                id: thumb
                required property int index
                required property string path
                required property int revision
                y: 8; width: 56; height: 56; radius: 7
                color: Theme.dark ? "#262b33" : "#dfe4ec"  // fixe : fond des vignettes en chargement
                border.width: index === root.current ? 2 : 0
                border.color: Theme.accent
                opacity: index === root.current || thumbHover.hovered ? 1 : 0.7
                Image {
                    anchors.fill: parent; anchors.margins: 3
                    source: kagami.source(thumb.path, thumb.revision, true)
                    sourceSize: Qt.size(128, 128)
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    clip: true
                }
                HoverHandler { id: thumbHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: root.select(thumb.index) }
            }
        }
    }

    // ── Volet d'informations ────────────────────────────────────────────────
    Rectangle {
        id: info
        anchors { top: header.bottom; bottom: parent.bottom; right: parent.right }
        width: root.viewing && root.infoShown && !root.fullscreen ? 300 : 0
        visible: width > 0
        color: Theme.window
        clip: true
        Rectangle { width: 1; height: parent.height; color: Theme.line }
        Flickable {
            anchors.fill: parent; anchors.margins: 18
            contentHeight: rows.height
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: rows
                width: parent.width
                spacing: 14
                Repeater {
                    model: root.infoShown && root.currentPath ? kagami.details(root.currentPath, root.revision) : []
                    Column {
                        required property var modelData
                        width: rows.width
                        spacing: 2
                        Label { text: modelData.label; font.pixelSize: Theme.fontSmall; color: Theme.textSecondary }
                        Label { text: modelData.value; width: parent.width; wrapMode: Text.Wrap }
                    }
                }
            }
        }
    }

    // Diaporama : 4 s par image, en boucle ; Échap ou un clic l'arrête.
    Timer {
        interval: 4000; repeat: true
        running: root.slideshow && root.viewing
        onTriggered: root.step(1)
    }
    onFullscreenChanged: if (!fullscreen) slideshow = false

    // ── Menu « Plus » ───────────────────────────────────────────────────────
    MouseArea {
        anchors.fill: parent
        visible: menu.visible
        z: 9
        onPressed: menu.visible = false
    }
    Rectangle {
        id: menu
        visible: false
        z: 10
        width: 230; height: menuColumn.height + 12
        radius: 10
        color: Theme.menu
        border.color: Theme.menuBorder
        function openAt(button) {
            const p = button.mapToItem(root, 0, button.height + 6)
            x = Math.min(p.x + button.width - width, root.width - width - 8)
            y = p.y
            visible = true
        }
        readonly property var entries: [
            { text: "Copier l'image", keys: "Ctrl+C", act: () => kagami.copy(root.currentPath) },
            { text: "Ouvrir le dossier", keys: "", act: () => kagami.openFolder(root.currentPath) },
            { text: "Diaporama", keys: "F5", act: () => { root.slideshow = true; if (!root.fullscreen) Window.window.showFullScreen() } },
            { text: "Plein écran", keys: "F", act: () => root.toggleFullscreen() }
        ]
        Column {
            id: menuColumn
            x: 6; y: 6; width: parent.width - 12
            Repeater {
                model: menu.entries
                Rectangle {
                    required property var modelData
                    width: menuColumn.width; height: 32; radius: 7
                    color: rowHover.hovered ? Theme.selection : "transparent"
                    Label { anchors.left: parent.left; anchors.leftMargin: 12; anchors.verticalCenter: parent.verticalCenter; text: modelData.text }
                    Label { anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
                            text: modelData.keys; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall }
                    HoverHandler { id: rowHover }
                    TapHandler { onTapped: { menu.visible = false; parent.modelData.act() } }
                }
            }
        }
    }

    // ── Message passager (corbeille avec annulation, erreurs) ───────────────
    Rectangle {
        id: toast
        z: 8
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - height - (strip.visible ? 92 : 24)
        width: toastRow.implicitWidth + 24; height: 40; radius: 10
        color: Theme.menu
        border.color: Theme.menuBorder
        opacity: 0
        visible: opacity > 0
        property var undo: null
        function show(text, undoable, action) {
            toastText.text = text
            undo = undoable ? action : null
            opacity = 1
            toastTimer.restart()
        }
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
        Timer { id: toastTimer; interval: 6000; onTriggered: toast.opacity = 0 }
        Row {
            id: toastRow
            anchors.centerIn: parent
            spacing: 14
            Label { id: toastText; anchors.verticalCenter: parent.verticalCenter }
            Label {
                visible: toast.undo !== null
                anchors.verticalCenter: parent.verticalCenter
                text: "Annuler"; color: Theme.accent; font.weight: Font.DemiBold
                TapHandler { onTapped: { const act = toast.undo; toast.undo = null; toast.opacity = 0; if (act) act() } }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
    }
    // Visionneuse : photo précédente et suivante.
    NavButtons {
        enabled: root.viewing && !menu.visible
        onBack: root.step(-1)
        onForward: root.step(1)
    }
}
