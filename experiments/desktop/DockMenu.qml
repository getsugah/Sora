import QtQuick
import Sora.UI as S

// Menu du clic droit sur une icône du dock (ou d'une icône de la zone de notification, entry.tray) : actions rapides de l'application (fiche
// .desktop, même fermée), fenêtres ouvertes, épingler, fermer. La surface couvre l'écran :
// un clic hors du menu le referme. Flèches et Entrée au clavier, Échap pour fermer.
Item {
    id: root
    readonly property var entry: dockMenu.entry
    readonly property var windows: entry.windows || []
    // Lignes du menu, groupes séparés par un trait.
    // Activités (entry.kioku, docs/KIOKU.md §8) : "" liste, "options", "name" (mémoriser),
    // "rename", "delete" (confirmation) ; target : activité visée.
    property string mode: ""
    property var target: null
    readonly property var kiokuRows: {
        if (mode === "options") return [{kind: "kioku-update", label: "Mettre à jour avec les fenêtres actuelles"},
                                        {kind: "kioku-rename", label: "Renommer…"},
                                        {kind: "kioku-delete", label: "Supprimer…"},
                                        {kind: "line"}, {kind: "kioku-back", label: "Retour"}]
        if (mode === "delete") return [{kind: "kioku-remove", label: "Supprimer", danger: true}, {kind: "kioku-back", label: "Annuler"}]
        if (mode === "name" || mode === "rename")
            return [{kind: "kioku-confirm", label: mode === "name" ? "Mémoriser" : "Renommer", enabled: name.text.trim() !== ""},
                    {kind: "kioku-back", label: "Annuler"}]
        const out = kioku.memories.map(m => ({kind: "kioku", label: m.name, id: m.id}))
        if (!out.length) out.push({kind: "heading", label: "Aucune activité mémorisée"})
        out.push({kind: "line"}, {kind: "kioku-save", label: "Mémoriser la disposition…"})
        if (kioku.canUndo) out.push({kind: "kioku-undo", label: "Annuler le dernier rappel"})
        for (const f of kioku.fullscreen)
            out.push({kind: "kioku-reduce", label: "Réduire " + (apps.entryFor(f.app).name || f.app), screen: f.screen})
        return out
    }
    readonly property string heading: !entry.kioku || !mode ? entry.title || ""
        : mode === "name" ? "Mémoriser la disposition" : mode === "delete" ? "Supprimer « " + target.name + " » ?"
        : target ? target.name : ""
    function setMode(value, memory) {
        mode = value
        if (memory !== undefined) target = memory
        current = -1
        if (value === "name" || value === "rename") {
            name.text = value === "rename" ? target.name : ""
            name.focusAndSelect()
        } else {
            root.forceActiveFocus()
            step(1)
        }
    }
    readonly property var rows: {
        if (entry.tray) return entry.rows || []
        if (entry.kioku) return kiokuRows
        const groups = [], actions = (entry.actions || []).map(a => ({kind: "action", label: a.name, id: a.id}))
        if (actions.length) groups.push(actions)
        if (windows.length > 1) groups.push(windows.map(w => ({kind: "window", label: w.title || entry.title, id: w.id, active: w.active})))
        const own = []
        if (entry.pinnable) own.push({kind: "pin", label: entry.pinned ? "Retirer du dock" : "Épingler au dock"})
        // Déplacer l'icône : même chose que la glisser dans le dock.
        if (entry.position >= 0 && entry.last > 0) {
            if (entry.position > 0) own.push({kind: "left", label: "Déplacer à gauche"})
            if (entry.position < entry.last) own.push({kind: "right", label: "Déplacer à droite"})
        }
        if (windows.length) own.push({kind: "close", label: windows.length > 1 ? "Fermer les " + windows.length + " fenêtres" : "Fermer la fenêtre"})
        if (own.length) groups.push(own)
        let out = []
        for (const g of groups) out = out.concat(out.length ? [{kind: "line"}] : [], g)
        return out
    }
    property int current: -1
    function step(delta) {
        for (let i = 1; i <= rows.length; ++i) {
            const next = (current + delta * i + rows.length * 2) % rows.length
            if (selectable(rows[next])) { current = next; return }
        }
    }
    // Lignes actives : ni trait, ni en-tête de sous-menu, ni entrée désactivée (menus des icônes de l'îlot).
    function selectable(row) { return !!row && row.kind !== "line" && row.kind !== "heading" && row.enabled !== false }
    function trigger(row) {
        if (!selectable(row)) return
        if (row.kind === "tray") tray.event(entry.tray, row.id)
        else if (row.kind === "action") apps.startAction(entry.app, row.id)
        else if (row.kind === "window") bridge.activate(row.id)
        else if (row.kind === "pin") {
            apps.pin(entry.app)
            if (apps.error) { desktop.showHint(apps.error); clearHint.restart() }
        } else if (row.kind === "left" || row.kind === "right")
            apps.moveInDock(entry.token, entry.position + (row.kind === "left" ? -1 : 1))
        else if (row.kind === "close") for (const w of windows) bridge.closeWindow(w.id)
        else if (row.kind.startsWith("kioku")) { if (!kiokuTrigger(row)) return }
        dockMenu.close()
    }
    // Vrai : le menu se ferme ; faux : il change de page.
    function kiokuTrigger(row) {
        switch (row.kind) {
        case "kioku": kioku.Recall(row.id, entry.screen); return true
        case "kioku-all": kioku.Recall(row.id, ""); return true
        case "kioku-options": setMode("options", kioku.memories.find(m => m.id === row.id)); return false
        case "kioku-save": setMode("name"); return false
        case "kioku-undo": kioku.Undo(); return true
        case "kioku-reduce": kioku.Reduce(row.screen); return true
        case "kioku-update": kioku.Update(target.id); return true
        case "kioku-rename": setMode("rename"); return false
        case "kioku-delete": setMode("delete"); return false
        case "kioku-remove": kioku.Remove(target.id); return true
        case "kioku-back": setMode(mode === "options" || !target ? "" : mode === "name" ? "" : "options"); return false
        case "kioku-confirm":
            if (!name.text.trim()) return false
            if (mode === "name") kioku.Save(name.text); else kioku.Rename(target.id, name.text)
            return true
        }
        return true
    }
    Timer { id: clearHint; interval: 3500; onTriggered: if (desktop.hint === apps.error) desktop.showHint("") }
    Connections {
        target: dockMenu
        function onChanged() {
            if (!dockMenu.open) return
            root.mode = ""
            root.target = null
            if (root.entry.kioku) kioku.Refresh()
            root.current = -1
            root.step(1)
            root.forceActiveFocus()
            panel.opacity = 0
            appear.restart()
        }
    }
    focus: true
    Keys.onEscapePressed: if (entry.kioku && mode) trigger({kind: "kioku-back"}); else dockMenu.close()
    Keys.onUpPressed: step(-1)
    Keys.onDownPressed: step(1)
    Keys.onTabPressed: step(1)
    Keys.onBacktabPressed: step(-1)
    Keys.onReturnPressed: trigger(rows[current])
    Keys.onEnterPressed: trigger(rows[current])
    Keys.onSpacePressed: trigger(rows[current])

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
        onPressed: dockMenu.close()
    }
    Rectangle {
        id: panel
        width: root.entry.kioku ? 320 : 260
        height: content.implicitHeight + 12
        x: Math.max(8, Math.min(root.width - width - 8, (root.entry.x || root.width / 2) - width / 2))
        // Menu d'une icône de l'îlot : sous l'îlot ; sinon au-dessus du dock.
        y: root.entry.top ? 52 : root.height - 84 - 6 - height
        radius: 14; color: S.Theme.menu; border.color: S.Theme.menuBorder
        S.Shadow { anchors.fill: parent; radius: parent.radius }
        transform: Translate { id: lift; y: 0 }
        ParallelAnimation {
            id: appear
            NumberAnimation { target: panel; property: "opacity"; from: 0; to: 1; duration: 120; easing.type: Easing.OutCubic }
            NumberAnimation { target: lift; property: "y"; from: root.entry.top ? -6 : 6; to: 0; duration: 160; easing.type: Easing.OutCubic }
        }
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }  // les clics dans le menu ne le ferment pas
        Accessible.role: Accessible.PopupMenu
        Accessible.name: root.entry.title || ""
        Column {
            id: content
            x: 6; y: 6; width: parent.width - 12
            Text {
                width: parent.width; height: 30; leftPadding: 10; rightPadding: 10
                verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight; textFormat: Text.PlainText
                text: root.heading
                font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; font.weight: Font.DemiBold
                color: S.Theme.textSecondary
            }
            // Nom d'une activité (mémoriser, renommer).
            Item {
                width: parent.width; height: visible ? 44 : 0
                visible: root.mode === "name" || root.mode === "rename"
                S.TextField {
                    id: name
                    x: 6; width: parent.width - 12; anchors.verticalCenter: parent.verticalCenter
                    placeholder: "Nom"
                    input.maximumLength: 60
                    onAccepted: root.trigger(root.rows[0])
                    Keys.onEscapePressed: root.trigger({kind: "kioku-back"})
                    Keys.onDownPressed: { root.forceActiveFocus(); root.current = -1; root.step(1) }
                }
            }
            Repeater {
                model: root.rows
                Item {
                    id: row
                    required property var modelData
                    required property int index
                    readonly property bool line: modelData.kind === "line"
                    readonly property bool heading: modelData.kind === "heading"
                    readonly property bool active: root.selectable(modelData)
                    readonly property bool lit: root.current === index
                    width: parent.width; height: line ? 9 : heading ? 28 : 34
                    Accessible.role: line ? Accessible.Separator : Accessible.MenuItem
                    Accessible.name: modelData.label || ""
                    Accessible.onPressAction: root.trigger(modelData)
                    Rectangle {
                        visible: row.line
                        anchors.centerIn: parent; width: parent.width - 16; height: 1
                        color: S.Theme.line
                    }
                    Rectangle {
                        visible: !row.line
                        anchors.fill: parent; radius: 9
                        color: row.lit && row.active ? S.Theme.hover : "transparent"
                    }
                    Rectangle {
                        visible: row.modelData.kind === "window" && !!row.modelData.active
                        x: 6; anchors.verticalCenter: parent.verticalCenter
                        width: 4; height: 14; radius: 2; color: S.Theme.accent
                    }
                    Text {
                        visible: !!row.modelData.checkable && !!row.modelData.checked
                        x: parent.width - 26; anchors.verticalCenter: parent.verticalCenter
                        text: "✓"; font.pixelSize: S.Theme.fontBody; color: S.Theme.accent
                    }
                    Text {
                        visible: !row.line
                        anchors.fill: parent; leftPadding: row.heading ? 10 : 14
                        rightPadding: row.modelData.kind === "kioku" ? 74 : row.modelData.checkable ? 30 : 10
                        opacity: row.active || row.heading ? 1 : .45
                        verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight; textFormat: Text.PlainText
                        text: row.modelData.label || ""
                        font.family: S.Theme.font; font.pixelSize: row.heading ? S.Theme.fontSmall : S.Theme.fontBody
                        font.weight: row.heading ? Font.DemiBold : Font.Normal
                        color: row.heading ? S.Theme.textSecondary : row.modelData.danger ? S.Theme.danger : S.Theme.text
                    }
                    HoverHandler {
                        enabled: row.active
                        cursorShape: Qt.PointingHandCursor
                        onHoveredChanged: if (hovered) root.current = row.index
                    }
                    TapHandler { enabled: row.active; onTapped: root.trigger(row.modelData) }
                    // Activité : tous les écrans, options (mettre à jour, renommer, supprimer).
                    Row {
                        visible: row.modelData.kind === "kioku"
                        anchors.right: parent.right; anchors.rightMargin: 4; anchors.verticalCenter: parent.verticalCenter
                        spacing: 2
                        S.IconButton {
                            icon: "screen"; name: "Tous les écrans"
                            onClicked: root.trigger({kind: "kioku-all", id: row.modelData.id})
                        }
                        S.IconButton {
                            icon: "more"; name: "Options"
                            onClicked: root.trigger({kind: "kioku-options", id: row.modelData.id})
                        }
                    }
                }
            }
        }
    }
}
