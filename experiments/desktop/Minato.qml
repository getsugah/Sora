import QtQuick
import "DockLayout.js" as DockLayout
import Sora.UI as S

Item {
    id: root
    opacity: desktop.zen ? 0 : 1
    transform: Translate { y: desktop.zen ? 40 : 0; Behavior on y { NumberAnimation { duration: 600; easing.type: Easing.InOutCubic } } }
    // Masquage intelligent : caché quand une fenêtre non réduite de cet écran touche la zone
    // du dock ; revient au pointeur (bande de 2 px en bas, voir Outputs::shape), et reste
    // visible tant que la grille des applications, le menu de session ou celui d'une icône sont ouverts.
    readonly property bool blocked: windows.some(w => !w.reduced && w.rect && overlaps(w.rect))
    readonly property bool hidden: desktop.autoHide && blocked && !desktop.overview && !reveal.hovered && !linger.running &&
                                   !apps.opened && !desktop.sessionOpen && !dockMenu.open
    function overlaps(r) {
        const left = Screen.virtualX + (Screen.width - width) / 2, top = Screen.virtualY + Screen.height - height
        return r[0] < left + width && r[0] + r[2] > left && r[1] + r[3] > top && r[1] < top + height
    }
    HoverHandler { id: reveal; onHoveredChanged: if (!hovered) linger.restart() }
    Timer { id: linger; interval: 600 }
    Behavior on opacity { NumberAnimation { duration: 600; easing.type: Easing.InOutCubic } }
    // Fenêtres ouvertes sans icône dans le dock (ni épinglées ni fixes) : une icône par
    // application, après les épinglées.
    readonly property var running: {
        const seen = {}, rows = []
        for (const w of windows) {
            const key = (w.name || "").toLowerCase()
            if (!key || seen[key] || covered(w)) continue
            seen[key] = true
            const entry = apps.entryFor(w.name)
            rows.push({key: key, icon: entry.icon || "image://apps/application-x-executable",
                       title: entry.name || w.title, id: entry.id || ""})
        }
        return rows
    }
    function matches(w, app) {
        const name = w.name.toLowerCase(), id = app.id.toLowerCase()
        return name + ".desktop" === id || name.split(".").pop() + ".desktop" === id || (app.wm && name === app.wm)
    }
    function fixedKind(w) {
        const name = w.name.toLowerCase()
        if (name === "org.sora.hako" || name === "sora-sample-0") return 1
        if (name === "org.sora.kagami" || name === "sora-sample-1") return 2
        if (name === "org.sora.fude" || name === "sora-sample-2") return 3
        if (name === "org.musubi.musubi") return 4
        return -1
    }
    function covered(w) { return fixedKind(w) !== -1 || apps.pinned.some(app => matches(w, app)) }
    // Entre Applications et Session : icônes fixes et épinglées, dans l'ordre choisi (glisser
    // une icône, ou « Déplacer » dans son menu), puis les autres applications ouvertes.
    readonly property var order: apps.dockOrder
    readonly property var fixedTokens: ["sora:hako", "sora:kagami", "sora:fude", "sora:musubi"]
    // + Applications, Activités (Kioku, avant Session) et Session.
    readonly property int count: 3 + order.length + running.length
    // Glisser-déposer : position de départ et position visée dans l'ordre (-1 : aucun).
    property int dragFrom: -1
    property int dragTo: -1
    // Aucune limite d'icônes : au-delà de la largeur de l'écran, elles se resserrent puis rapetissent.
    width: Math.min(DockLayout.widthFor(desktop.dockSize, count), Screen.width - 16)
    height: 84
    // Plusieurs docks (un par écran) : seulement les fenêtres dont le centre est sur cet écran.
    readonly property var windows: JSON.parse(bridge.snapshot).filter(w => !perScreen || !w.rect || here(w.rect))
    function here(r) {
        const x = r[0] + r[2] / 2, y = r[1] + r[3] / 2
        return x >= Screen.virtualX && x < Screen.virtualX + Screen.width &&
               y >= Screen.virtualY && y < Screen.virtualY + Screen.height
    }
    readonly property var names: ["Applications", "Hako · Fichiers", "Kagami · Photos", "Fude · Éditeur de texte",
                                 "Musubi · Réglages", desktop.nativeSession ? "Session et alimentation" : "Quitter la démo", "Activités"]
    // Clic droit : menu de l'icône (actions rapides, fenêtres, épingler, fermer) ; sur la grille
    // des applications, le menu de session ou le fond du dock, réglages du dock dans Musubi.
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (point) => {
            const at = icons.mapFromItem(root, point.position.x, point.position.y)
            const icon = at.y >= 0 && at.y < icons.height ? icons.childAt(at.x, at.y) : null
            if (icon && icon.openMenu && icon.openMenu()) return
            apps.close()
            sessionSettings.openMusubi("desktop")
        }
    }
    // Fiches .desktop des icônes fixes (actions rapides, même fermées).
    readonly property var fixedApps: ({1: "org.sora.Hako", 4: "org.musubi.Musubi"})
    Rectangle {
        id: bar
        anchors.centerIn: parent
        width: root.width - 20
        height: [54,66,78][desktop.dockSize]
        transform: Translate {
            y: root.hidden ? root.height : 0
            Behavior on y { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
        }
        radius: height*.3
        color: desktop.solid ? Qt.rgba(S.Theme.dock.r, S.Theme.dock.g, S.Theme.dock.b, 1) : S.Theme.dock
        border.color: S.Theme.islandLine
        Behavior on color { ColorAnimation { duration: S.Theme.durationNormal } }
        Behavior on height { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
        // Barre de l'application active : glisse d'une icône à l'autre.
        Rectangle {
            id: activeBar
            readonly property Item target: {
                for (let i = 0; i < iconRepeater.count; ++i) {
                    const it = iconRepeater.itemAt(i)
                    if (it && it.isActive) return it
                }
                return null
            }
            property real at: 0
            onTargetChanged: if (target) at = target.x + target.width / 2
            x: icons.x + (target ? target.x + target.width / 2 : at) - width / 2
            y: icons.y + icons.height + 2
            width: 14; height: 4; radius: 2
            color: S.Theme.accent
            opacity: desktop.indicators && target ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 150 } }
            Behavior on x { enabled: activeBar.opacity > 0; NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
        }
        Row {
            id: icons
            anchors.centerIn: parent
            Repeater {
                id: iconRepeater
                model: root.count
                Item {
                    id: icon
                    required property int index
                    // Position dans l'ordre réglable (-1 : Applications, Session ou application ouverte non épinglée).
                    readonly property int pos: index > 0 && index <= root.order.length ? index - 1 : -1
                    readonly property string token: pos >= 0 ? root.order[pos] : ""
                    readonly property int kind: index === 0 ? 0 : index === root.count - 1 ? 5 : index === root.count - 2 ? 6
                                              : token ? root.fixedTokens.indexOf(token) + 1 || -1 : -1
                    readonly property var app: kind === -1 && token ? apps.pinned.find(a => a.id === token) || null : null
                    readonly property var run: kind === -1 && !token && index > 0 && index < root.count - 2 ? root.running[index - 1 - root.order.length] || null : null
                    // Décalage pendant un glisser-déposer : l'icône tirée suit le pointeur, les autres font place.
                    readonly property real shift: drag.active ? drag.translation.x
                        : root.dragFrom < 0 || pos < 0 ? 0
                        : root.dragFrom < root.dragTo && pos > root.dragFrom && pos <= root.dragTo ? -width
                        : root.dragFrom > root.dragTo && pos >= root.dragTo && pos < root.dragFrom ? width : 0
                    property real shown: shift
                    Behavior on shown { enabled: root.dragFrom >= 0 && !drag.active; NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                    transform: Translate { x: icon.shown }
                    z: drag.active ? 1 : 0
                    DragHandler {
                        id: drag
                        target: null
                        enabled: icon.pos >= 0
                        yAxis.enabled: false
                        cursorShape: Qt.ClosedHandCursor
                        onActiveChanged: {
                            if (active) {
                                desktop.showHint("")
                                root.dragFrom = icon.pos
                                root.dragTo = icon.pos
                                return
                            }
                            const to = root.dragTo
                            root.dragFrom = -1
                            root.dragTo = -1
                            if (to >= 0 && to !== icon.pos) apps.moveInDock(icon.token, to)
                        }
                        onTranslationChanged: if (active) root.dragTo = Math.max(0, Math.min(root.order.length - 1,
                                                                    icon.pos + Math.round(translation.x / icon.width)))
                    }
                    readonly property string title: app ? app.name : run ? run.title : root.names[kind] || ""
                    width: bar.width / root.count
                    height: Math.min([38,46,54][desktop.dockSize], Math.floor(width - 6))
                    Accessible.role: Accessible.Button
                    Accessible.name: title
                    // Fenêtre de l'icône : l'active si l'application en a plusieurs.
                    readonly property var mine: root.windows.filter(w => app ? root.matches(w, app) :
                        run ? w.name.toLowerCase() === run.key : kind >= 1 && root.fixedKind(w) === kind)
                    readonly property var client: mine.find(w => w.active) || mine[0]
                    // Centre de l'icône, depuis le bord gauche de l'écran.
                    function center() { return Math.round(icon.mapToItem(root, icon.width / 2, 0).x + (Screen.width - root.width) / 2) }
                    // Faux s'il n'y a rien à proposer (grille, session, icône d'essai sans fenêtre).
                    function openMenu() {
                        if (kind === 0 || kind === 5) return false
                        if (kind === 6) { openActivities(); return true }
                        const id = app ? app.id : run ? run.id : root.fixedApps[kind] ? apps.entryFor(root.fixedApps[kind]).id || "" : ""
                        const actions = id ? apps.actionsFor(id) : []
                        const pinnable = !!id && kind === -1
                        if (!actions.length && !pinnable && !mine.length && pos < 0) return false
                        desktop.showHint("")
                        dockMenu.show({title: title, app: id, actions: actions, pinnable: pinnable,
                                       token: token, position: pos, last: root.order.length - 1,
                                       pinned: !!id && apps.isPinned(id), x: center(),
                                       windows: mine.map(w => ({id: w.id, title: w.title, active: !!w.active}))})
                        return true
                    }
                    // Activités (docs/KIOKU.md §8) : le menu agit sur l'écran de ce dock.
                    function openActivities() {
                        desktop.showHint("")
                        dockMenu.show({kioku: true, title: "Activités", screen: Screen.name, x: center()})
                    }
                    // Lancement en cours : l'icône rebondit jusqu'à l'arrivée d'une fenêtre (6 s au plus).
                    property bool launching: false
                    property real hop: 0
                    readonly property bool isActive: !!client && !!client.active
                    onMineChanged: if (mine.length) launching = false
                    function startBounce() { if (!mine.length) { launching = true; giveUp.restart() } }
                    Timer { id: giveUp; interval: 6000; onTriggered: icon.launching = false }
                    SequentialAnimation {
                        running: icon.launching
                        loops: Animation.Infinite
                        alwaysRunToEnd: true
                        NumberAnimation { target: icon; property: "hop"; to: -14; duration: 230; easing.type: Easing.OutCubic }
                        NumberAnimation { target: icon; property: "hop"; to: 0; duration: 230; easing.type: Easing.InCubic }
                        PauseAnimation { duration: 140 }
                    }
                    // Survol : l'icône monte et grossit un peu.
                    Item {
                        id: face
                        anchors.fill: parent
                        transform: Translate { y: (hover.hovered && !apps.opened ? -5 : 0) + icon.hop
                            Behavior on y { enabled: !icon.launching && icon.hop === 0; NumberAnimation { duration: 150; easing.type: Easing.OutCubic } } }
                        scale: hover.hovered && !apps.opened ? 1.1 : 1
                        transformOrigin: Item.Bottom
                        Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
                        DockGlyph {
                            anchors.centerIn: parent; width: parent.height; height: width
                            kind: Math.max(0, icon.kind); visible: icon.kind >= 0; hot: hover.hovered
                        }
                        Image {
                            anchors.centerIn: parent; width: parent.height; height: width
                            sourceSize: Qt.size(128,128); fillMode: Image.PreserveAspectFit; mipmap: true
                            source: icon.app ? icon.app.icon : icon.run ? icon.run.icon : ""
                        }
                    }
                    // Point des applications ouvertes ; l'active a la barre bleue qui glisse (activeBar).
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: parent.height + 2
                        width: 5; height: 4; radius: 2
                        visible: desktop.indicators && !!icon.client
                        opacity: icon.isActive ? 0 : 1
                        Behavior on opacity { NumberAnimation { duration: 180 } }
                        color: S.Theme.textSecondary
                    }
                    HoverHandler {
                        id: hover
                        cursorShape: Qt.PointingHandCursor
                        onHoveredChanged: if (!hovered && desktop.hint === icon.title) desktop.showHint("")
                    }
                    Timer {
                        interval: 450
                        running: hover.hovered && !apps.opened && !dockMenu.open && root.dragFrom < 0
                        onTriggered: desktop.showHint(icon.title, icon.center())
                    }
                    TapHandler { onTapped: icon.activate(false) }
                    Accessible.onPressAction: activate(false)
                    // fromOverview : clic venu de la vue des fenêtres, la fenêtre active est montrée, pas réduite.
                    function activate(fromOverview) {
                        desktop.showHint("")
                        if (kind !== 0) apps.close()
                        if (kind === 0) apps.toggle()
                        else if (kind === 6) { if (dockMenu.open) dockMenu.close(); else openActivities() }
                        else if (kind === 4 && !client) { startBounce(); sessionSettings.openMusubi("") }
                        else if (kind === 5) { if (desktop.nativeSession) desktop.toggleSession(); else desktop.leave() }
                        else if (client && client.active && bridge.native && !fromOverview) bridge.minimize(client.id)
                        else if (client) bridge.activate(client.id)
                        else if (app) { if (apps.start(app.id)) startBounce() }
                        else { startBounce(); desktop.launch(kind-1) }
                    }
                }
            }
        }
    }
    // Application lancée depuis le menu : son icône épinglée rebondit aussi.
    Connections {
        target: apps
        function onStarted(id) {
            for (let i = 0; i < iconRepeater.count; ++i) {
                const it = iconRepeater.itemAt(i)
                const fixed = ["", "org.sora.hako.desktop", "org.sora.kagami.desktop", "org.sora.fude.desktop", "org.musubi.musubi.desktop"]
                if (it && (it.app ? it.app.id === id : it.kind > 0 && fixed[it.kind] === id.toLowerCase())) it.startBounce()
            }
        }
    }
    Connections {
        target: desktop
        // offset : abscisse du clic depuis le bord gauche du dock.
        function onDockRequested(offset, x, y) {
            // Dans Connections, Screen désigne toujours l'écran principal : passer par root.
            if (perScreen && !root.here([x, y, 0, 0])) return
            const icon = icons.childAt(icons.mapFromItem(root, offset, 0).x, icons.height / 2)
            if (icon && icon.activate) icon.activate(true)
        }
    }
}
