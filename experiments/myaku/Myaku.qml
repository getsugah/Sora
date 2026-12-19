// Myaku, moniteur système de Sora : Aperçu (ressources), Applications, Processus.
// Données : objet « monitor » (monitor.h), relevé chaque seconde.
import QtQuick
import Sora.UI as S

Rectangle {
    id: root
    width: 1160; height: 740
    color: S.Theme.window
    property int page: 0                 // 0 aperçu, 1 applications, 2 processus
    property string resKey: "cpu"
    readonly property var resources: monitor.resources
    readonly property var r: {
        for (let i = 0; i < resources.length; ++i) if (resources[i].key === resKey) return resources[i]
        return resources.length ? resources[0] : null
    }
    property int selectedPid: -1
    readonly property color warn: S.Theme.warning
    function tint(kind) {
        return kind === "cpu" ? S.Theme.series[0] : kind === "mem" ? S.Theme.series[1] : kind === "gpu" ? S.Theme.series[2]
             : kind === "disk" ? S.Theme.series[3] : S.Theme.series[4]
    }
    function iconUrl(icon) {
        if (!icon) return ""
        if (icon.startsWith(". GThemedIcon")) icon = icon.split(" ")[2]
        return "image://icon/" + encodeURIComponent(icon)
    }
    function go(p) { page = p; filter.text = ""; if (p > 0) filter.input.forceActiveFocus() }
    function toast(text) { toastText.text = text; toastBox.opacity = 1; toastTimer.restart() }

    Shortcut { sequences: ["Ctrl+1"]; onActivated: root.go(0) }
    Shortcut { sequences: ["Ctrl+2"]; onActivated: root.go(1) }
    Shortcut { sequences: ["Ctrl+3"]; onActivated: root.go(2) }
    Shortcut { sequences: ["Ctrl+F"]; onActivated: { if (root.page === 0) root.go(1); filter.input.forceActiveFocus() } }
    Shortcut { sequences: ["Delete"]; enabled: root.page === 2 && root.selectedPid > 0 && !confirm.visible; onActivated: procBar.askStop() }
    Shortcut { sequences: ["Escape"]; enabled: confirm.visible || details.visible; onActivated: { confirm.visible = false; details.visible = false } }

    // ---------- petits composants ----------
    component Txt: Text {
        color: S.Theme.text; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        elide: Text.ElideRight
    }
    component Dim: Txt { color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
    component Num: Txt { font.features: { "tnum": 1 } }
    // Courbe lissée, remplie d'un dégradé de la teinte ; seconde courbe en pointillés.
    component Curve: Canvas {
        id: curve
        property var values: []
        property var values2: []
        property color tint: S.Theme.series[0]
        property bool grid: true
        onValuesChanged: requestPaint()
        onValues2Changed: requestPaint()
        onTintChanged: requestPaint()
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const c = getContext("2d"), w = width, h = height
            c.reset()
            if (w <= 0 || h <= 0) return
            if (grid) {
                c.strokeStyle = Qt.rgba(1, 1, 1, 0.05); c.lineWidth = 1
                for (let k = 1; k < 4; ++k) { c.beginPath(); c.moveTo(0, Math.round(h * k / 4) + 0.5); c.lineTo(w, Math.round(h * k / 4) + 0.5); c.stroke() }
            }
            const top = 2, span = h - 3
            // Valeurs négatives : pas encore mesurées, la courbe commence au premier relevé.
            const first = (vals) => { let i = 0; while (i < vals.length && vals[i] < 0) ++i; return i }
            const path = (vals) => {
                const step = w / (vals.length - 1), s = first(vals)
                c.beginPath(); c.moveTo(s * step, top + span - vals[s] * span)
                for (let i = s + 1; i < vals.length; ++i) {
                    const x0 = (i - 1) * step, x1 = i * step, xm = (x0 + x1) / 2
                    c.bezierCurveTo(xm, top + span - vals[i - 1] * span, xm, top + span - vals[i] * span, x1, top + span - vals[i] * span)
                }
            }
            if (values && values.length > 1 && first(values) < values.length - 1) {
                path(values); c.lineTo(w, h); c.lineTo(first(values) * w / (values.length - 1), h); c.closePath()
                const g = c.createLinearGradient(0, 0, 0, h)
                g.addColorStop(0, Qt.rgba(tint.r, tint.g, tint.b, 0.32)); g.addColorStop(1, Qt.rgba(tint.r, tint.g, tint.b, 0.02))
                c.fillStyle = g; c.fill()
                path(values); c.strokeStyle = tint; c.lineWidth = 1.8; c.stroke()
            }
            if (values2 && values2.length > 1 && first(values2) < values2.length - 1) {
                path(values2); c.strokeStyle = Qt.lighter(tint, 1.5); c.lineWidth = 1.4
                c.setLineDash([4, 3]); c.stroke(); c.setLineDash([])
            }
        }
    }
    component Meter: Rectangle {
        property real value
        property color tint
        height: 4; radius: 2; color: S.Theme.control
        Rectangle { width: Math.max(parent.value > 0 ? parent.height : 0, parent.width * Math.min(1, parent.value)); height: parent.height; radius: parent.radius; color: parent.tint }
    }
    // Icône d'application : thème d'icônes, sinon tuile à initiale.
    component AppIcon: Item {
        property string icon
        property string name
        property bool system: false
        width: 34; height: 34
        Image {
            id: img
            anchors.fill: parent; sourceSize: Qt.size(64, 64); asynchronous: true
            source: parent.system ? "" : root.iconUrl(parent.icon)
            visible: status === Image.Ready
        }
        Rectangle {
            visible: !img.visible
            anchors.fill: parent; radius: 9
            gradient: Gradient {
                GradientStop { position: 0; color: system ? "#6f7f99" : Qt.lighter(S.Theme.accent, 1.2) }  // fixe : pastille des processus système
                GradientStop { position: 1; color: system ? "#4b5a72" : S.Theme.accent }  // fixe : pastille des processus système
            }
            Txt { visible: !system; anchors.centerIn: parent; text: name.charAt(0).toUpperCase(); color: S.Theme.tintText; font.weight: Font.DemiBold; font.pixelSize: 16 }
            // Puce : la ligne Système
            Canvas {
                visible: system; anchors.centerIn: parent; width: 18; height: 18
                onPaint: {
                    const c = getContext("2d"); c.reset(); c.strokeStyle = S.Theme.tintText; c.lineWidth = 1.5; c.lineCap = "round"
                    c.beginPath(); c.roundedRect(4.5, 4.5, 9, 9, 1.5, 1.5); c.stroke()
                    for (const p of [7, 11]) for (const [a, b, d, e] of [[p, 1.5, p, 4.5], [p, 13.5, p, 16.5], [1.5, p, 4.5, p], [13.5, p, 16.5, p]]) {
                        c.beginPath(); c.moveTo(a, b); c.lineTo(d, e); c.stroke() }
                }
            }
        }
    }
    // En-tête de colonne triable.
    component SortHeader: Item {
        property string label
        property string key
        property string current
        property bool alignRight: true
        signal chosen(string key)
        width: 120; height: 20
        Dim {
            anchors.right: parent.alignRight ? parent.right : undefined
            text: parent.label + (parent.current === parent.key ? (parent.key === "name" || parent.key === "user" ? "  ↑" : "  ↓") : "")
            color: parent.current === parent.key ? S.Theme.text : S.Theme.textSecondary
            font.weight: parent.current === parent.key ? Font.Medium : Font.Normal
        }
        TapHandler { onTapped: parent.chosen(parent.key) }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }

    // ---------- en-tête : filtre et onglets ----------
    Item {
        id: head
        width: parent.width; height: S.Theme.headerHeight
        S.TextField {
            id: filter
            visible: root.page > 0
            x: 16; anchors.verticalCenter: parent.verticalCenter; width: Math.min(250, (parent.width - tabs.width) / 2 - 32)
            placeholder: root.page === 2 ? "Filtrer les processus" : "Filtrer les applications"
            onTextChanged: root.page === 2 ? monitor.setProcessFilter(text) : monitor.setAppFilter(text)
        }
        S.Segmented {
            id: tabs
            anchors.centerIn: parent
            name: "Vues"
            options: ["Aperçu", "Applications", "Processus"]; currentIndex: root.page; segmentWidth: 116
            onActivated: (i) => root.go(i)
        }
    }

    Item {
        id: body
        y: head.height; width: parent.width; height: parent.height - head.height
        clip: true

        // ===== Aperçu =====
        Item {
            id: ov
            visible: root.page === 0
            anchors.fill: parent; anchors.margins: 24; anchors.topMargin: 4
            Rectangle {
                id: verdict
                readonly property bool shown: !!monitor.top.name
                width: parent.width; height: shown ? 40 : 0; visible: shown
                radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                AppIcon { x: 10; anchors.verticalCenter: parent.verticalCenter; width: 22; height: 22; icon: monitor.top.icon || ""; name: monitor.top.name || "" }
                Txt {
                    x: 42; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 260
                    text: (monitor.top.name || "") + " utilise le plus de ressources : " + (monitor.top.cpu || "") + " du processeur et " + (monitor.top.memory || "") + " de mémoire"
                }
                Txt {
                    anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                    text: "Voir les applications ›"; color: S.Theme.accent; font.weight: Font.Medium
                    TapHandler { onTapped: root.go(1) }
                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                }
            }
            // Liste des ressources
            Flickable {
                id: resList
                y: verdict.height + (verdict.shown ? 12 : 0); width: 270; height: parent.height - y
                contentHeight: resCol.height; clip: true; boundsBehavior: Flickable.StopAtBounds
                Column {
                    id: resCol
                    width: parent.width; spacing: 4
                    Repeater {
                        model: root.resources
                        Rectangle {
                            id: ri
                            required property var modelData
                            readonly property bool sel: modelData.key === (root.r ? root.r.key : "")
                            width: resCol.width; height: 64; radius: S.Theme.radiusControl
                            color: sel ? S.Theme.selection : hov.hovered ? S.Theme.control : "transparent"
                            border.color: sel ? Qt.rgba(1, 1, 1, 0.08) : "transparent"
                            readonly property color tint: root.tint(modelData.kind)
                            Rectangle {
                                x: 8; anchors.verticalCenter: parent.verticalCenter; width: 70; height: 46; radius: 5
                                color: Qt.rgba(0, 0, 0, 0.18); border.color: Qt.rgba(ri.tint.r, ri.tint.g, ri.tint.b, 0.45)
                                Curve { anchors.fill: parent; anchors.margins: 1; tint: ri.tint; grid: false; values: ri.modelData.values }
                            }
                            Column {
                                x: 90; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 98; spacing: 1
                                Txt { text: ri.modelData.name; font.weight: Font.DemiBold; width: parent.width }
                                Dim { text: ri.modelData.sub; width: parent.width }
                                Num { text: ri.modelData.line; width: parent.width; font.pixelSize: S.Theme.fontSmall; color: ri.modelData.hot ? root.warn : S.Theme.text }
                            }
                            HoverHandler { id: hov }
                            TapHandler { onTapped: root.resKey = ri.modelData.key }
                        }
                    }
                }
            }
            // Fiche détaillée
            Rectangle {
                id: detail
                x: resList.width + 16; y: resList.y
                width: parent.width - x; height: parent.height - y
                radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                readonly property var r: root.r
                readonly property color tint: r ? root.tint(r.kind) : S.Theme.series[0]
                visible: !!r
                Flickable {
                    anchors.fill: parent; contentHeight: inner.height + 20; clip: true; boundsBehavior: Flickable.StopAtBounds
                    Item {
                        id: inner
                        width: detail.width; height: specsGrid.y + specsGrid.height
                        Item {
                            x: 20; y: 14; width: parent.width - 40; height: 30
                            Row { spacing: 10
                                Rectangle { width: 12; height: 12; radius: 6; color: detail.tint; anchors.verticalCenter: parent.verticalCenter }
                                Txt { text: detail.r ? detail.r.name : ""; font.pixelSize: 20; font.weight: Font.DemiBold } }
                            Txt { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; width: parent.width * 0.55; horizontalAlignment: Text.AlignRight
                                  text: detail.r ? detail.r.model : ""; color: S.Theme.textSecondary; font.pixelSize: 14 }
                        }
                        // Grande courbe, ou petites courbes par moteur (carte graphique)
                        Item {
                            id: chart
                            readonly property string extra: detail.r ? detail.r.extra : ""
                            x: 20; y: 54; width: parent.width - 40
                            height: extra === "cores" ? 170 : extra === "engines" ? 262 : extra === "mem" ? 206 : 240
                            Dim { visible: chart.extra !== "engines"; text: detail.r ? detail.r.curveLabel : ""; font.pixelSize: 11 }
                            Dim { visible: chart.extra !== "engines"; anchors.right: parent.right; text: detail.r ? detail.r.scale : ""; font.pixelSize: 11 }
                            Rectangle {
                                visible: chart.extra !== "engines"
                                y: 18; width: parent.width; height: parent.height - 36; radius: 6
                                color: Qt.rgba(0, 0, 0, 0.16); border.color: Qt.rgba(detail.tint.r, detail.tint.g, detail.tint.b, 0.35)
                                Curve { anchors.fill: parent; anchors.margins: 1; tint: detail.tint
                                        values: detail.r ? detail.r.values : []; values2: detail.r && detail.r.values2 ? detail.r.values2 : [] }
                            }
                            Dim { visible: chart.extra !== "engines"; anchors.bottom: parent.bottom; text: "il y a 60 s"; font.pixelSize: 11 }
                            Row {
                                anchors.right: parent.right; anchors.bottom: parent.bottom; spacing: 14
                                visible: chart.extra !== "engines" && !!(detail.r && detail.r.legend) && chart.extra !== "cores" && chart.extra !== "mem"
                                Repeater { model: detail.r && detail.r.legend ? detail.r.legend : []
                                    Row { required property var modelData; required property int index; spacing: 5
                                        Rectangle { width: 14; height: 2; color: index === 0 ? detail.tint : Qt.lighter(detail.tint, 1.5); anchors.verticalCenter: parent.verticalCenter }
                                        Dim { text: modelData; font.pixelSize: 11 } } }
                            }
                            Grid {
                                id: engineGrid
                                visible: chart.extra === "engines"
                                readonly property int n: detail.r && detail.r.engines ? detail.r.engines.length : 0
                                columns: n > 4 ? 3 : 2; spacing: 12; width: parent.width
                                Repeater { model: chart.extra === "engines" ? detail.r.engines : []
                                    Item { required property var modelData
                                        width: (chart.width - (engineGrid.columns - 1) * 12) / engineGrid.columns
                                        height: (chart.height - 12) / 2
                                        Dim { text: modelData.label; font.pixelSize: 11 }
                                        Num { anchors.right: parent.right; text: modelData.value; font.pixelSize: 11; font.weight: Font.DemiBold }
                                        Rectangle { y: 17; width: parent.width; height: parent.height - 17; radius: 6
                                            color: Qt.rgba(0, 0, 0, 0.16); border.color: Qt.rgba(detail.tint.r, detail.tint.g, detail.tint.b, 0.35)
                                            Curve { anchors.fill: parent; anchors.margins: 1; tint: detail.tint; values: modelData.values } } } }
                            }
                        }
                        // Cœurs logiques ou composition (mémoire, mémoire vidéo)
                        Item {
                            id: extraBox
                            readonly property var parts: detail.r && detail.r.parts ? detail.r.parts : []
                            x: 20; y: chart.y + chart.height + 6; width: parent.width - 40
                            height: chart.extra === "cores" ? 44 : parts.length ? 34 : 0
                            Row {
                                id: coreRow
                                visible: chart.extra === "cores"; spacing: 4; width: parent.width
                                readonly property var cores: detail.r && detail.r.cores ? detail.r.cores : []
                                Repeater { model: coreRow.cores.length
                                    Item { required property int index
                                        width: (extraBox.width - (coreRow.cores.length - 1) * 4) / Math.max(1, coreRow.cores.length); height: 44
                                        readonly property real u: coreRow.cores[index] || 0
                                        Rectangle { width: parent.width; height: 32; radius: 3; color: S.Theme.control
                                            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: parent.height * u; radius: 3; color: detail.tint; opacity: 0.55 + u * 0.45 } }
                                        Dim { anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter; text: index; font.pixelSize: 9 } } }
                            }
                            Column {
                                visible: extraBox.parts.length > 0; width: parent.width; spacing: 6
                                Rectangle {
                                    width: parent.width; height: 14; radius: 4; color: S.Theme.control; clip: true
                                    Row { Repeater { model: extraBox.parts
                                        Rectangle { required property var modelData; width: extraBox.width * Math.max(0, modelData[1]); height: 14
                                                    color: modelData[2] === "main" ? detail.tint : modelData[2] === "soft" ? Qt.rgba(detail.tint.r, detail.tint.g, detail.tint.b, 0.4) : "transparent" } } }
                                }
                                Row { spacing: 16
                                    Repeater { model: extraBox.parts
                                        Row { required property var modelData; spacing: 5
                                            Rectangle { width: 8; height: 8; radius: 2; anchors.verticalCenter: parent.verticalCenter
                                                        color: modelData[2] === "main" ? detail.tint : modelData[2] === "soft" ? Qt.rgba(detail.tint.r, detail.tint.g, detail.tint.b, 0.4) : S.Theme.control }
                                            Dim { text: modelData[0]; font.pixelSize: 11 } } } }
                            }
                        }
                        Rectangle { x: 20; y: extraBox.y + extraBox.height + 10; width: parent.width - 40; height: 1; color: S.Theme.line }
                        Grid {
                            id: live
                            x: 20; y: extraBox.y + extraBox.height + 24; columns: 3; columnSpacing: 16; rowSpacing: 12
                            Repeater { model: detail.r ? detail.r.live : []
                                Column { required property var modelData; width: (detail.width - 40 - 32) / 3; spacing: 2
                                    Dim { text: modelData[0]; font.pixelSize: 11; width: parent.width }
                                    Num { text: modelData[1]; font.pixelSize: 19; font.weight: Font.DemiBold; width: parent.width
                                          color: modelData[2] ? root.warn : S.Theme.text } } }
                        }
                        Rectangle { x: 20; y: live.y + live.height + 14; width: parent.width - 40; height: 1; color: S.Theme.line }
                        Grid {
                            id: specsGrid
                            x: 20; y: live.y + live.height + 28; columns: 4; columnSpacing: 12; rowSpacing: 8
                            Repeater { model: detail.r ? detail.r.specs : []
                                Item { required property var modelData; required property int index
                                    width: index % 2 === 0 ? 140 : (detail.width - 40 - 36 - 280) / 2; height: 16
                                    Txt { width: parent.width; text: modelData; color: index % 2 === 0 ? S.Theme.textSecondary : S.Theme.text
                                          font.pixelSize: index % 2 === 0 ? 12 : 13 } } }
                        }
                    }
                }
            }
        }

        // ===== Applications =====
        Item {
            visible: root.page === 1
            anchors.fill: parent; anchors.margins: 24; anchors.topMargin: 4
            Item {
                id: appHead
                width: parent.width; height: 20
                SortHeader { x: 16; alignRight: false; width: 200; label: "Application"; key: "name"; current: monitor.appSort; onChosen: (k) => monitor.sortApps(k) }
                Row {
                    anchors.right: parent.right; anchors.rightMargin: 16
                    SortHeader { label: "Processeur"; key: "cpu"; current: monitor.appSort; onChosen: (k) => monitor.sortApps(k) }
                    SortHeader { label: "Mémoire"; key: "memory"; current: monitor.appSort; onChosen: (k) => monitor.sortApps(k) }
                    SortHeader { label: "Graphique"; key: "gpu"; current: monitor.appSort; onChosen: (k) => monitor.sortApps(k) }
                    SortHeader { label: "Disque"; key: "disk"; current: monitor.appSort; onChosen: (k) => monitor.sortApps(k) }
                }
            }
            Rectangle {
                y: appHead.height + 12; width: parent.width; height: Math.min(parent.height - y, appList.contentHeight + 2)
                radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                ListView {
                    id: appList
                    anchors.fill: parent; anchors.margins: 1; clip: true
                    model: monitor.apps; boundsBehavior: Flickable.StopAtBounds
                    move: Transition { NumberAnimation { properties: "y"; duration: 180; easing.type: Easing.OutCubic } }
                    displaced: Transition { NumberAnimation { properties: "y"; duration: 180; easing.type: Easing.OutCubic } }
                    delegate: Item {
                        id: row
                        required property int index
                        required property string key
                        required property string name
                        required property string icon
                        required property string sub
                        required property bool system
                        required property bool mine
                        required property real cpu
                        required property string cpuText
                        required property string memoryText
                        required property string gpuText
                        required property string diskText
                        width: appList.width; height: 58
                        Rectangle { visible: row.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                        Rectangle { visible: rowHover.hovered; anchors.fill: parent; radius: 9; color: S.Theme.control }
                        AppIcon { x: 16; anchors.verticalCenter: parent.verticalCenter; icon: row.icon; name: row.name; system: row.system }
                        Txt { x: 64; y: 11; width: 300; text: row.name; font.weight: Font.Medium }
                        Dim { x: 64; y: 31; width: 330; text: row.sub }
                        S.Button {
                            visible: rowHover.hovered && row.mine
                            x: 220; anchors.verticalCenter: parent.verticalCenter; text: "Forcer la fermeture"
                            onClicked: confirm.ask("Forcer la fermeture de " + row.name + " ?",
                                                   "Ses processus seront arrêtés. Les documents non enregistrés seront perdus.",
                                                   "Forcer la fermeture", () => { const e = monitor.endApp(row.key); if (e) root.toast(e) })
                        }
                        Row {
                            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                            Item {
                                width: 120; height: 30
                                Num { anchors.right: parent.right; text: row.cpuText }
                                Meter { anchors.right: parent.right; y: 22; width: 64; value: row.cpu / 100; tint: root.tint("cpu") }
                            }
                            Repeater { model: [row.memoryText, row.gpuText, row.diskText]
                                Item { required property string modelData; width: 120; height: 30
                                    Num { anchors.right: parent.right; text: modelData; color: modelData === "—" ? S.Theme.textDisabled : S.Theme.text } } }
                        }
                        HoverHandler { id: rowHover }
                    }
                }
            }
        }

        // ===== Processus =====
        Item {
            visible: root.page === 2
            anchors.fill: parent; anchors.margins: 24; anchors.topMargin: 4
            Item {
                id: procHead
                width: parent.width; height: 20
                Row {
                    x: 16
                    SortHeader { alignRight: false; width: 300; label: "Nom"; key: "name"; current: monitor.processSort; onChosen: (k) => monitor.sortProcesses(k) }
                    SortHeader { alignRight: false; width: 90; label: "Identifiant"; key: "pid"; current: monitor.processSort; onChosen: (k) => monitor.sortProcesses(k) }
                    SortHeader { alignRight: false; width: 120; label: "Compte"; key: "user"; current: monitor.processSort; onChosen: (k) => monitor.sortProcesses(k) }
                }
                Row {
                    anchors.right: parent.right; anchors.rightMargin: 16
                    SortHeader { width: 100; label: "Processeur"; key: "cpu"; current: monitor.processSort; onChosen: (k) => monitor.sortProcesses(k) }
                    SortHeader { width: 100; label: "Mémoire"; key: "memory"; current: monitor.processSort; onChosen: (k) => monitor.sortProcesses(k) }
                    SortHeader { width: 100; label: "Graphique"; key: "gpu"; current: monitor.processSort; onChosen: (k) => monitor.sortProcesses(k) }
                    SortHeader { width: 100; label: "Disque"; key: "disk"; current: monitor.processSort; onChosen: (k) => monitor.sortProcesses(k) }
                }
            }
            Rectangle {
                y: procHead.height + 12; width: parent.width; height: parent.height - y - procBar.height - 12
                radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                ListView {
                    id: procList
                    anchors.fill: parent; anchors.margins: 1; clip: true
                    model: monitor.processes; boundsBehavior: Flickable.StopAtBounds
                    delegate: Item {
                        id: proc
                        required property int index
                        required property int pid
                        required property string name
                        required property string app
                        required property string user
                        required property bool mine
                        required property bool locked
                        required property string cpuText
                        required property string memoryText
                        required property string gpuText
                        required property string diskText
                        readonly property bool sel: pid === root.selectedPid
                        width: procList.width; height: 46
                        Rectangle { visible: proc.index > 0 && !proc.sel; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                        Rectangle { visible: proc.sel || procHover.hovered; anchors.fill: parent; radius: 9; color: proc.sel ? S.Theme.selection : S.Theme.control }
                        Row {
                            x: 16; anchors.verticalCenter: parent.verticalCenter
                            Column { width: 300
                                Txt { width: 290; text: proc.name; font.family: "JetBrains Mono"; font.pixelSize: 13 }
                                Dim { width: 290; text: proc.app } }
                            Num { width: 90; text: proc.pid; color: S.Theme.textSecondary; anchors.verticalCenter: parent.verticalCenter }
                            Txt { width: 120; text: proc.user; color: proc.user === "root" ? root.warn : S.Theme.textSecondary; anchors.verticalCenter: parent.verticalCenter }
                        }
                        Row {
                            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                            Repeater { model: [proc.cpuText, proc.memoryText, proc.gpuText, proc.diskText]
                                Item { required property string modelData; width: 100; height: 20
                                    Num { anchors.right: parent.right; text: modelData; color: modelData === "—" ? S.Theme.textDisabled : S.Theme.text } } }
                        }
                        HoverHandler { id: procHover }
                        TapHandler { onTapped: root.selectedPid = proc.pid; onDoubleTapped: { root.selectedPid = proc.pid; details.open(proc.pid) } }
                    }
                }
            }
            Item {
                id: procBar
                anchors.bottom: parent.bottom; width: parent.width; height: 34
                readonly property var row: {
                    monitor.processes.count   // relu à chaque relevé
                    for (let i = 0; i < monitor.processes.count; ++i) { const p = monitor.processes.get(i); if (p.pid === root.selectedPid) return p }
                    return null
                }
                function askStop() {
                    if (!row) return
                    if (!row.mine) { root.toast("Ce processus appartient à un autre compte : il ne peut pas être arrêté d'ici."); return }
                    if (row.locked) { root.toast("Ce processus fait partie du bureau Sora : l'arrêter fermerait la session."); return }
                    const pid = row.pid
                    confirm.ask("Arrêter " + row.name + " (" + pid + ") ?", "Le processus est prié de s'arrêter, puis arrêté de force au bout de 2 secondes. Ses données non enregistrées seront perdues.",
                                "Arrêter le processus", () => { const e = monitor.endProcess(pid); if (e) root.toast(e) })
                }
                Dim {
                    anchors.verticalCenter: parent.verticalCenter; width: parent.width - 320; font.pixelSize: S.Theme.fontBody
                    text: procBar.row ? "Sélection : " + procBar.row.name + " (" + procBar.row.pid + "), " + procBar.row.app
                                      : monitor.processes.count + " processus"
                }
                Row { anchors.right: parent.right; spacing: 8; visible: !!procBar.row
                    S.Button { text: "Détails"; onClicked: details.open(root.selectedPid) }
                    S.Button { text: "Arrêter le processus"; enabled: !!procBar.row && procBar.row.mine && !procBar.row.locked; onClicked: procBar.askStop() } }
            }
        }
    }

    // ---------- confirmation ----------
    Rectangle {
        id: confirm
        visible: false
        anchors.fill: parent; color: S.Theme.scrim
        property string title
        property string detail
        property string action
        property var onConfirm: null
        function ask(t, d, a, f) { confirm.title = t; confirm.detail = d; confirm.action = a; confirm.onConfirm = f; confirm.visible = true }
        TapHandler { onTapped: confirm.visible = false }
        Rectangle {
            anchors.centerIn: parent; width: 460; height: confirmCol.height + 86; radius: S.Theme.radiusWindow
            color: S.Theme.window; border.color: S.Theme.border
            TapHandler { }
            Column {
                id: confirmCol
                x: 22; y: 20; width: parent.width - 44; spacing: 12
                Txt { width: parent.width; text: confirm.title; font.pixelSize: S.Theme.fontTitle + 1; font.weight: Font.DemiBold }
                Dim { width: parent.width; wrapMode: Text.Wrap; font.pixelSize: S.Theme.fontBody; text: confirm.detail }
            }
            Row { anchors.right: parent.right; anchors.rightMargin: 20; anchors.bottom: parent.bottom; anchors.bottomMargin: 18; spacing: 8
                S.Button { text: "Annuler"; onClicked: confirm.visible = false }
                S.Button { text: confirm.action; primary: true; onClicked: { confirm.visible = false; if (confirm.onConfirm) confirm.onConfirm() } } }
        }
    }

    // ---------- détails d'un processus ----------
    Rectangle {
        id: details
        visible: false
        anchors.fill: parent; color: S.Theme.scrim
        property var info: ({})
        function open(pid) { info = monitor.details(pid); if (info.pid) visible = true }
        TapHandler { onTapped: details.visible = false }
        Rectangle {
            anchors.centerIn: parent; width: Math.min(640, root.width - 80); height: detCol.height + 90; radius: S.Theme.radiusWindow
            color: S.Theme.window; border.color: S.Theme.border
            TapHandler { }
            Column {
                id: detCol
                x: 22; y: 20; width: parent.width - 44; spacing: 14
                Txt { width: parent.width; text: (details.info.name || "") + " (" + (details.info.pid || "") + ")"; font.pixelSize: S.Theme.fontTitle + 1; font.weight: Font.DemiBold }
                Grid {
                    columns: 2; columnSpacing: 16; rowSpacing: 8
                    Repeater {
                        model: [["Application", details.info.app], ["Compte", details.info.user], ["Parent", details.info.parent],
                                ["Démarré le", details.info.started], ["Fils d'exécution", details.info.threads], ["Mémoire", details.info.memory],
                                ["Programme", details.info.exe], ["Commande", details.info.command], ["Groupe de contrôle", details.info.cgroup]]
                        Repeater {
                            required property var modelData
                            model: 2
                            Txt { required property int index
                                  width: index === 0 ? 130 : detCol.width - 146
                                  text: index === 0 ? modelData[0] : String(modelData[1] === undefined ? "—" : modelData[1])
                                  color: index === 0 ? S.Theme.textSecondary : S.Theme.text
                                  wrapMode: index === 0 ? Text.NoWrap : Text.WrapAnywhere; elide: Text.ElideNone
                                  maximumLineCount: 4; font.pixelSize: index === 0 ? 12 : 13 }
                        }
                    }
                }
            }
            S.Button { anchors.right: parent.right; anchors.rightMargin: 20; anchors.bottom: parent.bottom; anchors.bottomMargin: 18; text: "Fermer"; onClicked: details.visible = false }
        }
    }

    // ---------- message ----------
    Rectangle {
        id: toastBox
        opacity: 0; visible: opacity > 0
        anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; anchors.bottomMargin: 24
        width: toastText.implicitWidth + 36; height: 40; radius: 20; color: S.Theme.raised; border.color: S.Theme.border
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Txt { id: toastText; anchors.centerIn: parent }
        Timer { id: toastTimer; interval: 4500; onTriggered: toastBox.opacity = 0 }
    }

    // Essais hors écran : MYAKU_TEST="tab:1|res:gpu|select:1234|details:1234"
    Component.onCompleted: {
        for (const part of (testFlags || "").split("|")) {
            const [k, v] = part.split(":")
            if (k === "tab") page = parseInt(v)
            else if (k === "res") resKey = part.slice(4)
            else if (k === "select") selectedPid = parseInt(v)
            else if (k === "details") Qt.callLater(() => details.open(parseInt(v)))
        }
    }
}
