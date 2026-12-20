// Calque de capture d'un écran : image figée, zone choisie, barre d'outils.
// Photo : la zone tracée est prise au relâchement ; un clic prend l'écran ou la fenêtre visée.
// Vidéo : zone ajustable (déplacement, poignées), écran ou fenêtre choisis d'un clic, puis bouton
// rouge, Entrée ou double-clic. Échap ou clic droit ferme.
// Touches : S sélection, E écran, F fenêtre, V photo ou vidéo, P pointeur.
import QtQuick
import Sora.UI as S

Item {
    id: root
    required property int index
    readonly property var info: capture.screens[index] || ({})
    readonly property bool here: capture.active === index
    readonly property bool hasSel: capture.selection.screen === index && capture.selection.width > 0
    readonly property var sel: hasSel ? capture.selection : ({ x: 0, y: 0, width: 0, height: 0 })
    readonly property real ratio: info.ratio || 1
    readonly property color veil: "#8c000000"  // fixe : interface de capture toujours sombre, posée sur l'écran
    // Fenêtres de cet écran, de la plus haute à la plus basse, en coordonnées de l'écran.
    readonly property var windows: capture.windows.map(w => ({ uuid: w.uuid, title: w.title,
            x: w.x - info.x, y: w.y - info.y, width: w.width, height: w.height }))
        .filter(w => w.x < width && w.y < height && w.x + w.width > 0 && w.y + w.height > 0)
    property string hovered: ""
    // Fenêtre visée : celle survolée (photo) ou choisie d'un clic (vidéo), sinon la plus haute (liste reçue après l'ouverture).
    readonly property string target: capture.windows.some(w => w.uuid === capture.window) ? capture.window
                                     : capture.windows.length ? capture.windows[0].uuid : ""
    focus: true

    function windowAt(x, y) {
        const w = windows.find(w => x >= w.x && y >= w.y && x < w.x + w.width && y < w.y + w.height)
        return w ? w.uuid : ""
    }
    function setVideo(on) {
        capture.video = on
        if (!on) capture.selection = {}
    }
    function shoot() {
        const s = capture.selection
        if (capture.mode === "area") {
            if (!(s.width > 0)) return
            const r = Qt.rect(s.x, s.y, s.width, s.height)
            capture.video ? capture.recordArea(s.screen, r) : capture.photo(s.screen, r)
        } else if (capture.mode === "screen") {
            const i = capture.screens[capture.active]
            const r = Qt.rect(0, 0, i.width, i.height)
            capture.video ? capture.recordArea(capture.active, r) : capture.photo(capture.active, r)
        } else if (root.target !== "") {
            capture.video ? capture.recordWindow(root.target) : capture.photoWindow(root.target)
        }
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) capture.cancel()
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) root.shoot()
        else if (event.key === Qt.Key_S) capture.mode = "area"
        else if (event.key === Qt.Key_E) capture.mode = "screen"
        else if (event.key === Qt.Key_F) capture.mode = "window"
        else if (event.key === Qt.Key_V) root.setVideo(!capture.video)
        else if (event.key === Qt.Key_P) capture.pointer = !capture.pointer
        else return
        event.accepted = true
    }

    Image {
        id: shot
        anchors.fill: parent
        source: root.info.source || ""
        cache: false
        smooth: true
    }

    // Voile : autour de la sélection, sur les autres écrans, ou partout sauf la fenêtre visée.
    Item {
        anchors.fill: parent
        visible: capture.mode === "area"
        Rectangle { color: root.veil; visible: !root.hasSel; anchors.fill: parent }
        Rectangle { color: root.veil; visible: root.hasSel; x: 0; y: 0; width: parent.width; height: root.sel.y }
        Rectangle { color: root.veil; visible: root.hasSel; x: 0; y: root.sel.y + root.sel.height; width: parent.width; height: parent.height - y }
        Rectangle { color: root.veil; visible: root.hasSel; x: 0; y: root.sel.y; width: root.sel.x; height: root.sel.height }
        Rectangle { color: root.veil; visible: root.hasSel; x: root.sel.x + root.sel.width; y: root.sel.y; width: parent.width - x; height: root.sel.height }
    }
    Rectangle {
        anchors.fill: parent
        color: root.veil
        visible: capture.mode === "window" || (capture.mode === "screen" && !root.here)
    }
    Rectangle {
        anchors.fill: parent
        visible: capture.mode === "screen" && root.here
        color: "transparent"
        border.color: S.Theme.accent
        border.width: 3
    }

    // Fenêtre visée (survol) et fenêtre choisie : rendue claire sur le voile.
    Repeater {
        model: capture.mode === "window" ? root.windows : []
        delegate: Item {
            required property var modelData
            readonly property bool chosen: modelData.uuid === root.target
            readonly property bool hot: modelData.uuid === root.hovered
            visible: chosen || hot
            x: modelData.x; y: modelData.y; width: modelData.width; height: modelData.height
            clip: true
            z: chosen ? 2 : 1
            Image {
                x: -parent.x; y: -parent.y
                width: root.width; height: root.height
                source: shot.source
                cache: false
                opacity: parent.chosen ? 1 : 0.55
            }
            Rectangle {
                anchors.fill: parent
                color: "transparent"
                radius: 2
                border.width: parent.chosen ? 3 : 1
                border.color: parent.chosen ? S.Theme.accent : "#99ffffff"  // fixe : interface de capture toujours sombre, posée sur l'écran
            }
        }
    }

    // Cadre de sélection, poignées et dimensions (pixels réels).
    Item {
        visible: capture.mode === "area" && root.hasSel
        x: root.sel.x; y: root.sel.y; width: root.sel.width; height: root.sel.height
        Rectangle { anchors.fill: parent; color: "transparent"; border.color: "white"; border.width: 2 }  // fixe : interface de capture toujours sombre, posée sur l'écran
        Repeater {
            model: capture.video ? [[0, 0], [1, 0], [0, 1], [1, 1]] : []
            delegate: Rectangle {
                required property var modelData
                width: 14; height: 14; radius: 7
                color: "white"  // fixe : interface de capture toujours sombre, posée sur l'écran
                border.color: "#40000000"  // fixe : interface de capture toujours sombre, posée sur l'écran
                x: modelData[0] * parent.width - 7
                y: modelData[1] * parent.height - 7
            }
        }
        Rectangle {
            readonly property bool below: parent.y + parent.height + 40 < root.height
            anchors.horizontalCenter: parent.horizontalCenter
            y: below ? parent.height + 12 : parent.height - height - 12
            width: size.implicitWidth + 16; height: 24; radius: 12
            color: "#cc1b1f26"  // fixe : interface de capture toujours sombre, posée sur l'écran
            Text {
                id: size
                anchors.centerIn: parent
                text: Math.round(root.sel.width * root.ratio) + " × " + Math.round(root.sel.height * root.ratio)
                color: S.Theme.text
                font.family: S.Theme.font
                font.pixelSize: S.Theme.fontSmall
                font.features: { "tnum": 1 }
            }
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        property string drag: ""
        property point start
        property var origin
        readonly property int grip: 16
        function corner(px, py) {
            const s = root.sel
            if (!root.hasSel || !capture.video) return ""
            const l = Math.abs(px - s.x) < grip, r = Math.abs(px - s.x - s.width) < grip
            const t = Math.abs(py - s.y) < grip, b = Math.abs(py - s.y - s.height) < grip
            if (t && l) return "tl"; if (t && r) return "tr"; if (b && l) return "bl"; if (b && r) return "br"
            if (px > s.x && px < s.x + s.width && py > s.y && py < s.y + s.height) return "move"
            return ""
        }
        cursorShape: {
            if (capture.mode !== "area") return Qt.ArrowCursor
            const c = drag || corner(mouseX, mouseY)
            if (c === "tl" || c === "br") return Qt.SizeFDiagCursor
            if (c === "tr" || c === "bl") return Qt.SizeBDiagCursor
            if (c === "move") return Qt.SizeAllCursor
            return Qt.CrossCursor
        }
        onEntered: capture.active = root.index
        onExited: root.hovered = ""
        onPositionChanged: mouse => {
            if (capture.active !== root.index && !pressed) capture.active = root.index
            if (capture.mode === "window") {
                root.hovered = root.windowAt(mouse.x, mouse.y)
                if (!capture.video && root.hovered !== "") capture.window = root.hovered
            }
            if (!pressed || capture.mode !== "area" || drag === "") return
            const o = origin, dx = mouse.x - start.x, dy = mouse.y - start.y
            const clampX = v => Math.max(0, Math.min(root.width, v)), clampY = v => Math.max(0, Math.min(root.height, v))
            let x1 = o.x, y1 = o.y, x2 = o.x + o.width, y2 = o.y + o.height
            if (drag === "move") {
                const nx = Math.max(0, Math.min(root.width - o.width, o.x + dx))
                const ny = Math.max(0, Math.min(root.height - o.height, o.y + dy))
                x1 = nx; y1 = ny; x2 = nx + o.width; y2 = ny + o.height
            } else if (drag === "new") {
                x1 = start.x; y1 = start.y; x2 = clampX(mouse.x); y2 = clampY(mouse.y)
            } else {
                if (drag[1] === "l") x1 = clampX(o.x + dx); else x2 = clampX(o.x + o.width + dx)
                if (drag[0] === "t") y1 = clampY(o.y + dy); else y2 = clampY(o.y + o.height + dy)
            }
            capture.selection = { screen: root.index, x: Math.round(Math.min(x1, x2)), y: Math.round(Math.min(y1, y2)),
                                  width: Math.round(Math.abs(x2 - x1)), height: Math.round(Math.abs(y2 - y1)) }
        }
        onPressed: mouse => {
            if (mouse.button === Qt.RightButton) return capture.cancel()
            capture.active = root.index
            if (capture.mode !== "area") return
            origin = root.hasSel ? root.sel : { x: mouse.x, y: mouse.y, width: 0, height: 0 }
            start = Qt.point(mouse.x, mouse.y)
            drag = corner(mouse.x, mouse.y) || "new"
        }
        onReleased: {
            if (drag === "") return
            const drawn = drag === "new"
            drag = ""
            // Un simple clic ne prend rien ; en vidéo, il n'efface pas la zone.
            if (drawn && (root.sel.width < 6 || root.sel.height < 6))
                capture.selection = origin.width ? Object.assign({ screen: root.index }, origin) : {}
            else if (!capture.video) root.shoot()
        }
        onClicked: mouse => {
            if (mouse.button !== Qt.LeftButton) return
            if (capture.mode === "window") {
                const w = root.windowAt(mouse.x, mouse.y)
                if (w === "") return
                capture.window = w
                if (!capture.video) root.shoot()
            } else if (capture.mode === "screen" && !capture.video) root.shoot()
        }
        onDoubleClicked: if (capture.video && (capture.mode !== "area" || root.hasSel)) root.shoot()
    }

    // Icône au trait (viewBox 24) dessinée depuis un chemin SVG.
    component Icon: Canvas {
        property string path
        property color tint: S.Theme.text
        width: 22; height: 22
        onTintChanged: requestPaint()
        onPaint: {
            const c = getContext("2d")
            c.reset()
            c.scale(width / 24, height / 24)
            c.strokeStyle = tint
            c.lineWidth = 1.8
            c.lineCap = "round"; c.lineJoin = "round"
            c.path = path
            c.stroke()
        }
    }
    component Mode: Rectangle {
        id: mode
        property string key
        property string label
        property string path
        readonly property bool on: capture.mode === key
        width: 84; height: 64; radius: 14
        color: on ? "#33ffffff" : hover.hovered ? "#14ffffff" : "transparent"  // fixe : interface de capture toujours sombre, posée sur l'écran
        Behavior on color { ColorAnimation { duration: S.Theme.durationFast } }
        HoverHandler { id: hover }
        TapHandler { onTapped: capture.mode = mode.key }
        Column {
            anchors.centerIn: parent
            spacing: 6
            Icon { anchors.horizontalCenter: parent.horizontalCenter; path: mode.path }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: mode.label
                color: S.Theme.text
                font.family: S.Theme.font
                font.pixelSize: S.Theme.fontSmall
            }
        }
    }
    component Toggle: Rectangle {
        id: toggle
        property bool on
        property string path
        signal toggled
        width: 40; height: 36; radius: 10
        color: on ? "#33ffffff" : hover.hovered ? "#14ffffff" : "transparent"  // fixe : interface de capture toujours sombre, posée sur l'écran
        Behavior on color { ColorAnimation { duration: S.Theme.durationFast } }
        HoverHandler { id: hover }
        TapHandler { onTapped: toggle.toggled() }
        Icon { anchors.centerIn: parent; path: toggle.path; tint: toggle.on ? "white" : S.Theme.textSecondary }  // fixe : interface de capture toujours sombre, posée sur l'écran
    }

    // Barre d'outils, sur l'écran du pointeur.
    Rectangle {
        id: bar
        visible: root.here
        z: 10
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 56
        width: row.implicitWidth + 28
        height: 88
        radius: 24
        color: "#f21b1f26"  // fixe : interface de capture toujours sombre, posée sur l'écran
        border.color: "#24ffffff"  // fixe : interface de capture toujours sombre, posée sur l'écran
        // Un clic sur la barre ne doit pas atteindre l'écran dessous : il prendrait la photo.
        MouseArea { anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.AllButtons }
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 12
            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Mode { key: "area"; label: "Sélection"; path: "M4 8V4h4 M16 4h4v4 M20 16v4h-4 M8 20H4v-4" }
                Mode { key: "screen"; label: "Écran"; path: "M3 4h18v12H3Z M8 20h8 M12 16v4" }
                Mode { key: "window"; label: "Fenêtre"; path: "M3 5h18v14H3Z M3 9h18 M6 7h.1" }
            }
            Rectangle { width: 1; height: 48; color: "#24ffffff"; anchors.verticalCenter: parent.verticalCenter }  // fixe : interface de capture toujours sombre, posée sur l'écran
            // Déclencheur de la vidéo ; une photo se prend directement sur l'écran.
            Rectangle {
                id: shutter
                visible: capture.video
                opacity: capture.mode !== "area" || capture.selection.width > 0 ? 1 : 0.35
                anchors.verticalCenter: parent.verticalCenter
                width: 64; height: 64; radius: 32
                color: "transparent"
                border.color: "white"  // fixe : interface de capture toujours sombre, posée sur l'écran
                border.width: 4
                Rectangle {
                    anchors.centerIn: parent
                    width: 28; height: 28; radius: 8
                    color: S.Theme.danger
                    scale: press.pressed ? 0.88 : shutterHover.hovered ? 0.95 : 1
                    Behavior on scale { NumberAnimation { duration: S.Theme.durationFast } }
                }
                HoverHandler { id: shutterHover }
                TapHandler { id: press; onTapped: root.shoot() }
            }
            Rectangle { visible: capture.video; width: 1; height: 48; color: "#24ffffff"; anchors.verticalCenter: parent.verticalCenter }  // fixe : interface de capture toujours sombre, posée sur l'écran
            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Row {
                    spacing: 2
                    Toggle { on: !capture.video; path: "M3 8h4l2-3h6l2 3h4v11H3Z M15.5 13a3.5 3.5 0 1 1-7 0 3.5 3.5 0 0 1 7 0"; onToggled: root.setVideo(false) }
                    Toggle { on: capture.video; path: "M3 7h12v10H3Z M15 11l6-4v10l-6-4"; onToggled: root.setVideo(true) }
                }
                Row {
                    spacing: 2
                    Toggle { on: capture.pointer; path: "M6 3l12 9-5.5 1L16 20l-2.5 1-3-7L6 18Z"; onToggled: capture.pointer = !capture.pointer }
                    Toggle { path: "M6 6l12 12 M6 18L18 6"; onToggled: capture.cancel() }
                }
            }
        }
    }

    // Essais : capture déclenchée sans interaction (SORA_CAPTURE_TEST).
    Timer {
        running: capture.test !== "" && root.index === 0
        interval: 1500
        onTriggered: root.shoot()
    }
}
