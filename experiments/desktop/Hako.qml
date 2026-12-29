import QtQuick
import QtQml
import Sora.Controls as C
import Sora.UI as S

Rectangle {
    id: root
    required property var browser
    property bool currentPane: true
    onCurrentPaneChanged: if (!currentPane) {
        editing = false
        search.focus = false
    }
    property bool searching: false
    // Intégration à la fenêtre : marge réservée aux boutons de fenêtre, actions d'espace de travail.
    property int headerInset: 0
    property bool splitActive: false
    signal newTabRequested()
    signal splitRequested()
    property alias query: search.text
    readonly property var entries: query.length ? browser.items.filter(item =>
        item.name.toLocaleLowerCase().includes(query.toLocaleLowerCase())) : browser.items
    readonly property bool modalOpen: dialog.visible || menu.visible || trashMenu.visible || more.visible || details.visible || transfer.visible || automation.visible
    readonly property bool inTrash: browser.inTrash
    readonly property string title: inTrash ? "Corbeille" : browser.path === browser.home ? "Accueil" : browser.path.split("/").pop() || "/"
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
    radius: S.Theme.radiusWindow
    color: S.Theme.window
    readonly property bool inHome: browser.path === browser.home || browser.path.startsWith(browser.home + "/")
    readonly property string trail: inHome ? browser.path.slice(browser.home.length) : browser.path
    property int zoom: 52
    property bool editing: false
    property bool leaving: false
    readonly property int side: width < 480 ? 0 : 200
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
    palette.window: S.Theme.card
    palette.windowText: S.Theme.text
    palette.text: S.Theme.text
    palette.buttonText: S.Theme.text
    palette.button: S.Theme.raised
    palette.base: S.Theme.window
    palette.highlight: S.Theme.accent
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
        details.item = chosen
        details.info = {}
        details.open()
        browser.inspect(chosen.target, preview)
    }
    HakoDetails { id: details; browser: root.browser; places: root.placeName }
    HakoAutomation { id: automation; browser: root.browser; places: root.placeName }
    function automate(folder) { automation.openFor(folder, placeName(folder)) }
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
        width: 120; height: 32; color: S.Theme.accent; radius: 9; z: 50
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
            radius: 12; color: S.Theme.menu; border.color: S.Theme.menuBorder
            S.Shadow { anchors.fill: parent; radius: parent.radius }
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
        palette.windowText: caution ? S.Theme.danger : S.Theme.text
        property string glyph: ""
        icon.source: glyph ? "symbols/" + glyph + ".png" : ""
        icon.width: 16; icon.height: 16
        icon.color: caution ? S.Theme.danger : S.Theme.textSecondary
        background: Rectangle {
            radius: 8
            color: option.highlighted ? (option.caution ? S.Theme.dangerSoft : S.Theme.selection) : "transparent"
            Text {
                anchors.right: parent.right; anchors.rightMargin: 11; anchors.verticalCenter: parent.verticalCenter
                text: option.keyHint; font.pixelSize: 11; color: S.Theme.textSecondary
            }
        }
    }
    component Rule: C.MenuSeparator {
        padding: 0; height: visible ? 9 : 0; implicitHeight: visible ? 9 : 0
        contentItem: Item {
            Rectangle { anchors.centerIn: parent; height: 1; width: parent.width - 18; color: S.Theme.line }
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
    // Fichiers locaux d'un glisser venu d'une autre application (Tsutsumi, navigateur…).
    function localPaths(urls) {
        const out = []
        for (const u of urls || []) {
            const t = u.toString()
            if (t.startsWith("file:///")) out.push(decodeURIComponent(t.substring(7)))
        }
        return out
    }
    component Destination: DropArea {
        required property string folder
        anchors.fill: parent
        enabled: !!folder && !browser.busy
        onEntered: drag => {
            if (drag.source && drag.source.paths !== undefined)
                drag.accepted = drag.source.sourcePath !== folder && !drag.source.paths.includes(folder)
            else {
                // Venu d'ailleurs : accepté s'il apporte des fichiers qui ne sont pas déjà ici.
                const paths = root.localPaths(drag.urls)
                drag.accepted = paths.length > 0 && !paths.includes(folder)
                    && !paths.every(p => p.substring(0, p.lastIndexOf("/")) === folder)
                if (drag.accepted) drag.action = Qt.CopyAction
            }
        }
        onDropped: drop => {
            if (drop.source && drop.source.paths !== undefined) {
                drop.source.offer(folder)
                drop.acceptProposedAction()
            } else {
                const paths = root.localPaths(drop.urls)
                if (!paths.length) return
                drop.accept(Qt.CopyAction)
                browser.act("importCopy", paths, folder)
            }
        }
        Rectangle {
            anchors.fill: parent; radius: 8
            color: S.Theme.selection; border.color: S.Theme.accent; border.width: 2
            visible: parent.containsDrag
        }
    }
    function nameOf(target) {
        const item = browser.items.find(i => i.target === target)
        return item ? item.name : target.split("/").pop()
    }
    function placeName(folder) {
        return folder === browser.home ? "Accueil" : folder.startsWith(browser.home + "/") ? "Accueil" + folder.slice(browser.home.length).split("/").join(" › ") : folder
    }
    function contextMenu() { (inTrash ? trashMenu : menu).popup() }
    // Corbeille : restaurer tout de suite ; supprimer ou vider après confirmation.
    function trashRun(action) {
        if (action === "restore") { if (selected.length) browser.trashAction("restore", selected) ; return }
        if (action === "erase" && !selected.length) return
        if (action === "empty" && !browser.items.length) return
        dialog.action = action
        dialog.targets = action === "empty" ? browser.items.map(item => item.target) : selected.slice()
        dialog.open()
    }
    function run(action) {
        if (inTrash && action !== "copy") {
            if (action === "trash") trashRun("erase")
            return
        }
        if (action === "open" && selected.length === 1) browser.activate(selected[0])
        else if (action === "mkdir" || action === "rename" || action === "trash" || action === "delete") {
            if (action === "rename" && selected.length !== 1) return
            dialog.action = action
            dialog.targets = selected.slice()
            field.text = action === "rename" ? selected[0].split("/").pop() : "Nouveau dossier"
            dialog.open()
        } else browser.act(action, selected, "")
    }
    Connections {
        target: browser
        function onDragOutDone() { root.leaving = false }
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
        function onNotice(text) {
            dialog.action = "info"
            dialog.reason = text
            dialog.open()
        }
        function onConfirmRun(target) {
            dialog.action = "run"
            dialog.targets = [target]
            dialog.reason = "« " + target.split("/").pop() + " » vient de l’extérieur. "
                + "Autoriser son exécution et le lancer ? N’acceptez que pour un programme de confiance."
            dialog.open()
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
        // Envoi avec Hashi : une entrée par ordinateur de confiance, lue à chaque ouverture.
        property var sendItems: []
        onAboutToShow: sendItems = menu.empty ? [] : browser.sendTargets()
        Instantiator {
            model: menu.sendItems
            delegate: Option {
                required property var modelData
                text: modelData.label.startsWith("Envoyer") ? modelData.label : "Envoyer à " + modelData.label
                glyph: "document-send-symbolic"
                onTriggered: browser.send(modelData.exec, root.selected)
            }
            onObjectAdded: (index, object) => {
                // Section propre entre deux séparateurs, dans l'ordre de Hashi.
                let anchor = 0
                while (anchor < menu.count && menu.itemAt(anchor) !== sendEnd) anchor++
                menu.insertItem(anchor, object)
            }
            onObjectRemoved: (index, object) => menu.removeItem(object)
        }
        Option { visible: menu.single; text: root.chosen && root.chosen.appimage ? "Lancer" : "Ouvrir"; keyHint: "Entrée"; glyph: root.chosen && root.chosen.appimage ? "application-x-executable-symbolic" : "document-open-symbolic"; onTriggered: root.run("open") }
        Option { visible: menu.single; text: "Aperçu"; keyHint: "Espace"; glyph: "document-print-preview-symbolic"; onTriggered: root.inspect(true) }
        Option {
            text: "Ajouter aux applications"; glyph: "view-app-grid-symbolic"
            visible: menu.single && !!root.chosen.appimage
            onTriggered: browser.integrate(root.chosen.target)
        }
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
        Option {
            visible: menu.single && !!root.chosen.archive
            text: "Extraire ici"; glyph: "archive-extract-symbolic"
            onTriggered: browser.archive("extract-here", [root.chosen.target])
        }
        Option {
            visible: menu.single && !!root.chosen.archive
            text: "Extraire dans un dossier"; glyph: "folder-new-symbolic"
            onTriggered: browser.archive("extract-folder", [root.chosen.target])
        }
        Option {
            visible: menu.single && !!root.chosen.archive
            text: "Extraire vers…"; glyph: "document-send-symbolic"
            onTriggered: browser.archive("extract-to", [root.chosen.target])
        }
        Option {
            visible: !menu.empty
            text: "Compresser…"; glyph: "package-x-generic-symbolic"
            onTriggered: browser.archive("compress", root.selected)
        }
        Rule { visible: menu.single || menu.empty || menu.sendItems.length > 0 }
        Rule { id: sendEnd; visible: menu.sendItems.length > 0 }
        Option { visible: !menu.empty; text: "Copier"; keyHint: "Ctrl+C"; glyph: "edit-copy-symbolic"; onTriggered: root.run("copy") }
        Option { visible: !menu.empty; text: "Couper"; keyHint: "Ctrl+X"; glyph: "edit-cut-symbolic"; onTriggered: root.run("cut") }
        Option { visible: menu.empty; text: "Coller"; keyHint: "Ctrl+V"; glyph: "edit-paste-symbolic"; onTriggered: root.run("paste") }
        Option { visible: menu.empty; text: "Nouveau dossier"; keyHint: "Ctrl+Maj+N"; glyph: "folder-new-symbolic"; onTriggered: root.run("mkdir") }
        Option { visible: menu.empty; text: "Actualiser"; keyHint: "F5"; glyph: "view-refresh-symbolic"; onTriggered: browser.refresh() }
        Option { visible: menu.empty; text: "Afficher les fichiers cachés"; keyHint: browser.showHidden ? "✓" : "Ctrl+H"; glyph: "view-reveal-symbolic"; onTriggered: browser.showHidden = !browser.showHidden }
        Option {
            readonly property string folder: root.chosen && root.chosen.folder ? root.chosen.target : browser.path
            visible: (menu.empty || !!(root.chosen && root.chosen.folder)) && browser.terminalAvailable()
            text: "Ouvrir un terminal ici"; glyph: "utilities-terminal-symbolic"
            onTriggered: browser.openTerminal(folder)
        }
        Option { visible: menu.single; text: "Renommer"; keyHint: "F2"; glyph: "document-edit-symbolic"; onTriggered: root.run("rename") }
        Option {
            readonly property string folder: root.chosen && root.chosen.folder ? root.chosen.target : browser.path
            visible: browser.automation && (menu.empty || (menu.single && !!root.chosen.folder))
            text: browser.automated.includes(folder) ? "Action automatique (active)…" : "Action automatique…"
            glyph: "preferences-system-symbolic"
            onTriggered: root.automate(folder)
        }
        Rule { visible: !menu.empty }
        Option { visible: menu.single; text: "Propriétés"; keyHint: "Alt+Entrée"; glyph: "document-properties-symbolic"; onTriggered: root.inspect(false) }
        Option { visible: !menu.empty; text: "Mettre à la corbeille"; keyHint: "Suppr"; caution: true; glyph: "user-trash-symbolic"; onTriggered: root.run("trash") }
        Option { visible: !menu.empty; text: "Supprimer définitivement"; keyHint: "Maj+Suppr"; caution: true; glyph: "edit-delete-symbolic"; onTriggered: root.run("delete") }
    }
    HakoMenu {
        id: trashMenu
        readonly property bool empty: !root.selected.length
        Option { visible: !trashMenu.empty; text: "Restaurer"; glyph: "edit-undo-symbolic"; onTriggered: root.trashRun("restore") }
        Option { visible: !trashMenu.empty; text: "Copier"; keyHint: "Ctrl+C"; glyph: "edit-copy-symbolic"; onTriggered: root.run("copy") }
        Option { visible: !!root.chosen; text: "Propriétés"; keyHint: "Alt+Entrée"; glyph: "document-properties-symbolic"; onTriggered: root.inspect(false) }
        Rule { visible: !trashMenu.empty }
        Option { visible: !trashMenu.empty; text: "Supprimer définitivement"; keyHint: "Suppr"; caution: true; glyph: "edit-delete-symbolic"; onTriggered: root.trashRun("erase") }
        Option { visible: trashMenu.empty; text: "Vider la corbeille"; caution: true; glyph: "user-trash-symbolic"; enabled: browser.items.length > 0; onTriggered: root.trashRun("empty") }
    }
    HakoMenu {
        id: more
        Option { visible: !root.inTrash; text: "Nouveau dossier"; keyHint: "Ctrl+Maj+N"; glyph: "folder-new-symbolic"; enabled: visible && !browser.busy; onTriggered: root.run("mkdir") }
        Option { text: "Nouvel onglet"; keyHint: "Ctrl+T"; glyph: "document-open-symbolic"; onTriggered: root.newTabRequested() }
        Option { text: root.splitActive ? "Un seul panneau" : "Deux panneaux"; keyHint: "F3"; glyph: "edit-paste-symbolic"; onTriggered: root.splitRequested() }
        Rule {}
        Option { text: root.favorites.includes(browser.path) ? "Retirer des favoris" : "Ajouter aux favoris"; keyHint: "Ctrl+D"; glyph: "bookmark-new-symbolic"; onTriggered: root.bookmark(browser.path) }
        Option { text: "Modifier l’adresse"; keyHint: "Ctrl+L"; glyph: "document-edit-symbolic"; onTriggered: root.edit() }
        Option {
            visible: browser.automation && !root.inTrash
            text: browser.automated.includes(browser.path) ? "Action automatique (active)…" : "Action automatique…"
            glyph: "preferences-system-symbolic"; onTriggered: root.automate(browser.path)
        }
        Option { text: "Actualiser"; keyHint: "F5"; glyph: "view-refresh-symbolic"; onTriggered: browser.refresh() }
        Rule {}
        Option { text: "Afficher les fichiers cachés"; keyHint: browser.showHidden ? "✓" : "Ctrl+H"; glyph: "view-reveal-symbolic"; onTriggered: browser.showHidden = !browser.showHidden }
        Option { visible: root.inTrash; text: "Vider la corbeille"; caution: true; glyph: "user-trash-symbolic"; enabled: visible && browser.items.length > 0; onTriggered: root.trashRun("empty") }
    }
    // Boîte de confirmation, de saisie ou d'erreur, aux couleurs de Sora (le style Qt de base
    // donnait un fond blanc sous un texte clair, illisible en thème sombre).
    C.Dialog {
        id: dialog
        property string action
        property string reason
        property var targets: []
        readonly property bool naming: action === "rename" || action === "mkdir"
        readonly property bool single: action === "error" || action === "info"
        anchors.centerIn: parent
        width: Math.min(400, root.width - 16)
        modal: true; focus: true
        padding: 20; topPadding: 4
        title: action === "error" ? "Opération interrompue" : action === "info" ? "Applications"
               : action === "run" ? "Lancer ce programme ?" : action === "rename" ? "Renommer"
               : action === "trash" ? "Mettre à la corbeille ?" : action === "erase" || action === "delete" ? "Supprimer définitivement ?"
               : action === "empty" ? "Vider la corbeille ?" : "Créer un dossier"
        background: Rectangle {
            color: S.Theme.window; radius: S.Theme.radiusWindow; border.color: S.Theme.border
        }
        C.Overlay.modal: Rectangle { color: S.Theme.scrim }
        header: Text {
            text: dialog.title; padding: 20; bottomPadding: 8; elide: Text.ElideRight
            font.family: S.Theme.font
            font.pixelSize: S.Theme.fontBody + 1; font.weight: Font.DemiBold; color: S.Theme.text
        }
        contentItem: Column {
            id: dialogBody
            Keys.onReturnPressed: dialog.accept()
            Keys.onEnterPressed: dialog.accept()
            S.TextField {
                id: field
                width: parent.width; visible: dialog.naming
                onAccepted: dialog.accept()
            }
            Text {
                visible: !dialog.naming; width: parent.width; wrapMode: Text.Wrap
                color: S.Theme.text; textFormat: Text.PlainText
                font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                text: ["error", "info", "run"].includes(dialog.action) ? dialog.reason
                      : (dialog.targets.length === 1 ? root.nameOf(dialog.targets[0]) : dialog.targets.length + " éléments")
                        + (dialog.action === "erase" || dialog.action === "empty" || dialog.action === "delete" ? "\nCette action est irréversible." : "")
            }
        }
        footer: Item {
            implicitHeight: 64
            Row {
                anchors.right: parent.right; anchors.rightMargin: 20; anchors.verticalCenter: parent.verticalCenter
                spacing: 8
                S.Button { visible: !dialog.single; text: "Annuler"; onClicked: dialog.reject() }
                S.Button {
                    primary: true
                    text: dialog.single ? "OK" : dialog.action === "trash" ? "Mettre à la corbeille"
                        : dialog.action === "erase" || dialog.action === "delete" ? "Supprimer" : dialog.action === "empty" ? "Vider"
                        : dialog.action === "run" ? "Lancer" : dialog.action === "rename" ? "Renommer" : "Créer"
                    onClicked: dialog.accept()
                }
            }
        }
        onOpened: if (naming) field.focusAndSelect(); else dialogBody.forceActiveFocus()
        onAccepted: {
            if (action === "run") browser.allowRun(targets[0])
            else if (action === "erase" || action === "empty" || action === "delete") browser.trashAction(action, action === "empty" ? [] : targets)
            else if (action !== "error" && action !== "info") browser.act(action, targets, field.text)
        }
    }
    Shortcut { enabled: root.available; sequence: "Ctrl+L"; onActivated: root.edit() }
    Shortcut { enabled: root.available; sequence: "Alt+Left"; onActivated: browser.move(-1) }
    Shortcut { enabled: root.available; sequence: "Alt+Right"; onActivated: browser.move(1) }
    Shortcut { enabled: root.available && !root.inTrash; sequence: "Alt+Up"; onActivated: browser.open("..") }
    Shortcut { enabled: root.available; sequence: "F5"; onActivated: browser.refresh() }

    Shortcut { enabled: root.available; sequence: "Ctrl+A"; onActivated: root.selected = root.entries.map(item => item.target) }
    Shortcut { enabled: root.available; sequence: "Ctrl+C"; onActivated: root.run("copy") }
    Shortcut { enabled: root.available; sequence: "Ctrl+X"; onActivated: root.run("cut") }
    Shortcut { enabled: root.available; sequence: "Ctrl+H"; onActivated: browser.showHidden = !browser.showHidden }
    Shortcut { enabled: root.available; sequence: "Ctrl+V"; onActivated: root.run("paste") }
    Shortcut { enabled: root.available; sequence: "Ctrl+Shift+N"; onActivated: root.run("mkdir") }
    Shortcut { enabled: root.available; sequence: "F2"; onActivated: root.run("rename") }
    Shortcut { enabled: root.available; sequence: "Return"; onActivated: root.run("open") }
    Shortcut { enabled: root.available && root.selected.length > 0; sequence: "Delete"; onActivated: root.run("trash") }
    // Dans la corbeille, Maj+Suppr fait comme Suppr (suppression définitive).
    Shortcut { enabled: root.available && root.selected.length > 0; sequence: "Shift+Delete"; onActivated: root.run(root.inTrash ? "trash" : "delete") }
    Shortcut { enabled: root.available; sequence: "Escape"; onActivated: root.searching ? root.clearSearch() : root.selected = [] }
    component Label: Text {
        color: S.Theme.text
        font.family: S.Theme.font
        font.pixelSize: S.Theme.fontBody
        textFormat: Text.PlainText
        elide: Text.ElideRight
        anchors.verticalCenter: parent.verticalCenter
    }
    // Pictogramme Sora correspondant à une icône d'emplacement freedesktop.
    function glyphFor(icon) {
        if (!icon) return "folder"
        if (icon.includes("home")) return "home"
        if (icon.includes("desktop")) return "desktop"
        if (icon.includes("document")) return "doc"
        if (icon.includes("download")) return "download"
        if (icon.includes("picture") || icon.includes("image")) return "image"
        if (icon.includes("music") || icon.includes("audio")) return "music"
        if (icon.includes("video")) return "video"
        if (icon.includes("trash")) return "trash"
        if (icon.includes("phone") || icon.includes("mtp")) return "phone"
        if (icon.includes("network") || icon.includes("server") || icon.includes("share")) return "network"
        if (icon.includes("removable")) return "usb"
        if (icon.includes("drive") || icon.includes("media") || icon.includes("disk")) return "drive"
        return "folder"
    }

    // ----- Barre latérale, pleine hauteur -----
    Rectangle {
        id: sidebar
        visible: root.side > 0
        width: root.side; height: parent.height; radius: root.radius
        color: S.Theme.sidebar
        Rectangle { anchors.right: parent.right; width: root.radius; height: parent.height; color: S.Theme.sidebar }
        Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: S.Theme.sideEdge }
        // Zone de déplacement de la fenêtre au-dessus des emplacements.
        MouseArea {
            width: parent.width; height: 44
            onPressed: if (root.Window.window) root.Window.window.startSystemMove()
        }
        ListView {
            x: 10; y: 44; width: parent.width - 20; height: parent.height - y - 8
            clip: true; spacing: 1
            model: {
                const places = browser.places.slice()
                const pinned = root.favorites.map(path => ({
                    label: path.split("/").pop() || "/", target: path, icon: "folder", pinned: true
                }))
                places.splice(2, 0, ...pinned)
                return places.filter(item => item.pinned || !root.favorites.includes(item.target))
            }
            delegate: Item {
                required property var modelData
                readonly property bool heading: !modelData.icon
                width: ListView.view.width
                height: heading ? 26 : S.Theme.sidebarItemHeight
                S.SidebarHeading { visible: parent.heading; text: parent.modelData.label }
                S.SidebarItem {
                    id: place
                    visible: !parent.heading
                    width: parent.width
                    icon: root.glyphFor(parent.modelData.icon)
                    label: parent.modelData.label
                    dim: (!parent.modelData.target && !parent.modelData.volume) || browser.busy
                    selected: !!parent.modelData.target && parent.modelData.target === browser.path
                    muted: !root.currentPane
                    // Volume démonté : monté au clic (mot de passe demandé pour un disque interne).
                    onClicked: parent.modelData.volume ? browser.openVolume(parent.modelData.volume)
                                                       : browser.open(parent.modelData.target)
                    S.IconButton {
                        visible: !!parent.parent.modelData.pinned
                        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                        width: 24; height: 24; icon: "close"; name: "Retirer des favoris"
                        onClicked: root.bookmark(parent.parent.modelData.target)
                    }
                    S.IconButton {
                        visible: !!parent.parent.modelData.removable
                        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                        width: 24; height: 24; icon: "eject"; name: "Éjecter"
                        onClicked: browser.ejectVolume(parent.parent.modelData.volume)
                    }
                }
                Destination { folder: parent.heading ? "" : parent.modelData.target }
            }
        }
    }

    // ----- Barre unifiée : navigation, emplacement, affichage, recherche, menu -----
    Item {
        id: header
        x: root.side; width: parent.width - x; height: S.Theme.headerHeight
        MouseArea {
            anchors.fill: parent
            onPressed: if (root.Window.window) root.Window.window.startSystemMove()
            onDoubleClicked: {
                const w = root.Window.window
                if (w) w.visibility === Window.Maximized ? w.showNormal() : w.showMaximized()
            }
        }
        Row {
            id: nav
            x: 12; anchors.verticalCenter: parent.verticalCenter; spacing: 2
            S.IconButton { icon: "back"; name: "Précédent (Alt+Gauche)"; enabled: browser.back && !browser.busy; onClicked: browser.move(-1) }
            S.IconButton { icon: "fwd"; name: "Suivant (Alt+Droite)"; enabled: browser.forward && !browser.busy; onClicked: browser.move(1) }
            S.IconButton { icon: "up"; name: "Dossier parent (Alt+Haut)"; enabled: browser.path !== "/" && !root.inTrash && !browser.busy; onClicked: browser.open("..") }
        }
        // Emplacement : fil d'Ariane, modifiable au clic dans le vide ou avec Ctrl+L.
        Rectangle {
            id: location
            x: nav.x + nav.width + 8; anchors.verticalCenter: parent.verticalCenter
            width: tools.x - x - 10; height: 32; radius: S.Theme.radiusControl
            color: root.editing ? S.Theme.control : "transparent"
            border.color: root.editing ? S.Theme.accent : "transparent"
            MouseArea { anchors.fill: parent; onClicked: root.edit() }
            Flickable {
                visible: !root.editing
                width: parent.width; height: parent.height
                clip: true; contentWidth: crumbs.width
                function showEnd() { contentX = Math.max(0, contentWidth - width) }
                onContentWidthChanged: showEnd()
                onWidthChanged: showEnd()
                Row {
                    id: crumbs
                    height: parent.height
                    Repeater {
                        model: root.inTrash || root.trail === "/" ? [""] : root.trail.split("/")
                        Rectangle {
                            required property int index
                            required property string modelData
                            readonly property bool last: index === (root.inTrash || root.trail === "/" ? 0 : root.trail.split("/").length - 1)
                            width: crumb.width + 14; height: 32; radius: S.Theme.radiusControl
                            color: over.hovered && !last ? S.Theme.control : "transparent"
                            Label {
                                id: crumb; x: 7
                                text: root.inTrash ? "Corbeille" : (parent.index ? "›  " : "") + (parent.index ? parent.modelData : root.inHome ? "Accueil" : "/")
                                font.pixelSize: parent.last ? S.Theme.fontTitle : S.Theme.fontBody
                                font.weight: parent.last ? Font.DemiBold : Font.Normal
                                color: parent.last ? S.Theme.text : S.Theme.textSecondary
                            }
                            HoverHandler { id: over; cursorShape: parent.last ? Qt.ArrowCursor : Qt.PointingHandCursor }
                            TapHandler { onTapped: parent.last ? root.edit() : browser.open(root.crumbPath(parent.index)) }
                        }
                    }
                }
            }
            TextInput {
                id: input
                visible: root.editing
                x: 10; width: parent.width - 20; clip: true
                anchors.verticalCenter: parent.verticalCenter
                color: S.Theme.text; font.family: S.Theme.font; font.pixelSize: 14; selectByMouse: true
                selectionColor: S.Theme.accent
                onActiveFocusChanged: if (!activeFocus) root.editing = false
                Keys.onEscapePressed: root.editing = false
                onAccepted: { root.editing = false; browser.open(text) }
            }
        }
        Row {
            id: tools
            anchors.right: parent.right; anchors.rightMargin: 12 + root.headerInset
            anchors.verticalCenter: parent.verticalCenter; spacing: 4
            Rectangle {
                width: 62; height: 28; radius: S.Theme.radiusControl; color: S.Theme.control
                anchors.verticalCenter: parent.verticalCenter
                Rectangle {
                    x: root.listMode ? 32 : 2; y: 2; width: 28; height: 24; radius: S.Theme.radiusControl - 1
                    color: S.Theme.raised; border.color: S.Theme.line
                    Behavior on x { NumberAnimation { duration: S.Theme.durationNormal; easing.type: Easing.OutCubic } }
                }
                S.IconButton { x: 2; y: 2; width: 28; height: 24; icon: "grid"; name: "Affichage en grille"; color: "transparent"; onClicked: root.listMode = false }
                S.IconButton { x: 32; y: 2; width: 28; height: 24; icon: "list"; name: "Affichage en liste"; color: "transparent"; onClicked: root.listMode = true }
            }
            S.IconButton { icon: "search"; name: "Rechercher dans ce dossier (Ctrl+F)"; onClicked: root.searching ? root.clearSearch() : root.find() }
            S.IconButton { id: moreButton; icon: "more"; name: "Plus d’actions"; onClicked: more.popup(moreButton, moreButton.width - more.width, moreButton.height + 4) }
        }
    }

    // ----- Corbeille : actions toujours visibles, sans menu ni raccourci à connaître -----
    Item {
        id: trashBar
        x: root.side; y: header.height
        width: root.width - x; height: root.inTrash ? 46 : 0
        visible: root.inTrash
        Rectangle {
            anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14; anchors.bottomMargin: 6
            radius: S.Theme.radiusCard; color: S.Theme.card
            Label {
                x: 14; width: parent.width - trashButtons.width - 40
                text: !browser.items.length ? "La corbeille est vide."
                    : root.selected.length ? (root.selected.length === 1 ? "1 élément choisi" : root.selected.length + " éléments choisis")
                    : "Choisissez des éléments."
                color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall
            }
            Row {
                id: trashButtons
                anchors.right: parent.right; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter
                spacing: 6
                S.Button { text: "Restaurer"; enabled: root.selected.length > 0 && !browser.busy; onClicked: root.trashRun("restore") }
                S.Button { text: "Supprimer définitivement"; enabled: root.selected.length > 0 && !browser.busy; onClicked: root.trashRun("erase") }
                S.Button { text: "Vider la corbeille"; enabled: browser.items.length > 0 && !browser.busy; onClicked: root.trashRun("empty") }
            }
        }
    }

    // ----- Recherche, sous la barre, seulement quand elle est ouverte -----
    Rectangle {
        id: searchRow
        x: root.side + 14; y: header.height + trashBar.height
        width: root.width - x - 14; height: root.searching ? 34 : 0
        visible: root.searching
        radius: S.Theme.radiusControl; color: S.Theme.control; border.color: S.Theme.accent
        S.Glyph { x: 10; anchors.verticalCenter: parent.verticalCenter; kind: "search" }
        TextInput {
            id: search
            x: 34; width: parent.width - 70; clip: true; selectByMouse: true
            anchors.verticalCenter: parent.verticalCenter
            color: S.Theme.text; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
            selectionColor: S.Theme.accent
            Keys.onEscapePressed: root.clearSearch()
            onAccepted: {
                focus = false
                if (root.entries.length === 1) root.selected = [root.entries[0].target]
            }
        }
        Label { x: 34; visible: !search.text; text: "Rechercher dans ce dossier"; color: S.Theme.textDisabled }
        S.IconButton { anchors.right: parent.right; anchors.rightMargin: 3; anchors.verticalCenter: parent.verticalCenter
                       width: 26; height: 26; icon: "close"; name: "Fermer la recherche"; onClicked: root.clearSearch() }
    }

    // ----- Contenu -----
    Item {
        x: root.side; y: searchRow.y + searchRow.height + (root.searching ? 8 : 0)
        width: parent.width - x; height: parent.height - y
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: mouse => {
                root.selected = []
                if (mouse.button === Qt.RightButton) root.contextMenu()
            }
        }
        Destination { folder: browser.path }
        GridView {
            id: grid
            anchors.fill: parent; anchors.margins: 12; anchors.topMargin: 4; anchors.bottomMargin: 34 + transfersPanel.height
            clip: true
            cellWidth: root.listMode ? width : width / Math.max(1, Math.floor(width / (root.zoom + 62)))
            cellHeight: root.listMode ? root.iconSize + 14 : root.zoom + 42
            model: root.entries
            WheelHandler {
                target: null
                acceptedModifiers: Qt.ControlModifier
                onWheel: event => {
                    event.accepted = true
                    root.wheelZoom(event.angleDelta.y, event.pixelDelta.y)
                }
            }
            // Sélection au cadre : glisser depuis un espace vide trace un rectangle et choisit
            // les éléments touchés (Ctrl ou Maj : ajoutés à la sélection en cours). Un simple
            // clic dans le vide désélectionne ; clic droit : menu du dossier. Sous les éléments
            // (z: -1), qui gardent leur clic et leur glisser-déposer.
            MouseArea {
                id: lasso
                parent: grid.contentItem  // sinon enfant de la vue, sous son contenu
                z: -1
                x: grid.originX; y: grid.originY
                width: Math.max(grid.width, grid.contentWidth)
                height: Math.max(grid.height, grid.contentHeight + grid.cellHeight)
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                preventStealing: true
                property point start
                property point end
                property bool active: false
                property var base: []
                onPressed: mouse => {
                    search.focus = false
                    root.editing = false
                    start = end = Qt.point(mouse.x, mouse.y)
                    active = false
                    base = (mouse.modifiers & (Qt.ControlModifier | Qt.ShiftModifier)) ? root.selected.slice() : []
                }
                onPositionChanged: mouse => {
                    if (!(mouse.buttons & Qt.LeftButton)) return
                    end = Qt.point(mouse.x, mouse.y)
                    if (!active && Math.abs(end.x - start.x) + Math.abs(end.y - start.y) < 6) return
                    active = true
                    pick()
                    scroller.running = true
                }
                onReleased: mouse => {
                    scroller.running = false
                    if (active) { active = false; return }
                    if (mouse.button === Qt.RightButton) {
                        root.selected = []
                        root.contextMenu()
                    } else if (!(mouse.modifiers & (Qt.ControlModifier | Qt.ShiftModifier))) root.selected = []
                }
                onCanceled: { active = false; scroller.running = false }
                function pick() {
                    const left = Math.min(start.x, end.x) + x, right = Math.max(start.x, end.x) + x
                    const top = Math.min(start.y, end.y) + y, bottom = Math.max(start.y, end.y) + y
                    const columns = Math.max(1, Math.floor(grid.width / grid.cellWidth + 0.001))
                    const hits = []
                    for (let i = 0; i < root.entries.length; ++i) {
                        const cx = (i % columns) * grid.cellWidth, cy = Math.floor(i / columns) * grid.cellHeight
                        if (cx < right && cx + grid.cellWidth > left && cy < bottom && cy + grid.cellHeight > top)
                            hits.push(root.entries[i].target)
                    }
                    root.selected = base.concat(hits.filter(t => !base.includes(t)))
                }
                // Défilement quand le pointeur s'approche du haut ou du bas pendant le tracé.
                Timer {
                    id: scroller
                    interval: 30; repeat: true
                    onTriggered: {
                        const pointer = lasso.end.y + lasso.y - grid.contentY
                        const step = pointer < 24 ? -12 : pointer > grid.height - 24 ? 12 : 0
                        if (!step) return
                        const top = grid.originY, bottom = grid.originY + Math.max(0, grid.contentHeight - grid.height)
                        const next = Math.max(top, Math.min(bottom, grid.contentY + step))
                        if (next === grid.contentY) return
                        lasso.end = Qt.point(lasso.end.x, lasso.end.y + next - grid.contentY)
                        grid.contentY = next
                        lasso.pick()
                    }
                }
            }
            // Le cadre, au-dessus des éléments.
            Rectangle {
                parent: grid.contentItem
                visible: lasso.active
                z: 100
                x: lasso.x + Math.min(lasso.start.x, lasso.end.x); y: lasso.y + Math.min(lasso.start.y, lasso.end.y)
                width: Math.abs(lasso.end.x - lasso.start.x); height: Math.abs(lasso.end.y - lasso.start.y)
                color: Qt.rgba(S.Theme.accent.r, S.Theme.accent.g, S.Theme.accent.b, .18)
                border.color: S.Theme.accent; border.width: 1
                radius: 3
            }
            delegate: Rectangle {
                required property var modelData
                required property int index
                readonly property bool chosen: root.selected.includes(modelData.target)
                width: grid.cellWidth; height: grid.cellHeight; radius: S.Theme.radiusCard
                color: chosen ? (root.currentPane ? S.Theme.selection : S.Theme.control) : hit.containsMouse ? S.Theme.control : "transparent"
                Item {
                    width: root.iconSize; height: width; y: root.listMode ? 7 : 9; x: root.listMode ? 9 : (parent.width-width)/2
                    visible: modelData.folder
                    opacity: modelData.hidden ? .5 : 1
                    Rectangle {
                        y: parent.height * .12; width: parent.width * .45; height: parent.height * .36
                        radius: width * .16; color: "#5b93c3"  // fixe : dessin du dossier
                    }
                    Rectangle {
                        y: parent.height * .2; width: parent.width; height: parent.height * .68
                        radius: width * .09
                        gradient: Gradient {
                            GradientStop { position: 0; color: "#9dcdf0" }  // fixe : dessin du dossier
                            GradientStop { position: 1; color: "#5f9ccc" }  // fixe : dessin du dossier
                        }
                        Rectangle { y: 1; width: parent.width; height: 1; color: "#66ffffff" }  // fixe : dessin du dossier
                        // Dossier personnel connu : son pictogramme sur la face avant.
                        // Dossier automatisé (Karakuri) : pastille en bas à droite.
                        Rectangle {
                            visible: browser.automated.includes(modelData.target)
                            width: Math.max(13, parent.width * .4); height: width; radius: width / 2
                            anchors.right: parent.right; anchors.bottom: parent.bottom
                            anchors.rightMargin: -width * .18; anchors.bottomMargin: -width * .18
                            color: S.Theme.window; border.color: S.Theme.line
                            S.Glyph { anchors.centerIn: parent; width: parent.width * .6; height: width; kind: "tool"; ink: S.Theme.text }
                        }
                        S.Glyph {
                            visible: !!modelData.place && root.iconSize >= 28
                            anchors.centerIn: parent; anchors.verticalCenterOffset: parent.height * .04
                            width: parent.width * .42; height: width
                            kind: modelData.place || ""; ink: "#2f5f8a"  // fixe : pictogramme sur le dossier
                        }
                    }
                }
                // Fichier sans aperçu : icône de sa famille (vidéo, archive, ISO, présentation…).
                FileIcon {
                    visible: !modelData.folder && !modelData.preview.toString()
                    opacity: modelData.hidden ? .5 : 1
                    width: root.iconSize; height: width
                    y: root.listMode ? 7 : 9; x: root.listMode ? 9 : (parent.width-width)/2
                    kind: modelData.kind || "file"; extension: root.listMode ? "" : (modelData.extension || "")
                }
                Image {
                    id: thumb
                    visible: !modelData.folder && !!modelData.preview.toString()
                    opacity: modelData.hidden ? .5 : 1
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
                    anchors.verticalCenterOffset: root.listMode ? 0 : root.zoom / 2 + 6
                    x: root.listMode ? root.iconSize + 22 : 4
                    width: parent.width - x - (root.listMode ? 110 : 4)
                    horizontalAlignment: root.listMode ? Text.AlignLeft : Text.AlignHCenter
                    text: modelData.name
                    opacity: modelData.hidden ? .6 : 1
                    color: parent.chosen && root.currentPane ? S.Theme.selectionText : S.Theme.text
                    font.weight: parent.chosen ? Font.Medium : Font.Normal
                }
                Label {
                    visible: root.listMode; x: parent.width - 105; width: 94
                    horizontalAlignment: Text.AlignRight; font.pixelSize: S.Theme.fontSmall
                    text: modelData.size; color: S.Theme.textSecondary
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
                    onCentroidChanged: {
                        if (!active || root.leaving) return
                        positionGhost()
                        // Sorti de la fenêtre : le glisser passe au système, les autres
                        // applications reçoivent les fichiers.
                        const w = root.Window.window
                        const scene = centroid.scenePosition
                        if (ghost.Drag.active && w && (scene.x < 0 || scene.y < 0 || scene.x >= w.width || scene.y >= w.height)) {
                            root.leaving = true
                            ghost.Drag.cancel()
                            browser.dragOut(ghost.paths)
                        }
                    }
                    onActiveChanged: {
                        if (root.leaving) return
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
                            root.contextMenu()
                        } else {
                            root.select(index, mouse.modifiers)
                            // Corbeille : un clic choisit seulement (rien ne s'ouvre depuis la corbeille).
                            if (!mouse.modifiers && browser.singleClick() && !root.inTrash) browser.activate(modelData.target)
                        }
                    }
                    onDoubleClicked: mouse => {
                        if (mouse.button === Qt.LeftButton && !mouse.modifiers && !browser.singleClick() && !root.inTrash) browser.activate(modelData.target)
                    }
                }
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !grid.count && !browser.busy && !browser.message
                text: root.query ? "Aucun résultat" : root.inTrash ? "Corbeille vide" : "Dossier vide"; color: S.Theme.textSecondary
            }
        }
        // Transferts en cours ou en attente : progression, temps restant, annulation.
        Column {
            id: transfersPanel
            anchors.bottom: statusBar.top
            width: parent.width
            visible: root.currentPane || !root.splitActive
            Repeater {
                model: transfersPanel.visible ? browser.transfers.jobs : []
                Item {
                    id: job
                    required property var modelData
                    width: transfersPanel.width; height: 48
                    Rectangle { width: parent.width; height: 1; color: S.Theme.line }
                    Label {
                        x: 16; y: 8; width: parent.width - detail.implicitWidth - 84; elide: Text.ElideMiddle
                        text: job.modelData.title; font.pixelSize: S.Theme.fontSmall; font.weight: Font.Medium
                        color: job.modelData.waiting ? S.Theme.textSecondary : S.Theme.text
                    }
                    Label {
                        id: detail
                        anchors.right: cancelJob.left; anchors.rightMargin: 12; y: 8
                        text: job.modelData.detail; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
                    }
                    Rectangle {
                        id: bar
                        x: 16; y: 30; width: parent.width - 16 - 52; height: 5; radius: 2.5
                        color: S.Theme.control
                        Accessible.role: Accessible.ProgressBar
                        Accessible.name: job.modelData.title + ", " + job.modelData.detail
                        Rectangle {
                            id: fill
                            readonly property bool known: job.modelData.progress >= 0
                            height: parent.height; radius: parent.radius
                            color: job.modelData.waiting ? S.Theme.textDisabled : S.Theme.accent
                            width: known ? Math.max(height, bar.width * Math.min(1, job.modelData.progress)) : bar.width * 0.25
                            visible: known || !job.modelData.waiting
                            Behavior on width { enabled: fill.known; NumberAnimation { duration: 200 } }
                            SequentialAnimation on x {
                                running: !fill.known && fill.visible
                                loops: Animation.Infinite
                                NumberAnimation { from: 0; to: bar.width * 0.75; duration: 900; easing.type: Easing.InOutQuad }
                                NumberAnimation { from: bar.width * 0.75; to: 0; duration: 900; easing.type: Easing.InOutQuad }
                            }
                        }
                    }
                    S.IconButton {
                        id: cancelJob
                        anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
                        width: 26; height: 26; icon: "close"; name: "Annuler"
                        onClicked: browser.transfers.cancel(job.modelData.id)
                    }
                }
            }
        }
        // Barre d'état discrète
        Item {
            id: statusBar
            anchors.bottom: parent.bottom; width: parent.width; height: 30
            Rectangle { width: parent.width; height: 1; color: S.Theme.line }
            Label {
                x: 16; width: parent.width - 260 - spaceLabel.width; elide: Text.ElideRight; font.pixelSize: S.Theme.fontSmall
                color: browser.message ? S.Theme.danger : S.Theme.textSecondary
                text: browser.message || (browser.busy ? "Chargement…" :
                      root.inTrash && root.chosen && root.chosen.origin ? "Venait de " + root.placeName(root.chosen.origin) :
                      (root.selected.length ? root.selected.length + " sur " : "") + grid.count
                      + (grid.count > 1 ? " éléments" : " élément") + (root.selected.length ? (root.selected.length > 1 ? " sélectionnés" : " sélectionné") : "")
)
            }
            // Remplissage du volume courant, à gauche de l'espace libre.
            Row {
                anchors.right: zoomRow.left; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; spacing: 8
                Rectangle {
                    id: gauge
                    visible: browser.usage >= 0
                    anchors.verticalCenter: parent.verticalCenter
                    width: 64; height: 5; radius: 2.5; color: S.Theme.control
                    Accessible.role: Accessible.ProgressBar
                    Accessible.name: "Disque occupé à " + Math.round(browser.usage * 100) + " %"
                    Rectangle {
                        width: Math.max(height, parent.width * Math.min(1, browser.usage)); height: parent.height; radius: parent.radius
                        color: browser.usage > .9 ? S.Theme.danger : S.Theme.accent
                    }
                }
                Label { id: spaceLabel; text: browser.space; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary }
            }
            Row {
                id: zoomRow
                anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; spacing: 2
                S.IconButton { width: 24; height: 24; icon: "min"; name: "Réduire les icônes (Ctrl+molette)"; enabled: root.zoom > 28; onClicked: root.resizeIcons(-1) }
                Item { width: 46; height: 24
                    Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: root.iconSize + " px"; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary }
                }
                S.IconButton { width: 24; height: 24; icon: "plus"; name: "Agrandir les icônes (Ctrl+molette)"; enabled: root.zoom < 108; onClicked: root.resizeIcons(1) }
            }
        }
    }
    S.NavButtons {
        enabled: !root.modalOpen && !browser.busy
        onBack: browser.move(-1)
        onForward: browser.move(1)
    }
}
