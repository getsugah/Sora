// Tsutsumi 包 — archives de Sora.
// Trois modes (tsutsumi.mode) : browse (parcourir une archive), here (extraction lancée depuis
// Hako) et compress (création depuis Hako). Contexte C++ : tsutsumi, testFlags.
import QtQuick
import QtQuick.Dialogs
import QtQuick.Window
import Sora.UI

Rectangle {
    id: root
    color: Theme.window
    focus: true

    readonly property bool browsing: tsutsumi.mode === "browse"
    property var selected: []          // chemins dans l'archive
    property int anchor: -1            // début d'une sélection Maj+clic
    property bool entered: false       // contrôle hors écran « enter » déjà fait

    readonly property string windowTitle: browsing ? (tsutsumi.archive ? tsutsumi.title + " — Tsutsumi" : "Tsutsumi")
                                        : tsutsumi.mode === "compress" ? "Compresser — Tsutsumi" : "Extraction — Tsutsumi"
    onWindowTitleChanged: if (Window.window) Window.window.title = windowTitle
    Window.onWindowChanged: if (Window.window) Window.window.title = windowTitle

    function isSelected(path) { return selected.indexOf(path) >= 0 }
    function choose(index, modifiers) {
        const path = tsutsumi.entries[index].path
        if (modifiers & Qt.ControlModifier) {
            selected = isSelected(path) ? selected.filter(p => p !== path) : selected.concat([path])
            anchor = index
        } else if ((modifiers & Qt.ShiftModifier) && anchor >= 0) {
            const from = Math.min(anchor, index), to = Math.max(anchor, index)
            selected = tsutsumi.entries.slice(from, to + 1).map(e => e.path)
        } else {
            selected = [path]
            anchor = index
        }
        list.currentIndex = index
    }
    function activate(index) {
        const entry = tsutsumi.entries[index]
        if (!entry) return
        if (entry.dir) tsutsumi.cd(entry.path)
        else tsutsumi.openEntry(entry.path)
    }
    function glyphFor(entry) {
        if (entry.dir) return "folder"
        const n = entry.name.toLowerCase()
        if (/\.(png|jpe?g|webp|gif|heic|avif|bmp|tiff?|svg)$/.test(n)) return "image"
        if (/\.(mp3|flac|ogg|opus|wav|m4a)$/.test(n)) return "music"
        if (/\.(mp4|mkv|webm|avi|mov)$/.test(n)) return "video"
        return "doc"
    }

    Connections {
        target: tsutsumi
        function onFolderChanged() {
            root.selected = []; root.anchor = -1; list.currentIndex = -1
            // Contrôles hors écran : entrer dans le premier dossier, choisir deux éléments.
            if (testFlags.indexOf("enter") >= 0 && !root.entered && tsutsumi.entries.length && tsutsumi.entries[0].dir) {
                root.entered = true
                Qt.callLater(() => tsutsumi.cd(tsutsumi.entries[0].path))
            } else if (testFlags.indexOf("select") >= 0 && tsutsumi.entries.length > 2) {
                Qt.callLater(() => { root.choose(1, 0); root.choose(2, Qt.ControlModifier) })
            }
        }
        function onFinished(message, created) { toast.show(message, created) }
        function onStateChanged() {
            if (tsutsumi.askPassword) { passwordField.text = ""; passwordField.focusAndSelect() }
        }
    }

    Component.onCompleted: {
        if (!browsing) nameField.focusAndSelect()
    }

    Keys.onPressed: (e) => {
        if (!browsing || tsutsumi.askPassword) return
        const count = tsutsumi.entries.length
        switch (e.key) {
        case Qt.Key_Down: if (count) choose(Math.min(count - 1, list.currentIndex + 1), e.modifiers); break
        case Qt.Key_Up: if (count) choose(Math.max(0, list.currentIndex - 1), e.modifiers); break
        case Qt.Key_Return: case Qt.Key_Enter: if (list.currentIndex >= 0) activate(list.currentIndex); break
        case Qt.Key_Backspace: tsutsumi.up(); break
        case Qt.Key_Left: if (e.modifiers & Qt.AltModifier) tsutsumi.up(); else return; break
        case Qt.Key_A: if (e.modifiers & Qt.ControlModifier) selected = tsutsumi.entries.map(x => x.path); else return; break
        case Qt.Key_O: if (e.modifiers & Qt.ControlModifier) openDialog.open(); else return; break
        case Qt.Key_E: if (e.modifiers & Qt.ControlModifier) tsutsumi.extract(selected, ""); else return; break
        case Qt.Key_Escape: if (menu.visible) menu.visible = false; else selected = []; break
        default: return
        }
        e.accepted = true
    }

    FileDialog {
        id: openDialog
        title: "Ouvrir une archive"
        nameFilters: ["Archives (*.zip *.7z *.rar *.tar *.tar.gz *.tgz *.tar.bz2 *.tar.xz *.txz *.tar.zst *.iso *.deb *.cab *.cpio *.gz *.xz *.bz2 *.zst)", "Tous les fichiers (*)"]
        onAccepted: tsutsumi.open(selectedFile)
    }
    // « Extraire vers… » depuis Hako : dossier choisi avant l'extraction ; abandon = rien.
    function chooseDestination() { destinationDialog.open() }
    FolderDialog {
        id: destinationDialog
        title: "Extraire vers"
        currentFolder: tsutsumi.archive ? "file://" + tsutsumi.archive.substring(0, tsutsumi.archive.lastIndexOf("/")) : ""
        onAccepted: tsutsumi.extractTo(selectedFolder)
        onRejected: Qt.quit()
    }
    FolderDialog {
        id: folderDialog
        title: "Extraire vers"
        onAccepted: tsutsumi.extract(root.selected, selectedFolder)
    }

    // ═══ Parcourir ══════════════════════════════════════════════════════════
    Item {
        id: browser
        visible: root.browsing
        anchors.fill: parent

        Rectangle {
            id: header
            width: parent.width; height: Theme.headerHeight
            color: Theme.window
            z: 2
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
            Row {
                anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter
                spacing: 8
                IconButton {
                    visible: tsutsumi.folder.length > 0
                    icon: "back"; name: "Dossier parent (Retour arrière)"
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: tsutsumi.up()
                }
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    leftPadding: tsutsumi.folder.length > 0 ? 0 : 6
                    Label {
                        text: tsutsumi.archive ? tsutsumi.title : "Tsutsumi"
                        font.pixelSize: Theme.fontTitle; font.weight: Font.DemiBold
                        width: Math.min(implicitWidth, header.width - 330); elide: Text.ElideMiddle
                    }
                    Label {
                        text: tsutsumi.summary
                        visible: text.length > 0
                        font.pixelSize: Theme.fontSmall; color: Theme.textSecondary
                    }
                }
            }
            Row {
                anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
                spacing: 6
                Button {
                    visible: tsutsumi.archive.length > 0 && tsutsumi.summary.length > 0
                    primary: true
                    enabled: !tsutsumi.busy
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.selected.length === 0 ? "Tout extraire"
                        : root.selected.length === 1 ? "Extraire l'élément" : "Extraire " + root.selected.length + " éléments"
                    onClicked: tsutsumi.extract(root.selected, "")
                }
                IconButton { id: moreButton; icon: "more"; name: "Plus"; anchors.verticalCenter: parent.verticalCenter; onClicked: menu.openAt(moreButton) }
            }
        }

        // Fil d'Ariane dans l'archive.
        Rectangle {
            id: crumbs
            anchors.top: header.bottom
            width: parent.width; height: tsutsumi.folder.length > 0 ? 34 : 0
            visible: height > 0
            color: Theme.window
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
            Row {
                x: 14; anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Repeater {
                    model: [tsutsumi.title].concat(tsutsumi.folder.length ? tsutsumi.folder.split("/") : [])
                    Row {
                        required property string modelData
                        required property int index
                        spacing: 4
                        Label { visible: parent.index > 0; text: "›"; color: Theme.textSecondary }
                        Label {
                            text: parent.modelData
                            color: hover.hovered ? Theme.text : Theme.textSecondary
                            font.weight: parent.index === (tsutsumi.folder.length ? tsutsumi.folder.split("/").length : 0) ? Font.DemiBold : Font.Normal
                            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                            TapHandler {
                                onTapped: tsutsumi.cd(tsutsumi.folder.split("/").slice(0, parent.parent.index).join("/"))
                            }
                        }
                    }
                }
            }
        }

        ListView {
            id: list
            anchors { top: crumbs.bottom; left: parent.left; right: parent.right; bottom: parent.bottom
                      topMargin: 6; leftMargin: 8; rightMargin: 8; bottomMargin: status.height + 6 }
            visible: tsutsumi.archive.length > 0 && !tsutsumi.error
            clip: true
            currentIndex: -1
            boundsBehavior: Flickable.StopAtBounds
            model: tsutsumi.entries
            delegate: Rectangle {
                id: row
                required property var modelData
                required property int index
                readonly property bool chosen: root.isSelected(modelData.path)
                width: list.width; height: 36; radius: Theme.radiusControl
                color: chosen ? Theme.selection : rowHover.hovered ? Theme.control : "transparent"
                Glyph {
                    x: 12; anchors.verticalCenter: parent.verticalCenter
                    kind: root.glyphFor(row.modelData)
                    ink: row.modelData.dir ? Theme.accent : Theme.textSecondary
                }
                Label {
                    x: 40; anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 40 - 300
                    elide: Text.ElideMiddle
                    text: row.modelData.name
                    color: row.chosen ? Theme.selectionText : Theme.text
                }
                Label {
                    anchors.right: parent.right; anchors.rightMargin: 180; anchors.verticalCenter: parent.verticalCenter
                    width: 100; horizontalAlignment: Text.AlignRight
                    text: row.modelData.size; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall
                }
                Label {
                    anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
                    width: 150; horizontalAlignment: Text.AlignRight
                    text: row.modelData.date; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall
                }
                HoverHandler { id: rowHover }
                TapHandler {
                    acceptedModifiers: Qt.KeyboardModifierMask
                    onTapped: (point) => root.choose(row.index, point.modifiers)
                    onDoubleTapped: root.activate(row.index)
                }
                // Glisser vers Hako : extraction dans le cache puis glisser-déposer du système.
                DragHandler {
                    id: drag
                    target: null
                    onActiveChanged: if (active) {
                        if (!row.chosen) root.choose(row.index, 0)
                        tsutsumi.dragOut(root.selected)
                    }
                }
            }
            Label {
                anchors.centerIn: parent
                visible: list.count === 0 && !tsutsumi.busy && tsutsumi.summary.length > 0
                text: "Dossier vide"; color: Theme.textSecondary
            }
        }

        // Aucune archive ouverte, ou archive illisible.
        Column {
            anchors.centerIn: parent
            spacing: 14
            visible: !tsutsumi.archive || (tsutsumi.error.length > 0 && !tsutsumi.summary)
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, root.width - 80); wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
                text: tsutsumi.archive ? tsutsumi.error : "Aucune archive ouverte"
                color: tsutsumi.archive ? Theme.danger : Theme.textSecondary
            }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: "Ouvrir une archive…"; onClicked: openDialog.open() }
        }

        // Barre d'état : progression et annulation.
        Rectangle {
            id: status
            anchors.bottom: parent.bottom
            width: parent.width; height: tsutsumi.busy || (tsutsumi.error && tsutsumi.summary) ? 44 : 0
            visible: height > 0
            color: Theme.window
            Rectangle { width: parent.width; height: 1; color: Theme.line }
            Row {
                x: 14; anchors.verticalCenter: parent.verticalCenter
                spacing: 12
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: tsutsumi.busy ? tsutsumi.activity + "…" : tsutsumi.error
                    color: tsutsumi.busy ? Theme.text : Theme.danger
                    width: Math.min(implicitWidth, status.width - 360); elide: Text.ElideRight
                }
                Progress { visible: tsutsumi.busy; width: 200; anchors.verticalCenter: parent.verticalCenter }
            }
            Button {
                anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
                text: tsutsumi.busy ? "Annuler" : "Fermer"
                onClicked: tsutsumi.busy ? tsutsumi.cancel() : tsutsumi.clearError()
            }
        }
    }

    // ═══ Extraction lancée depuis Hako ══════════════════════════════════════
    Column {
        visible: tsutsumi.mode === "here"
        anchors.fill: parent; anchors.margins: 22
        spacing: 12
        Label {
            width: parent.width; elide: Text.ElideMiddle
            text: "Extraction de « " + tsutsumi.title + " »"
            font.pixelSize: Theme.fontTitle; font.weight: Font.DemiBold
        }
        Progress { width: parent.width; visible: !tsutsumi.error }
        Label {
            visible: tsutsumi.error.length > 0
            width: parent.width; wrapMode: Text.Wrap
            text: tsutsumi.error; color: Theme.danger
        }
        Item { width: 1; height: 2 }
        Button {
            anchors.right: parent.right
            text: tsutsumi.error ? "Fermer" : "Annuler"
            onClicked: tsutsumi.error ? Qt.quit() : tsutsumi.cancel()
        }
    }

    // ═══ Compresser (depuis Hako) ═══════════════════════════════════════════
    Item {
        id: compressor
        visible: tsutsumi.mode === "compress"
        anchors.fill: parent; anchors.margins: 22
        readonly property var formats: tsutsumi.sevenZip ? ["zip", "7z", "tar.xz"] : ["zip", "tar.xz"]
        property int format: 0
        readonly property string chosen: formats[format]
        readonly property bool protectable: chosen === "zip" || chosen === "7z"
        function go() {
            if (tsutsumi.busy) return
            tsutsumi.compress(nameField.text, chosen, protectable ? secretField.text : "")
        }
        Column {
            width: parent.width
            spacing: 8
            Label {
                width: parent.width; elide: Text.ElideMiddle
                text: tsutsumi.sources.length === 1 ? tsutsumi.sources[0].split("/").pop()
                                                    : tsutsumi.sources.length + " éléments de « " + tsutsumi.suggestedName + " »"
                font.pixelSize: Theme.fontTitle; font.weight: Font.DemiBold
            }
            Item { width: 1; height: 4 }
            Label { text: "Nom"; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall }
            TextField {
                id: nameField
                width: parent.width
                text: tsutsumi.suggestedName
                onAccepted: compressor.go()
            }
            Item { width: 1; height: 2 }
            Label { text: "Format"; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall }
            Segmented {
                name: "Format"
                options: compressor.formats.map(f => f === "zip" ? "ZIP" : f)
                segmentWidth: 76; height: 28
                currentIndex: compressor.format
                onActivated: (i) => compressor.format = i
            }
            Label {
                width: parent.width; wrapMode: Text.Wrap
                color: Theme.textSecondary; font.pixelSize: Theme.fontSmall
                text: compressor.chosen === "zip" ? "Lisible partout : Windows, macOS, téléphones."
                    : compressor.chosen === "7z" ? "Plus compact. Avec mot de passe, les noms des fichiers sont aussi masqués."
                    : "Format Linux, conserve les droits et les liens."
            }
            Item { width: 1; height: 2; visible: compressor.protectable }
            Label { visible: compressor.protectable; text: "Mot de passe"; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall }
            TextField {
                id: secretField
                visible: compressor.protectable
                width: parent.width
                echoMode: TextInput.Password
                placeholder: "Facultatif"
                onAccepted: compressor.go()
            }
        }
        Label {
            anchors.left: parent.left; anchors.bottom: parent.bottom
            anchors.bottomMargin: 6
            width: parent.width - 220; elide: Text.ElideMiddle
            visible: !tsutsumi.busy
            text: tsutsumi.error ? tsutsumi.error : "→ " + tsutsumi.outputName(nameField.text, compressor.chosen)
            color: tsutsumi.error ? Theme.danger : Theme.textSecondary; font.pixelSize: Theme.fontSmall
        }
        Progress { visible: tsutsumi.busy; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.bottomMargin: 12; width: parent.width - 220 }
        Row {
            anchors.right: parent.right; anchors.bottom: parent.bottom
            spacing: 8
            Button { text: "Annuler"; onClicked: tsutsumi.busy ? tsutsumi.cancel() : Qt.quit() }
            Button { text: "Compresser"; primary: true; enabled: !tsutsumi.busy; onClicked: compressor.go() }
        }
    }

    // ═══ Mot de passe ═══════════════════════════════════════════════════════
    Rectangle {
        anchors.fill: parent
        visible: tsutsumi.askPassword
        color: Theme.scrim
        z: 20
        TapHandler { }   // bloque les clics dessous
        Rectangle {
            anchors.centerIn: parent
            width: Math.min(380, root.width - 32); height: pwColumn.height + 36
            radius: Theme.radiusWindow
            color: Theme.menu; border.color: Theme.menuBorder
            Column {
                id: pwColumn
                x: 18; y: 18; width: parent.width - 36
                spacing: 10
                Label { text: "Mot de passe requis"; font.pixelSize: Theme.fontTitle; font.weight: Font.DemiBold }
                Label {
                    width: parent.width; wrapMode: Text.Wrap
                    text: tsutsumi.wrongPassword ? "Mot de passe incorrect." : "« " + tsutsumi.title + " » est protégée par un mot de passe."
                    color: tsutsumi.wrongPassword ? Theme.danger : Theme.textSecondary
                }
                TextField {
                    id: passwordField
                    width: parent.width
                    echoMode: TextInput.Password
                    onAccepted: if (text.length) tsutsumi.submitPassword(text)
                }
                Row {
                    anchors.right: parent.right
                    spacing: 8
                    Button { text: "Annuler"; onClicked: { tsutsumi.dismissPassword(); if (!root.browsing) Qt.quit() } }
                    Button { text: "Valider"; primary: true; enabled: passwordField.text.length > 0; onClicked: tsutsumi.submitPassword(passwordField.text) }
                }
            }
        }
    }

    // ═══ Menu « Plus » ══════════════════════════════════════════════════════
    Rectangle {
        id: menu
        visible: false
        z: 10
        width: 250; height: menuColumn.height + 12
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
            { text: "Extraire vers…", keys: "", act: () => folderDialog.open(), needs: true },
            { text: "Ouvrir une archive…", keys: "Ctrl+O", act: () => openDialog.open(), needs: false },
            { text: "Afficher dans Hako", keys: "", act: () => tsutsumi.showFolder(tsutsumi.archive), needs: true }
        ]
        Column {
            id: menuColumn
            x: 6; y: 6; width: parent.width - 12
            Repeater {
                model: menu.entries.filter(e => !e.needs || tsutsumi.summary.length > 0)
                Rectangle {
                    required property var modelData
                    width: menuColumn.width; height: 32; radius: 7
                    color: itemHover.hovered ? Theme.selection : "transparent"
                    Label { anchors.left: parent.left; anchors.leftMargin: 12; anchors.verticalCenter: parent.verticalCenter; text: modelData.text }
                    Label { anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
                            text: modelData.keys; color: Theme.textSecondary; font.pixelSize: Theme.fontSmall }
                    HoverHandler { id: itemHover }
                    TapHandler { onTapped: { menu.visible = false; parent.modelData.act() } }
                }
            }
        }
    }
    TapHandler { enabled: menu.visible; onTapped: menu.visible = false }

    // ═══ Message passager ═══════════════════════════════════════════════════
    Rectangle {
        id: toast
        z: 8
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - height - 24
        width: Math.min(toastRow.implicitWidth + 24, root.width - 40); height: 40; radius: 10
        color: Theme.menu
        border.color: Theme.menuBorder
        opacity: 0
        visible: opacity > 0
        property string target: ""
        function show(text, created) {
            toastText.text = text
            target = created
            opacity = 1
            toastTimer.restart()
        }
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
        Timer { id: toastTimer; interval: 6000; onTriggered: toast.opacity = 0 }
        Row {
            id: toastRow
            anchors.centerIn: parent
            spacing: 14
            Label { id: toastText; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideMiddle; width: Math.min(implicitWidth, root.width - 160) }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: "Afficher"; color: Theme.accent; font.weight: Font.DemiBold
                TapHandler { onTapped: { toast.opacity = 0; tsutsumi.showFolder(toast.target) } }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
            }
        }
    }

    // Barre de progression (indéterminée si la taille totale est inconnue).
    component Progress: Rectangle {
        height: 6; radius: 3
        color: Theme.control
        Rectangle {
            id: fill
            height: parent.height; radius: 3; color: Theme.accent
            readonly property bool known: tsutsumi.progress >= 0
            width: known ? Math.max(6, parent.width * Math.min(1, tsutsumi.progress)) : parent.width * 0.3
            Behavior on width { enabled: fill.known; NumberAnimation { duration: 120 } }
            SequentialAnimation on x {
                running: !fill.known && fill.visible
                loops: Animation.Infinite
                NumberAnimation { from: 0; to: fill.parent.width * 0.7; duration: 900; easing.type: Easing.InOutQuad }
                NumberAnimation { from: fill.parent.width * 0.7; to: 0; duration: 900; easing.type: Easing.InOutQuad }
            }
        }
    }
    NavButtons {
        enabled: root.browsing && !tsutsumi.askPassword && !menu.visible
        onBack: tsutsumi.up()
    }
}
