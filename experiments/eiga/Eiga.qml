// Eiga 映画 — vidéos de Sora : lecture (mpv, décodage par la carte graphique), coupe,
// recadrage, rotation, taille, son, et assemblage de plusieurs vidéos.
// Quatre vues : grille du dossier, lecteur, modification, assemblage.
// Contexte C++ : videos (VideoModel), eiga (actions), exporter (ffmpeg), startPath,
// homeFolders, testFlags.
import QtQuick
import QtQuick.Window
import QtQuick.Dialogs
import Sora.UI
import Eiga

Rectangle {
    id: root
    color: Theme.window
    focus: true

    property string mode: "grid"            // grid, player, edit, assemble
    property int current: -1
    property string currentPath: ""
    property var media: ({})                // vidéo en cours : duration, width, height, fps, audio
    property bool infoShown: false
    property bool selecting: false
    property var selection: []              // chemins, dans l'ordre choisi
    readonly property bool fullscreen: Window.window ? Window.window.visibility === Window.FullScreen : false
    readonly property color stageColor: "#000000"  // fixe : scène de la vidéo, toujours noire
    readonly property color onVideo: "#ffffff"     // fixe : commandes posées sur la vidéo

    // Modification en cours.
    property string tool: "trim"            // trim, crop
    property real editStart: 0
    property real editEnd: 0
    property int editRotation: 0
    property bool editMirror: false
    property var editCrop: ({x: 0, y: 0, width: 1, height: 1})
    property int editHeight: 0
    property bool editMute: false
    property int ratioIndex: 0

    readonly property string windowTitle: (mode !== "grid" && currentPath ? eiga.fileName(currentPath) + " — " : "") + "Eiga"
    onWindowTitleChanged: if (Window.window) Window.window.title = windowTitle
    Window.onWindowChanged: if (Window.window) Window.window.title = windowTitle

    function openPath(path) {
        if (!path) return
        if (eiga.folderOf(path) !== videos.folder) videos.setFolder(eiga.folderOf(path))
        current = videos.indexOf(path)
        currentPath = path
        media = eiga.probe(path)
        mode = "player"
        grid.currentIndex = current
        root.forceActiveFocus()
    }
    function open(i) { if (i >= 0 && i < videos.count) openPath(videos.path(i)) }
    function step(delta) {
        if (videos.count < 2 || mode !== "player") return
        const from = current >= 0 ? current : 0
        open((from + delta + videos.count) % videos.count)
    }
    function leave() {
        if (fullscreen) { Window.window.showNormal(); return }
        if (mode === "edit") { mode = "player"; return }
        if (mode === "assemble") { mode = "grid"; return }
        mode = "grid"
        infoShown = false
        if (current >= 0) grid.positionViewAtIndex(current, GridView.Contain)
    }
    function toggleFullscreen() { if (fullscreen) Window.window.showNormal(); else Window.window.showFullScreen() }
    function trash(path) {
        const trashed = eiga.trash(path)
        if (!trashed) { toast.show("Impossible de placer la vidéo dans la corbeille.", "", null); return false }
        toast.show("Vidéo placée dans la corbeille.", "Annuler", () => eiga.untrash(trashed, path))
        return true
    }
    function trashCurrent() {
        const index = current
        if (!trash(currentPath)) return
        Qt.callLater(() => {
            videos.rescan()
            if (videos.count === 0) { mode = "grid"; currentPath = ""; current = -1 }
            else open(Math.min(Math.max(index, 0), videos.count - 1))
        })
    }
    function toggleSelect(path) {
        const list = selection.slice()
        const i = list.indexOf(path)
        if (i >= 0) list.splice(i, 1); else list.push(path)
        selection = list
    }
    function selectionDuration() {
        let total = videos.revision * 0
        for (const p of selection) total += videos.duration(videos.indexOf(p))
        return total
    }

    // ── Modification ─────────────────────────────────────────────────────────
    readonly property var ratios: [0, -1, 16 / 9, 4 / 3, 1, 9 / 16]   // 0 : libre, -1 : celui de la vidéo
    function startEdit() {
        if (!media.ok) return
        editStart = 0; editEnd = media.duration; editRotation = 0; editMirror = false
        editCrop = {x: 0, y: 0, width: 1, height: 1}; editHeight = 0; editMute = false; ratioIndex = 0
        tool = "trim"
        player.paused = true
        mode = "edit"
    }
    function editChanged() {
        const full = editCrop.width > 0.999 && editCrop.height > 0.999
        return editStart > 0.01 || editEnd < media.duration - 0.01 || editRotation !== 0 || editMirror || !full
               || editHeight > 0 || (editMute && media.audio)
    }
    function rotateEdit(delta) {
        editRotation = (editRotation + delta + 360) % 360
        applyRatio(ratioIndex)
    }
    // Plus grand cadre centré à la proportion choisie (proportion en pixels de l'image tournée).
    function applyRatio(index) {
        ratioIndex = index
        let r = ratios[index]
        if (r === 0) { editCrop = {x: 0, y: 0, width: 1, height: 1}; return }
        const w = stage.turnedWidth, h = stage.turnedHeight
        if (r < 0) r = w / h
        let cw = 1, ch = (w / r) / h
        if (ch > 1) { ch = 1; cw = (h * r) / w }
        editCrop = {x: (1 - cw) / 2, y: (1 - ch) / 2, width: cw, height: ch}
    }
    function save() {
        const error = exporter.exportEdit(currentPath, {start: editStart, end: editEnd, rotation: editRotation, mirror: editMirror,
                                                         crop: editCrop, height: editHeight, mute: editMute})
        if (error) { toast.show(error, "", null); return }
        mode = "player"
    }
    function assemble() {
        const error = exporter.assemble(selection, assembleHeight.value)
        if (error) { toast.show(error, "", null); return }
        selection = []; selecting = false; mode = "grid"
    }

    Connections {
        target: exporter
        function onFinished(ok, output, error) {
            if (ok) toast.show("Enregistrée : " + eiga.fileName(output), "Afficher", () => { videos.rescan(); root.openPath(output) })
            else if (error) toast.show("Échec : " + error, "", null)
        }
    }

    Component.onCompleted: {
        if (startPath) openPath(startPath)
        else if (videos.count > 0) { current = 0; grid.currentIndex = 0 }
        if (testFlags.indexOf("info") >= 0) infoShown = true
        if (testFlags.indexOf("edit") >= 0) Qt.callLater(startEdit)
        if (testFlags.indexOf("crop") >= 0) Qt.callLater(() => { startEdit(); tool = "crop"; applyRatio(3); if (testFlags.indexOf("save") >= 0) save() })
        if (testFlags.indexOf("turn") >= 0) Qt.callLater(() => { startEdit(); tool = "crop"; editMirror = true; rotateEdit(90); applyRatio(4); if (testFlags.indexOf("save") >= 0) save() })
        if (testFlags.indexOf("select") >= 0) { selecting = true; selection = [videos.path(0), videos.path(1)].filter(p => p) }
        if (testFlags.indexOf("assemble") >= 0) { selection = [videos.path(0), videos.path(1)].filter(p => p); mode = "assemble" }
    }

    Keys.onPressed: (e) => {
        if (menu.visible) { if (e.key === Qt.Key_Escape) menu.visible = false; e.accepted = true; return }
        if (mode === "player" || mode === "edit") {
            switch (e.key) {
            case Qt.Key_Space: case Qt.Key_K: player.paused = !player.paused; break
            case Qt.Key_Left: player.seekBy(e.modifiers & Qt.ShiftModifier ? -1 : -5); break
            case Qt.Key_Right: player.seekBy(e.modifiers & Qt.ShiftModifier ? 1 : 5); break
            case Qt.Key_J: player.seekBy(-10); break
            case Qt.Key_L: player.seekBy(10); break
            case Qt.Key_Comma: player.frameStep(false); break
            case Qt.Key_Period: player.frameStep(true); break
            case Qt.Key_Up: player.volume = Math.min(100, player.volume + 5); break
            case Qt.Key_Down: player.volume = Math.max(0, player.volume - 5); break
            case Qt.Key_M: player.muted = !player.muted; break
            case Qt.Key_F: case Qt.Key_F11: toggleFullscreen(); break
            case Qt.Key_Escape: leave(); break
            case Qt.Key_PageUp: step(-1); break
            case Qt.Key_PageDown: step(1); break
            case Qt.Key_I: if (mode === "player") infoShown = !infoShown; break
            case Qt.Key_Delete: if (mode === "player") trashCurrent(); break
            default: return
            }
            controls.wake()
            e.accepted = true
            return
        }
        if (mode === "assemble") { if (e.key === Qt.Key_Escape) { leave(); e.accepted = true } return }
        const columns = Math.max(1, Math.floor(grid.width / grid.cellWidth))
        let next = current
        switch (e.key) {
        case Qt.Key_Left: next = current - 1; break
        case Qt.Key_Right: next = current + 1; break
        case Qt.Key_Up: next = current - columns; break
        case Qt.Key_Down: next = current + columns; break
        case Qt.Key_Home: next = 0; break
        case Qt.Key_End: next = videos.count - 1; break
        case Qt.Key_Escape: if (selecting) { selecting = false; selection = [] } e.accepted = true; return
        case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Space:
            if (current >= 0) { if (selecting) toggleSelect(videos.path(current)); else open(current) }
            e.accepted = true; return
        default: return
        }
        current = Math.max(0, Math.min(next, videos.count - 1))
        grid.currentIndex = current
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
            IconButton { visible: root.mode !== "grid"; icon: "back"; name: "Retour (Échap)"; anchors.verticalCenter: parent.verticalCenter; onClicked: root.leave() }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                leftPadding: root.mode === "grid" ? 6 : 0
                Row {
                    spacing: 4
                    Label {
                        id: titleLabel
                        text: root.mode === "edit" ? "Modifier" : root.mode === "assemble" ? "Assembler " + root.selection.length + " vidéos"
                            : root.mode === "player" ? eiga.fileName(root.currentPath) : eiga.folderName(videos.folder)
                        font.pixelSize: Theme.fontTitle; font.weight: Font.DemiBold
                        width: Math.min(implicitWidth, header.width - 520); elide: Text.ElideMiddle
                    }
                    IconButton {
                        id: folderButton
                        visible: root.mode === "grid"; icon: "folder"; name: "Changer de dossier"
                        anchors.verticalCenter: titleLabel.verticalCenter
                        onClicked: menu.openAt(folderButton, folderEntries())
                    }
                }
                Label {
                    text: root.mode === "player" ? (root.current >= 0 ? (root.current + 1) + " sur " + videos.count : eiga.folderName(eiga.folderOf(root.currentPath)))
                        : root.mode === "edit" ? eiga.fileName(root.currentPath)
                        : root.mode === "assemble" ? "Durée totale " + eiga.time(root.selectionDuration())
                        : videos.count === 0 ? "" : videos.count === 1 ? "1 vidéo" : videos.count + " vidéos"
                    font.pixelSize: Theme.fontSmall; color: Theme.textSecondary
                    visible: text.length > 0
                }
            }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
            spacing: 6
            // Grille
            Button { visible: root.mode === "grid" && !root.selecting; text: "Ouvrir…"; onClicked: fileDialog.open() }
            Button {
                visible: root.mode === "grid" && videos.count > 0
                text: root.selecting ? "Terminer" : "Sélectionner"
                onClicked: { root.selecting = !root.selecting; if (!root.selecting) root.selection = [] }
            }
            // Lecteur
            IconButton { visible: root.mode === "player"; icon: "info"; name: "Informations (I)"; round: root.infoShown; onClicked: root.infoShown = !root.infoShown }
            IconButton { visible: root.mode === "player"; icon: "trash"; name: "Mettre à la corbeille (Suppr)"; destructive: true; onClicked: root.trashCurrent() }
            IconButton { id: moreButton; visible: root.mode === "player"; icon: "more"; name: "Plus"; onClicked: menu.openAt(moreButton, playerEntries()) }
            Button { visible: root.mode === "player"; text: "Modifier"; enabled: !!root.media.ok && !exporter.running; onClicked: root.startEdit() }
            // Modification
            Button { visible: root.mode === "edit"; text: "Annuler"; onClicked: root.mode = "player" }
            Button { visible: root.mode === "edit"; primary: true; text: "Enregistrer une copie"; enabled: root.editChanged() && !exporter.running; onClicked: root.save() }
            // Assemblage
            Button { visible: root.mode === "assemble"; text: "Annuler"; onClicked: root.mode = "grid" }
            Button { visible: root.mode === "assemble"; primary: true; text: "Assembler"; enabled: root.selection.length >= 2 && !exporter.running; onClicked: root.assemble() }
        }
    }

    function folderEntries() {
        const list = []
        for (const f of homeFolders) if (f.path) list.push({ text: f.name, keys: "", act: () => videos.setFolder(f.path) })
        list.push({ text: "Autre dossier…", keys: "", act: () => folderDialog.open() })
        return list
    }
    function playerEntries() {
        const list = [
            { text: "Ouvrir le dossier", keys: "", act: () => eiga.openFolder(root.currentPath) },
            { text: "Plein écran", keys: "F", act: () => root.toggleFullscreen() }
        ]
        const audio = player.tracks.filter(t => t.type === "audio"), subs = player.tracks.filter(t => t.type === "sub")
        if (audio.length > 1)
            for (const t of audio)
                list.push({ text: "Son : " + trackName(t, "Piste"), keys: t.selected ? "✓" : "", act: () => player.setTrack("audio", t.id) })
        if (subs.length > 0) {
            list.push({ text: "Sans sous-titres", keys: subs.some(t => t.selected) ? "" : "✓", act: () => player.setTrack("sub", 0) })
            for (const t of subs)
                list.push({ text: "Sous-titres : " + trackName(t, "Piste"), keys: t.selected ? "✓" : "", act: () => player.setTrack("sub", t.id) })
        }
        return list
    }
    function trackName(t, fallback) {
        const names = { fre: "français", fra: "français", fr: "français", eng: "anglais", en: "anglais", jpn: "japonais", ja: "japonais",
                        spa: "espagnol", es: "espagnol", ger: "allemand", deu: "allemand", de: "allemand", ita: "italien", it: "italien" }
        const lang = t.lang ? (names[t.lang] || t.lang) : ""
        const parts = [t.title || "", lang].filter(s => s)
        return parts.length ? parts.join(" · ") : fallback + " " + t.id
    }

    // ── Grille du dossier ───────────────────────────────────────────────────
    GridView {
        id: grid
        visible: root.mode === "grid"
        anchors { top: header.bottom; left: parent.left; right: parent.right; bottom: selectionBar.top; margins: 12 }
        clip: true
        readonly property int columns: Math.max(1, Math.floor(width / 230))
        cellWidth: Math.floor(width / columns)
        cellHeight: Math.round((cellWidth - 12) * 9 / 16) + 40
        model: videos
        currentIndex: root.current
        boundsBehavior: Flickable.StopAtBounds
        delegate: Item {
            id: cell
            required property int index
            required property string path
            required property string name
            required property real duration
            readonly property int order: root.selection.indexOf(path)
            width: grid.cellWidth; height: grid.cellHeight
            Rectangle {
                id: frame
                x: 6; y: 6; width: parent.width - 12; height: Math.round(width * 9 / 16)
                radius: Theme.radiusCard
                color: Theme.dark ? "#14171c" : "#dfe4ec"  // fixe : fond des vignettes en chargement
                border.width: cell.order >= 0 || cell.index === root.current ? 2 : 0
                border.color: Theme.accent
                clip: true
                Image {
                    anchors.fill: parent; anchors.margins: parent.border.width
                    source: eiga.thumb(cell.path)
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    opacity: status === Image.Ready ? (hover.hovered ? 0.88 : 1) : 0
                    Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
                }
                Rectangle {
                    visible: cell.duration > 0
                    anchors { right: parent.right; bottom: parent.bottom; margins: 8 }
                    width: badge.implicitWidth + 12; height: 20; radius: 6
                    color: Qt.rgba(0, 0, 0, 0.6)
                    Label { id: badge; anchors.centerIn: parent; text: eiga.time(cell.duration); color: root.onVideo; font.pixelSize: Theme.fontSmall }
                }
                Rectangle {
                    visible: root.selecting
                    anchors { left: parent.left; top: parent.top; margins: 8 }
                    width: 24; height: 24; radius: 12
                    color: cell.order >= 0 ? Theme.accent : Qt.rgba(0, 0, 0, 0.35)
                    border.width: cell.order >= 0 ? 0 : 2; border.color: root.onVideo
                    Label { anchors.centerIn: parent; visible: cell.order >= 0; text: cell.order + 1; color: Theme.accentText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                }
            }
            Label {
                anchors { top: frame.bottom; topMargin: 5; left: frame.left; right: frame.right }
                horizontalAlignment: Text.AlignHCenter
                text: cell.name; elide: Text.ElideMiddle
                font.pixelSize: Theme.fontSmall; color: Theme.textSecondary
            }
            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler {
                onTapped: {
                    root.current = cell.index
                    if (root.selecting) root.toggleSelect(cell.path); else root.open(cell.index)
                }
            }
        }
        Column {
            anchors.centerIn: parent
            visible: videos.count === 0
            spacing: 12
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: "Aucune vidéo dans ce dossier."; color: Theme.textSecondary }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: "Ouvrir une vidéo…"; onClicked: fileDialog.open() }
        }
    }

    // Barre de sélection : numéros = ordre de l'assemblage.
    Rectangle {
        id: selectionBar
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: root.mode === "grid" && root.selecting ? 56 : 0
        visible: height > 0
        color: Theme.window
        Rectangle { width: parent.width; height: 1; color: Theme.line }
        Label {
            anchors { left: parent.left; leftMargin: 18; verticalCenter: parent.verticalCenter }
            text: root.selection.length === 0 ? "Choisissez des vidéos, dans l'ordre voulu pour un assemblage."
                : (root.selection.length === 1 ? "1 vidéo" : root.selection.length + " vidéos") + " · " + eiga.time(root.selectionDuration())
            color: Theme.textSecondary
        }
        Row {
            anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
            spacing: 8
            Button {
                text: "Mettre à la corbeille"; enabled: root.selection.length > 0
                onClicked: {
                    const list = root.selection.slice()
                    let done = 0
                    for (const p of list) if (eiga.trash(p)) done++
                    root.selection = []
                    toast.show(done === 1 ? "1 vidéo placée dans la corbeille." : done + " vidéos placées dans la corbeille.", "", null)
                }
            }
            Button { primary: true; text: "Assembler…"; enabled: root.selection.length >= 2 && !exporter.running; onClicked: root.mode = "assemble" }
        }
    }

    // ── Lecteur et modification ─────────────────────────────────────────────
    Rectangle {
        id: stage
        visible: root.mode === "player" || root.mode === "edit"
        anchors { top: header.bottom; left: parent.left; right: info.left; bottom: editPanel.top }
        color: root.stageColor
        // Image tournée (modification) et sa place dans la scène.
        readonly property real baseWidth: root.media.width || player.videoWidth || 16
        readonly property real baseHeight: root.media.height || player.videoHeight || 9
        readonly property bool turned: root.mode === "edit" && (root.editRotation === 90 || root.editRotation === 270)
        readonly property real turnedWidth: turned ? baseHeight : baseWidth
        readonly property real turnedHeight: turned ? baseWidth : baseHeight
        readonly property real scale: Math.min(player.width / turnedWidth, player.height / turnedHeight)
        readonly property rect videoRect: Qt.rect(player.x + (player.width - turnedWidth * scale) / 2, player.y + (player.height - turnedHeight * scale) / 2,
                                                  turnedWidth * scale, turnedHeight * scale)

        MpvPlayer {
            id: player
            anchors.fill: parent
            anchors.margins: root.mode === "edit" ? 24 : 0
            source: stage.visible ? root.currentPath : ""
            rotate: root.mode === "edit" ? root.editRotation : 0
            // Miroir (avant la rotation) fait à l'affichage : après un quart de tour, un miroir
            // horizontal de la source devient un retournement vertical de l'image tournée.
            transform: Scale {
                origin.x: player.width / 2; origin.y: player.height / 2
                xScale: root.mode === "edit" && root.editMirror && !stage.turned ? -1 : 1
                yScale: root.mode === "edit" && root.editMirror && stage.turned ? -1 : 1
            }
            resume: true
            // Essais : une seule pause au premier chargement (loaded partage le signal d'état).
            property bool testPaused: false
            onLoadedChanged: if (loaded && !testPaused && testFlags.indexOf("pause") >= 0) { testPaused = true; paused = true }
        }
        // Boucle sur la partie gardée pendant la modification.
        Connections {
            target: root
            function onModeChanged() { root.updateLoop() }
            function onEditStartChanged() { root.updateLoop() }
            function onEditEndChanged() { root.updateLoop() }
        }

        Label {
            anchors.centerIn: parent
            visible: player.error.length > 0
            text: player.error
            color: root.onVideo
        }

        HoverHandler {
            id: stageHover
            enabled: root.mode === "player"
            onPointChanged: controls.wake()
            cursorShape: controls.idle && root.fullscreen ? Qt.BlankCursor : Qt.ArrowCursor
        }
        TapHandler {
            enabled: root.mode === "player"
            // Un clic dans la barre de commandes (bouton pause, position, volume) ne compte pas
            // aussi pour la vidéo : sinon le bouton pause basculait deux fois.
            function onControls(p) { return controls.shown && controls.contains(controls.mapFromItem(parent, p)) }
            onTapped: (e) => { if (!onControls(e.position)) player.paused = !player.paused }
            onDoubleTapped: (e) => { if (!onControls(e.position)) { player.paused = !player.paused; root.toggleFullscreen() } }
        }
        WheelHandler {
            enabled: root.mode === "player"
            onWheel: (e) => { player.volume = Math.max(0, Math.min(100, player.volume + (e.angleDelta.y > 0 ? 5 : -5))); controls.wake() }
        }

        // Recadrage : cadre déplaçable, coins pour redimensionner, proportion éventuelle.
        Item {
            id: cropper
            visible: root.mode === "edit" && root.tool === "crop"
            x: stage.videoRect.x; y: stage.videoRect.y; width: stage.videoRect.width; height: stage.videoRect.height
            readonly property real cx: root.editCrop.x * width
            readonly property real cy: root.editCrop.y * height
            readonly property real cw: root.editCrop.width * width
            readonly property real ch: root.editCrop.height * height
            readonly property real ratio: {
                const r = root.ratios[root.ratioIndex]
                return r < 0 ? width / height : r === 0 ? 0 : r * (height / stage.turnedHeight) / (width / stage.turnedWidth)
            }
            function setPixels(x, y, w, h) {
                root.editCrop = {x: x / width, y: y / height, width: w / width, height: h / height}
            }
            // Coin déplacé : le coin opposé reste fixe ; proportion respectée si demandée.
            function dragCorner(ax, ay, px, py) {
                px = Math.max(0, Math.min(width, px)); py = Math.max(0, Math.min(height, py))
                let w = Math.max(40, Math.abs(px - ax)), h = Math.max(40, Math.abs(py - ay))
                if (ratio > 0) {
                    h = w / ratio
                    const room = py < ay ? ay : height - ay
                    if (h > room) { h = room; w = h * ratio }
                    const roomX = px < ax ? ax : width - ax
                    if (w > roomX) { w = roomX; h = w / ratio }
                }
                setPixels(px < ax ? ax - w : ax, py < ay ? ay - h : ay, w, h)
            }
            Repeater {
                model: [[0, 0, cropper.width, cropper.cy], [0, cropper.cy + cropper.ch, cropper.width, cropper.height - cropper.cy - cropper.ch],
                        [0, cropper.cy, cropper.cx, cropper.ch], [cropper.cx + cropper.cw, cropper.cy, cropper.width - cropper.cx - cropper.cw, cropper.ch]]
                Rectangle { required property var modelData; x: modelData[0]; y: modelData[1]; width: modelData[2]; height: modelData[3]; color: Qt.rgba(0, 0, 0, 0.55) }
            }
            Rectangle {
                id: cropFrame
                x: cropper.cx; y: cropper.cy; width: cropper.cw; height: cropper.ch
                color: "transparent"; border.width: 2; border.color: root.onVideo
                Repeater {
                    model: 2
                    Rectangle { required property int index; x: cropFrame.width * (index + 1) / 3; width: 1; height: cropFrame.height; color: Qt.rgba(1, 1, 1, 0.35) }
                }
                Repeater {
                    model: 2
                    Rectangle { required property int index; y: cropFrame.height * (index + 1) / 3; height: 1; width: cropFrame.width; color: Qt.rgba(1, 1, 1, 0.35) }
                }
                DragHandler {
                    target: null
                    property real sx: 0
                    property real sy: 0
                    onActiveChanged: if (active) { sx = cropper.cx; sy = cropper.cy }
                    onTranslationChanged: cropper.setPixels(Math.max(0, Math.min(cropper.width - cropper.cw, sx + translation.x)),
                                                            Math.max(0, Math.min(cropper.height - cropper.ch, sy + translation.y)), cropper.cw, cropper.ch)
                    cursorShape: Qt.SizeAllCursor
                }
                Repeater {
                    model: [[0, 0], [1, 0], [0, 1], [1, 1]]
                    Rectangle {
                        id: corner
                        required property var modelData
                        x: modelData[0] * cropFrame.width - 9; y: modelData[1] * cropFrame.height - 9
                        width: 18; height: 18; radius: 4; color: root.onVideo
                        DragHandler {
                            target: null
                            property real ax: 0
                            property real ay: 0
                            property real sx: 0
                            property real sy: 0
                            onActiveChanged: if (active) {
                                ax = corner.modelData[0] ? cropper.cx : cropper.cx + cropper.cw
                                ay = corner.modelData[1] ? cropper.cy : cropper.cy + cropper.ch
                                sx = corner.modelData[0] ? cropper.cx + cropper.cw : cropper.cx
                                sy = corner.modelData[1] ? cropper.cy + cropper.ch : cropper.cy
                            }
                            onTranslationChanged: cropper.dragCorner(ax, ay, sx + translation.x, sy + translation.y)
                            cursorShape: corner.modelData[0] === corner.modelData[1] ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
                        }
                    }
                }
            }
            Rectangle {
                anchors { horizontalCenter: cropFrame.horizontalCenter; bottom: cropFrame.bottom; bottomMargin: 14 }
                width: sizeText.implicitWidth + 14; height: 22; radius: 6; color: Qt.rgba(0, 0, 0, 0.6)
                Label { id: sizeText; anchors.centerIn: parent; color: root.onVideo; font.pixelSize: Theme.fontSmall
                        text: root.outputLabel() }
            }
        }

        // Commandes du lecteur, masquées pendant la lecture sans mouvement de la souris.
        Item {
            id: controls
            visible: root.mode === "player"
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 76
            property bool idle: false
            readonly property bool shown: !idle || player.paused || controlsHover.hovered
            opacity: shown ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
            function wake() { idle = false; idleTimer.restart() }
            Timer { id: idleTimer; interval: 2500; onTriggered: controls.idle = true }
            HoverHandler { id: controlsHover }
            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0; color: Qt.rgba(0, 0, 0, 0) }
                    GradientStop { position: 1; color: Qt.rgba(0, 0, 0, 0.7) }
                }
            }
            Row {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 14 }
                height: 32
                spacing: 12
                VideoButton { icon: player.paused || player.ended ? "play" : "pause"; name: player.paused ? "Lire (Espace)" : "Pause (Espace)"; onClicked: player.paused = !player.paused }
                Label { anchors.verticalCenter: parent.verticalCenter; text: eiga.time(player.position); color: root.onVideo; font.family: Theme.fontMono; font.pixelSize: Theme.fontSmall }
                SeekBar {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - x - volumeRow.width - fullButton.width - totalLabel.width - 3 * 12
                    duration: player.duration; position: player.position
                    onSeek: (t) => { player.seek(t); controls.wake() }
                }
                Label { id: totalLabel; anchors.verticalCenter: parent.verticalCenter; text: eiga.time(player.duration); color: root.onVideo; font.family: Theme.fontMono; font.pixelSize: Theme.fontSmall }
                Row {
                    id: volumeRow
                    spacing: 6
                    anchors.verticalCenter: parent.verticalCenter
                    VideoButton { icon: player.muted || player.volume === 0 ? "mute" : "sound"; name: player.muted ? "Remettre le son (M)" : "Couper le son (M)"; onClicked: player.muted = !player.muted }
                    SeekBar {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 80; duration: 100; position: player.muted ? 0 : player.volume
                        onSeek: (v) => { player.volume = Math.round(v); player.muted = false }
                    }
                }
                VideoButton { id: fullButton; icon: "fullscreen"; name: root.fullscreen ? "Quitter le plein écran (F)" : "Plein écran (F)"; onClicked: root.toggleFullscreen() }
            }
        }
        // Flèches précédente / suivante au survol.
        Repeater {
            model: root.mode === "player" && videos.count > 1 ? [-1, 1] : []
            Rectangle {
                required property int modelData
                visible: stageHover.hovered && controls.shown
                width: 40; height: 40; radius: 20
                anchors.verticalCenter: parent.verticalCenter
                x: modelData < 0 ? 16 : stage.width - width - 16
                color: arrowHover.hovered ? Qt.rgba(0, 0, 0, 0.6) : Qt.rgba(0, 0, 0, 0.35)
                Glyph { anchors.centerIn: parent; width: 16; height: 16; kind: parent.modelData < 0 ? "back" : "fwd"; ink: root.onVideo }
                HoverHandler { id: arrowHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: root.step(parent.modelData) }
            }
        }
    }
    function updateLoop() {
        if (mode === "edit") player.setLoop(editStart, editEnd)
        else player.setLoop(0, 0)
    }
    function outputLabel() {
        const w = Math.round(stage.turnedWidth * editCrop.width), h = Math.round(stage.turnedHeight * editCrop.height)
        const s = Math.min(w, h)
        const f = editHeight > 0 && editHeight < s ? editHeight / s : 1
        return Math.round(w * f / 2) * 2 + " × " + Math.round(h * f / 2) * 2
    }

    // ── Panneau de modification ─────────────────────────────────────────────
    Rectangle {
        id: editPanel
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: root.mode === "edit" ? 150 : 0
        visible: height > 0
        color: Theme.window
        Rectangle { width: parent.width; height: 1; color: Theme.line }
        Item {
            id: editTop
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
            height: 30
            Segmented {
                anchors.verticalCenter: parent.verticalCenter
                name: "Outil"; options: ["Couper", "Recadrer"]; segmentWidth: 84
                currentIndex: root.tool === "crop" ? 1 : 0
                onActivated: (i) => root.tool = i === 1 ? "crop" : "trim"
            }
            Row {
                anchors.centerIn: parent
                spacing: 10
                IconButton { icon: player.paused ? "play" : "pause"; name: player.paused ? "Lire la partie gardée" : "Pause"; anchors.verticalCenter: parent.verticalCenter
                             onClicked: { if (player.paused && (player.position < root.editStart || player.position >= root.editEnd - 0.05)) player.seek(root.editStart); player.paused = !player.paused } }
                Label { anchors.verticalCenter: parent.verticalCenter; font.family: Theme.fontMono; font.pixelSize: Theme.fontSmall
                        text: eiga.time(player.position) + "   ·   gardée : " + eiga.time(root.editEnd - root.editStart) }
            }
            Row {
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                spacing: 10
                Label { anchors.verticalCenter: parent.verticalCenter; text: "Son"; visible: !!root.media.audio; color: Theme.textSecondary }
                Switch { anchors.verticalCenter: parent.verticalCenter; visible: !!root.media.audio; name: "Son"; checked: !root.editMute; onToggled: (c) => root.editMute = !c }
                Item { width: 6; height: 1 }
                Segmented {
                    id: sizeChoice
                    anchors.verticalCenter: parent.verticalCenter
                    name: "Taille"
                    readonly property var values: [0, 1080, 720, 480].filter(v => v === 0 || v < Math.min(root.media.width || 0, root.media.height || 0))
                    options: values.map(v => v === 0 ? "Originale" : v + "p")
                    segmentWidth: 74
                    currentIndex: Math.max(0, values.indexOf(root.editHeight))
                    onActivated: (i) => root.editHeight = values[i]
                }
            }
        }
        // Coupe : bande d'images, poignées de début et de fin, tête de lecture.
        Item {
            id: trimBar
            visible: root.tool === "trim"
            anchors { left: parent.left; right: parent.right; top: editTop.bottom; bottom: parent.bottom; margins: 14; topMargin: 16 }
            readonly property real duration: root.media.duration || 1
            function xOf(t) { return t / duration * width }
            function tOf(x) { return Math.max(0, Math.min(duration, x / width * duration)) }
            Row {
                id: strip
                anchors.fill: parent
                clip: true
                Repeater {
                    model: root.mode === "edit" ? 12 : 0
                    Image {
                        required property int index
                        width: strip.width / 12; height: strip.height
                        source: eiga.frame(root.currentPath, trimBar.duration * (index + 0.5) / 12)
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                    }
                }
            }
            Rectangle { x: 0; width: trimBar.xOf(root.editStart); height: parent.height; color: Qt.rgba(0, 0, 0, 0.6) }
            Rectangle { x: trimBar.xOf(root.editEnd); width: parent.width - x; height: parent.height; color: Qt.rgba(0, 0, 0, 0.6) }
            Rectangle {
                x: trimBar.xOf(root.editStart); width: trimBar.xOf(root.editEnd) - x; height: parent.height
                color: "transparent"; border.width: 3; border.color: Theme.accent; radius: 4
            }
            TapHandler { onTapped: (p) => { player.paused = true; player.seek(trimBar.tOf(p.position.x)) } }
            Rectangle {
                x: trimBar.xOf(player.position) - 1; width: 2; height: parent.height + 8; y: -4
                color: root.onVideo; visible: root.mode === "edit"
            }
            Repeater {
                model: ["start", "end"]
                Rectangle {
                    id: handle
                    required property string modelData
                    readonly property bool isStart: modelData === "start"
                    x: trimBar.xOf(isStart ? root.editStart : root.editEnd) - (isStart ? width : 0)
                    width: 16; height: trimBar.height; radius: 4
                    color: Theme.accent
                    Rectangle { anchors.centerIn: parent; width: 2; height: 18; radius: 1; color: Theme.accentText }
                    DragHandler {
                        target: null
                        property real sx: 0
                        onActiveChanged: if (active) { sx = trimBar.xOf(handle.isStart ? root.editStart : root.editEnd); player.paused = true }
                        onTranslationChanged: {
                            const t = trimBar.tOf(sx + translation.x)
                            if (handle.isStart) root.editStart = Math.min(t, root.editEnd - 0.5)
                            else root.editEnd = Math.max(t, root.editStart + 0.5)
                            player.seek(handle.isStart ? root.editStart : root.editEnd)
                        }
                        cursorShape: Qt.SizeHorCursor
                    }
                }
            }
        }
        // Recadrage : proportion, rotation, miroir.
        Row {
            visible: root.tool === "crop"
            anchors { left: parent.left; right: parent.right; top: editTop.bottom; margins: 14; topMargin: 30 }
            spacing: 12
            Label { anchors.verticalCenter: parent.verticalCenter; text: "Proportion"; color: Theme.textSecondary }
            Segmented {
                anchors.verticalCenter: parent.verticalCenter
                name: "Proportion"; options: ["Libre", "Originale", "16:9", "4:3", "Carré", "9:16"]; segmentWidth: 70
                currentIndex: root.ratioIndex
                onActivated: (i) => root.applyRatio(i)
            }
            Item { width: 12; height: 1 }
            IconButton { icon: "rotate-left"; name: "Tourner à gauche"; anchors.verticalCenter: parent.verticalCenter; onClicked: root.rotateEdit(-90) }
            IconButton { icon: "rotate-right"; name: "Tourner à droite"; anchors.verticalCenter: parent.verticalCenter; onClicked: root.rotateEdit(90) }
            IconButton { icon: "mirror"; name: "Miroir"; anchors.verticalCenter: parent.verticalCenter; round: root.editMirror; onClicked: root.editMirror = !root.editMirror }
            Item { width: 12; height: 1 }
            Button { text: "Réinitialiser"; anchors.verticalCenter: parent.verticalCenter
                     onClicked: { root.editRotation = 0; root.editMirror = false; root.applyRatio(0) } }
        }
    }

    // ── Assemblage ──────────────────────────────────────────────────────────
    Item {
        id: assembleView
        visible: root.mode === "assemble"
        anchors { top: header.bottom; left: parent.left; right: parent.right; bottom: parent.bottom }
        ListView {
            id: clipList
            anchors { top: parent.top; bottom: assembleFooter.top; horizontalCenter: parent.horizontalCenter; topMargin: 16 }
            width: Math.min(parent.width - 48, 760)
            clip: true
            spacing: 8
            model: root.selection
            delegate: Rectangle {
                id: row
                required property string modelData
                required property int index
                width: clipList.width; height: 78; radius: Theme.radiusCard
                color: Theme.card
                Label { anchors { left: parent.left; leftMargin: 14; verticalCenter: parent.verticalCenter }
                        text: row.index + 1; color: Theme.textSecondary; font.weight: Font.DemiBold; width: 18 }
                Rectangle {
                    id: clipThumb
                    x: 42; anchors.verticalCenter: parent.verticalCenter
                    width: 96; height: 54; radius: 6; clip: true
                    color: Theme.dark ? "#14171c" : "#dfe4ec"  // fixe : fond des vignettes en chargement
                    Image { anchors.fill: parent; source: eiga.thumb(row.modelData); fillMode: Image.PreserveAspectCrop; asynchronous: true }
                }
                Column {
                    anchors { left: clipThumb.right; leftMargin: 14; right: rowButtons.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
                    spacing: 3
                    Label { width: parent.width; text: eiga.fileName(row.modelData); elide: Text.ElideMiddle }
                    Label { text: eiga.time(videos.revision * 0 + videos.duration(videos.indexOf(row.modelData))); color: Theme.textSecondary; font.pixelSize: Theme.fontSmall }
                }
                Row {
                    id: rowButtons
                    anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
                    spacing: 4
                    IconButton { icon: "up"; name: "Monter"; enabled: row.index > 0; onClicked: root.moveClip(row.index, -1) }
                    IconButton { icon: "up"; name: "Descendre"; rotation: 180; enabled: row.index < root.selection.length - 1; onClicked: root.moveClip(row.index, 1) }
                    IconButton { icon: "close"; name: "Retirer"; onClicked: root.toggleSelect(row.modelData) }
                }
            }
        }
        Rectangle {
            id: assembleFooter
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 64
            color: Theme.window
            Rectangle { width: parent.width; height: 1; color: Theme.line }
            Row {
                anchors.centerIn: parent
                spacing: 12
                Label { anchors.verticalCenter: parent.verticalCenter; text: "Taille"; color: Theme.textSecondary }
                Segmented {
                    id: assembleHeight
                    anchors.verticalCenter: parent.verticalCenter
                    name: "Taille"; options: ["La plus grande", "1080p", "720p"]; segmentWidth: 104
                    readonly property int value: [0, 1080, 720][currentIndex]
                }
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, 380); wrapMode: Text.Wrap
                    text: "Forme de la première vidéo ; bandes noires pour les autres si besoin."
                    color: Theme.textSecondary; font.pixelSize: Theme.fontSmall
                }
            }
        }
    }
    function moveClip(index, delta) {
        const list = selection.slice()
        const [item] = list.splice(index, 1)
        list.splice(index + delta, 0, item)
        selection = list
    }

    // ── Volet d'informations ────────────────────────────────────────────────
    Rectangle {
        id: info
        anchors { top: header.bottom; bottom: parent.bottom; right: parent.right }
        width: root.mode === "player" && root.infoShown && !root.fullscreen ? 300 : 0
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
                    model: root.infoShown && root.currentPath ? eiga.details(root.currentPath).concat([
                        { label: "Décodage", value: player.hwdec && player.hwdec !== "no" ? "Carte graphique (" + player.hwdec + ")" : "Processeur" }]) : []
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

    // ── Enregistrement en cours ─────────────────────────────────────────────
    Rectangle {
        id: progressCard
        z: 7
        visible: exporter.running
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: root.mode === "edit" ? 170 : root.mode === "player" ? 96 : 24 }
        width: 420; height: 74; radius: 12
        color: Theme.menu; border.color: Theme.menuBorder
        Column {
            anchors { left: parent.left; right: cancel.left; margins: 16; verticalCenter: parent.verticalCenter }
            spacing: 8
            Label { width: parent.width; text: exporter.task; elide: Text.ElideMiddle }
            Rectangle {
                width: parent.width; height: 6; radius: 3; color: Theme.track
                Rectangle { width: parent.width * exporter.progress; height: parent.height; radius: 3; color: Theme.accent }
            }
            Label {
                text: Math.round(exporter.progress * 100) + " %" + (exporter.encoder ? " · encodage par le " + exporter.encoder : "")
                color: Theme.textSecondary; font.pixelSize: Theme.fontSmall
            }
        }
        Button { id: cancel; anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter }
            text: "Annuler"; onClicked: exporter.cancel() }
    }

    // ── Menus ───────────────────────────────────────────────────────────────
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
        width: 260; height: menuColumn.height + 12
        radius: 10
        color: Theme.menu
        border.color: Theme.menuBorder
        property var entries: []
        function openAt(button, list) {
            entries = list
            const p = button.mapToItem(root, 0, button.height + 6)
            x = Math.max(8, Math.min(p.x + button.width - width, root.width - width - 8))
            if (button === folderButton) x = Math.max(8, p.x)
            y = p.y
            visible = true
        }
        Column {
            id: menuColumn
            x: 6; y: 6; width: parent.width - 12
            Repeater {
                model: menu.entries
                Rectangle {
                    required property var modelData
                    width: menuColumn.width; height: 32; radius: 7
                    color: rowHover.hovered ? Theme.selection : "transparent"
                    Label { anchors.left: parent.left; anchors.leftMargin: 12; anchors.right: keysLabel.left; anchors.rightMargin: 8
                            anchors.verticalCenter: parent.verticalCenter; text: modelData.text; elide: Text.ElideRight }
                    Label { id: keysLabel; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
                            text: modelData.keys; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall }
                    HoverHandler { id: rowHover }
                    TapHandler { onTapped: { menu.visible = false; parent.modelData.act() } }
                }
            }
        }
    }

    FileDialog {
        id: fileDialog
        title: "Ouvrir une vidéo"
        currentFolder: "file://" + videos.folder
        nameFilters: ["Vidéos (*.mp4 *.m4v *.mkv *.webm *.mov *.avi *.ogv *.ts *.mts *.m2ts *.3gp *.wmv *.flv *.mpg *.mpeg)", "Tous les fichiers (*)"]
        onAccepted: root.openPath(eiga.localPath(selectedFile))
    }
    FolderDialog {
        id: folderDialog
        title: "Choisir un dossier"
        currentFolder: "file://" + videos.folder
        onAccepted: videos.setFolder(eiga.localPath(selectedFolder))
    }

    // ── Message passager ────────────────────────────────────────────────────
    Rectangle {
        id: toast
        z: 8
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - height - (root.mode === "edit" ? 170 : root.mode === "player" ? 96 : root.selecting ? 76 : 24) - (progressCard.visible ? -88 : 0)
        width: Math.min(toastRow.implicitWidth + 24, parent.width - 40); height: 40; radius: 10
        color: Theme.menu
        border.color: Theme.menuBorder
        opacity: 0
        visible: opacity > 0
        property var action: null
        function show(text, label, act) {
            toastText.text = text
            actionLabel.text = label
            action = label ? act : null
            opacity = 1
            toastTimer.restart()
        }
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
        Timer { id: toastTimer; interval: 7000; onTriggered: toast.opacity = 0 }
        Row {
            id: toastRow
            anchors.centerIn: parent
            spacing: 14
            Label { id: toastText; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideMiddle; width: Math.min(implicitWidth, toast.parent.width - 200) }
            Label {
                id: actionLabel
                visible: toast.action !== null
                anchors.verticalCenter: parent.verticalCenter
                color: Theme.accent; font.weight: Font.DemiBold
                TapHandler { onTapped: { const act = toast.action; toast.action = null; toast.opacity = 0; if (act) act() } }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
    }

    NavButtons {
        enabled: root.mode === "player" && !menu.visible
        onBack: root.step(-1)
        onForward: root.step(1)
    }

    // Bouton rond posé sur la vidéo.
    component VideoButton: Rectangle {
        id: vb
        property string icon
        property string name
        signal clicked()
        width: 32; height: 32; radius: 16
        color: vbHover.hovered ? Qt.rgba(1, 1, 1, 0.18) : "transparent"
        Accessible.role: Accessible.Button
        Accessible.name: name
        Glyph { anchors.centerIn: parent; width: 16; height: 16; kind: vb.icon; ink: root.onVideo }
        HoverHandler { id: vbHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: vb.clicked() }
    }
    // Barre de position (ou de volume) : clic et glissement.
    component SeekBar: Item {
        id: bar
        property real duration: 1
        property real position: 0
        signal seek(real value)
        height: 20
        readonly property real fraction: duration > 0 ? Math.max(0, Math.min(1, position / duration)) : 0
        Rectangle { anchors.verticalCenter: parent.verticalCenter; width: parent.width; height: barHover.hovered || barDrag.active ? 6 : 4; radius: 3; color: Qt.rgba(1, 1, 1, 0.3)
            Rectangle { width: parent.width * bar.fraction; height: parent.height; radius: 3; color: root.onVideo } }
        Rectangle { visible: barHover.hovered || barDrag.active; x: bar.width * bar.fraction - 7; anchors.verticalCenter: parent.verticalCenter
                    width: 14; height: 14; radius: 7; color: root.onVideo }
        HoverHandler { id: barHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: (p) => bar.seek(Math.max(0, Math.min(1, p.position.x / bar.width)) * bar.duration) }
        DragHandler {
            id: barDrag
            target: null
            xAxis.enabled: true; yAxis.enabled: false
            onCentroidChanged: if (active) bar.seek(Math.max(0, Math.min(1, centroid.position.x / bar.width)) * bar.duration)
        }
    }
}
