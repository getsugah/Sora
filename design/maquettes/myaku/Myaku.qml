// Maquette de Myaku (moniteur système) — images fixes, aucune mesure réelle.
// Rendu : bash design/maquettes/myaku/render.sh
import QtQuick
import Sora.UI as S

Rectangle {
    id: root
    width: 1240; height: 800
    color: "#0f1217"
    property int page: 0          // 0 aperçu, 1 applications, 2 processus, 3 matériel, 4 forcer la fermeture
    property int res: 0           // ressource choisie dans l'aperçu
    // Une teinte par ressource (mêmes familles que les catégories de Tana).
    readonly property color cpu: "#4f9fd6"
    readonly property color mem: "#8b6fd0"
    readonly property color gpu: "#d86a8f"
    readonly property color disk: "#e09a4a"
    readonly property color net: "#4fae8c"
    readonly property color warn: "#e3b264"

    // Ressources de l'aperçu (matériel réel du PC de Getsugah, mesures fictives).
    // specs : libellé, valeur, libellé, valeur… (lu en deux colonnes)
    readonly property var resources: [
        { name: "Processeur", sub: "Ryzen 7 7800X3D", line: "38 %  4,62 GHz", tint: cpu, base: 0.33, amp: 0.18, seed: 3, spikes: 17,
          model: "AMD Ryzen 7 7800X3D", curveLabel: "Utilisation", scale: "100 %", extra: "cores",
          live: [["Utilisation", "38 %"], ["Fréquence", "4,62 GHz"], ["Température", "61 °C"], ["Processus", "384"], ["Fils d'exécution", "1 069"], ["Allumé depuis", "12:17:40"]],
          specs: ["Fréquence de base", "4,20 GHz", "Fréquence maximale", "5,05 GHz", "Cœurs", "8", "Processeurs logiques", "16",
                  "Cache L1", "512 Ko", "Cache L2", "8 Mo", "Cache L3", "96 Mo (3D V-Cache)", "Virtualisation", "AMD-V activée",
                  "Support", "AM5", "Carte mère", "Gigabyte B650 Gaming X AX V2"] },
        { name: "Mémoire", sub: "DDR5 · 32 Go", line: "14,6 / 32 Go (46 %)", tint: mem, base: 0.45, amp: 0.03, seed: 5, spikes: 0,
          model: "32 Go DDR5", curveLabel: "Utilisation", scale: "32 Go", extra: "mem",
          parts: [["Applications 14,6 Go", 0.456, mem], ["Cache 9,9 Go (libérable)", 0.31, Qt.rgba(0.545, 0.435, 0.816, 0.4)], ["Libre 7,5 Go", 0.234, "transparent"]],
          live: [["Utilisée", "14,6 Go"], ["Disponible", "17,4 Go"], ["Cache", "9,9 Go"], ["Échange utilisé", "0 / 31,6 Go"], ["Mémoire partagée", "1,2 Go"], ["Tampons", "412 Mo"]],
          specs: ["Type", "DDR5", "Vitesse", "6000 MT/s", "Emplacements", "2 sur 4 utilisés", "Barrettes", "2 × 16 Go Corsair Vengeance",
                  "Référence", "CMK32GX5M2E6000Z36", "Format", "DIMM", "Capacité maximale", "128 Go", "Échange", "partition de 31,6 Go"] },
        { name: "Carte graphique", sub: "Radeon RX 7800 XT", line: "12 %  48 °C", tint: gpu, base: 0.12, amp: 0.08, seed: 11, spikes: 23, base2: 0.19,
          model: "AMD Radeon RX 7800 XT", curveLabel: "Utilisation 3D", scale: "100 %", extra: "vram", legend: ["3D", "Mémoire vidéo"],
          parts: [["Mémoire vidéo 3,1 Go", 0.19, gpu], ["Libre 12,9 Go", 0.81, "transparent"]],
          live: [["Utilisation", "12 %"], ["Mémoire vidéo", "3,1 / 16 Go"], ["Température", "48 °C"], ["Point chaud", "58 °C"], ["Ventilateur", "arrêté"], ["Consommation", "34 / 263 W"]],
          specs: ["Fréquence graphique", "92 MHz (max. 2 124)", "Fréquence mémoire", "1 218 MHz", "Mémoire", "16 Go GDDR6", "Bus", "PCIe 4.0 ×16",
                  "Pilote", "amdgpu (noyau 6.12)", "Mesa", "25.0.7", "OpenGL", "4.6", "Vulkan", "1.4 (RADV)"] },
        { name: "Système", sub: "SSD SATA · 960 Go", line: "Lecture 42 Mo/s", tint: disk, base: 0.22, amp: 0.16, seed: 7, spikes: 13, base2: 0.08,
          model: "EMTEC X150 960 Go", curveLabel: "Débit", scale: "550 Mo/s", extra: "", legend: ["Lecture", "Écriture"],
          live: [["Activité", "12 %"], ["Temps de réponse", "0,4 ms"], ["Température", "41 °C"], ["Lecture", "42 Mo/s"], ["Écriture", "6 Mo/s"], ["Espace libre", "662 Go"]],
          specs: ["Type", "SSD SATA", "Capacité", "960 Go", "Utilisé", "298 Go (31 %)", "Système de fichiers", "btrfs",
                  "Contient", "Debian, échange", "Santé", "bonne", "Usure", "4 %", "Heures d'utilisation", "1 830 h"] },
        { name: "Windows", sub: "SSD NVMe · 1 To", line: "0 Mo/s  (non monté)", tint: disk, base: 0.03, amp: 0.01, seed: 9, spikes: 0,
          model: "WD_BLACK SN770 1 To", curveLabel: "Débit", scale: "5 Go/s", extra: "", legend: ["Lecture", "Écriture"],
          live: [["Activité", "0 %"], ["Temps de réponse", "—"], ["Température", "71 °C", true], ["Lecture", "0 Mo/s"], ["Écriture", "0 Mo/s"], ["Espace libre", "—"]],
          specs: ["Type", "SSD NVMe (PCIe 4.0)", "Capacité", "1 To", "Système de fichiers", "NTFS", "État", "non monté",
                  "Santé", "bonne", "Usure", "11 %", "Heures d'utilisation", "6 412 h", "Limite de température", "80 °C"] },
        { name: "fedora", sub: "SSD NVMe · 1 To", line: "0 Mo/s  (non monté)", tint: disk, base: 0.03, amp: 0.01, seed: 15, spikes: 0,
          model: "Samsung SSD 980 1 To", curveLabel: "Débit", scale: "3,5 Go/s", extra: "", legend: ["Lecture", "Écriture"],
          live: [["Activité", "0 %"], ["Temps de réponse", "—"], ["Température", "38 °C"], ["Lecture", "0 Mo/s"], ["Écriture", "0 Mo/s"], ["Espace libre", "—"]],
          specs: ["Type", "SSD NVMe (PCIe 3.0)", "Capacité", "1 To", "Système de fichiers", "btrfs", "État", "non monté",
                  "Santé", "bonne", "Usure", "2 %", "Heures d'utilisation", "940 h", "Limite de température", "80 °C"] },
        { name: "Ethernet", sub: "Filaire · 2,5 Gbit/s", line: "↓ 3,4 Mo/s  ↑ 0,2 Mo/s", tint: net, base: 0.15, amp: 0.12, seed: 21, spikes: 11, base2: 0.04,
          model: "Realtek RTL8125 2.5GbE", curveLabel: "Débit", scale: "10 Mo/s", extra: "", legend: ["Réception", "Envoi"],
          live: [["Réception", "3,4 Mo/s"], ["Envoi", "0,2 Mo/s"], ["Reçu depuis l'allumage", "18,2 Go"], ["Envoyé", "1,1 Go"], ["Liaison", "2,5 Gbit/s"], ["Connexions", "142"]],
          specs: ["Interface", "enp10s0", "Adresse IPv4", "192.168.1.5", "Passerelle", "192.168.1.1", "Adresse IPv6", "fe80::3256:fff:fe20",
                  "DNS", "192.168.1.1", "Duplex", "intégral", "Connexion", "Filaire (Sora)", "Route par défaut", "oui"] },
        { name: "Wi-Fi", sub: "Wi-Fi 6E", line: "Déconnecté", tint: net, base: 0.02, amp: 0.0, seed: 23, spikes: 0,
          model: "Intel Wi-Fi 6E AX210", curveLabel: "Débit", scale: "10 Mo/s", extra: "", legend: ["Réception", "Envoi"],
          live: [["Réception", "—"], ["Envoi", "—"], ["État", "déconnecté"], ["Signal", "—"], ["Bande", "—"], ["Liaison", "—"]],
          specs: ["Interface", "wlp9s0", "Norme", "Wi-Fi 6E (802.11ax)", "Bandes", "2,4 / 5 / 6 GHz", "Bluetooth", "5.3 (même carte)",
                  "Adresse MAC", "aléatoire", "État", "activé, non connecté"] }
    ]

    // Courbe d'essai reproductible : base + ondulations + pics.
    function series(n, base, amp, seed, spikes) {
        const out = []
        let s = seed
        for (let i = 0; i < n; ++i) {
            s = (s * 9301 + 49297) % 233280
            const noise = s / 233280 - 0.5
            let v = base + amp * (0.55 * Math.sin(i / 7 + seed) + 0.3 * Math.sin(i / 2.3 + seed * 2) + 0.5 * noise)
            if (spikes && (i % spikes) > spikes - 4) v += amp * 1.2
            out.push(Math.max(0.02, Math.min(0.98, v)))
        }
        return out
    }

    // ---------- petits composants ----------
    component Txt: Text {
        color: S.Theme.text; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        elide: Text.ElideRight
    }
    component Dim: Txt { color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
    component Heading: Txt { font.pixelSize: S.Theme.fontTitle; font.weight: Font.DemiBold }
    component Big: Txt { font.pixelSize: 30; font.weight: Font.DemiBold; font.features: { "tnum": 1 } }

    // Courbe lissée remplie d'un dégradé de la teinte.
    component Curve: Canvas {
        id: curve
        property var values: []
        property var values2: []          // seconde courbe (envoi, écriture), en trait seul
        property color tint: root.cpu
        property bool grid: true
        onValuesChanged: requestPaint()
        onValues2Changed: requestPaint()
        onTintChanged: requestPaint()
        onPaint: {
            const c = getContext("2d"), w = width, h = height
            c.reset()
            if (grid) {
                c.strokeStyle = Qt.rgba(1, 1, 1, 0.05); c.lineWidth = 1
                for (let k = 1; k < 4; ++k) { c.beginPath(); c.moveTo(0, Math.round(h * k / 4) + 0.5); c.lineTo(w, Math.round(h * k / 4) + 0.5); c.stroke() }
            }
            const path = (vals) => {
                const step = w / (vals.length - 1)
                c.beginPath(); c.moveTo(0, h - vals[0] * h)
                for (let i = 1; i < vals.length; ++i) {
                    const x0 = (i - 1) * step, x1 = i * step, xm = (x0 + x1) / 2
                    c.bezierCurveTo(xm, h - vals[i - 1] * h, xm, h - vals[i] * h, x1, h - vals[i] * h)
                }
            }
            if (values.length > 1) {
                path(values); c.lineTo(w, h); c.lineTo(0, h); c.closePath()
                const g = c.createLinearGradient(0, 0, 0, h)
                g.addColorStop(0, Qt.rgba(tint.r, tint.g, tint.b, 0.32)); g.addColorStop(1, Qt.rgba(tint.r, tint.g, tint.b, 0.02))
                c.fillStyle = g; c.fill()
                path(values); c.strokeStyle = tint; c.lineWidth = 1.8; c.stroke()
            }
            if (values2.length > 1) {
                path(values2); c.strokeStyle = Qt.lighter(tint, 1.5); c.lineWidth = 1.4
                c.setLineDash([4, 3]); c.stroke(); c.setLineDash([])
            }
        }
    }
    // Pastille de ressource : point coloré + nom.
    component Tag: Row {
        property color tint
        property string text
        spacing: 8
        Rectangle { width: 10; height: 10; radius: 5; color: parent.tint; anchors.verticalCenter: parent.verticalCenter }
        Txt { text: parent.text; font.weight: Font.DemiBold; anchors.verticalCenter: parent.verticalCenter }
    }
    // Barre de proportion fine.
    component Meter: Rectangle {
        property real value
        property color tint
        property real cache: 0        // part secondaire (cache mémoire) en clair
        height: 6; radius: 3; color: S.Theme.control
        Rectangle { x: parent.width * parent.value; width: parent.width * parent.cache; height: parent.height; radius: 3; color: Qt.rgba(parent.tint.r, parent.tint.g, parent.tint.b, 0.3) }
        Rectangle { width: Math.max(height, parent.width * parent.value); height: parent.height; radius: 3; color: parent.tint }
    }
    // Carte de l'aperçu.
    component ResourceCard: Rectangle {
        id: card
        property string title
        property color tint
        property string value
        property string unit
        property string detail
        property string extra
        property var values: []
        property var values2: []
        default property alias body: inner.data
        radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
        Tag { x: 18; y: 16; tint: card.tint; text: card.title }
        Dim { anchors.right: parent.right; anchors.rightMargin: 18; y: 18; text: card.extra; font.pixelSize: S.Theme.fontSmall }
        Row {
            x: 18; y: 42; spacing: 6
            Big { text: card.value }
            Txt { text: card.unit; color: S.Theme.textSecondary; font.pixelSize: 15; anchors.baseline: parent.children[0].baseline }
        }
        Dim { x: 18; y: 84; width: parent.width - 36; text: card.detail; font.pixelSize: S.Theme.fontBody }
        Curve { x: 1; y: parent.height - 96; width: parent.width - 2; height: 95; tint: card.tint; values: card.values; values2: card.values2; grid: false }
        Item { id: inner; anchors.fill: parent }
    }
    // Pictogrammes de la maquette (dessinés ici ; à intégrer à Glyph.qml).
    component Pict: Canvas {
        property string kind
        property color ink: S.Theme.textSecondary
        width: 18; height: 18
        onPaint: {
            const c = getContext("2d"); c.reset()
            c.strokeStyle = ink; c.lineWidth = 1.5; c.lineCap = "round"; c.lineJoin = "round"
            const R = (x, y, w, h, r) => { c.beginPath(); c.roundedRect(x, y, w, h, r, r); c.stroke() }
            if (kind === "pulse") { c.beginPath(); c.moveTo(1.5, 9.5); c.lineTo(5, 9.5); c.lineTo(7, 4); c.lineTo(10.5, 14.5); c.lineTo(12.5, 9.5); c.lineTo(16.5, 9.5); c.stroke() }
            else if (kind === "apps") { R(2.5, 2.5, 5.5, 5.5, 1.5); R(10, 2.5, 5.5, 5.5, 1.5); R(2.5, 10, 5.5, 5.5, 1.5); R(10, 10, 5.5, 5.5, 1.5) }
            else if (kind === "procs") { for (const y of [4, 9, 14]) { c.beginPath(); c.moveTo(6, y); c.lineTo(16, y); c.stroke(); c.beginPath(); c.arc(2.8, y, 1, 0, 6.3); c.stroke() } }
            else if (kind === "chip") { R(4.5, 4.5, 9, 9, 1.5); for (const p of [7, 11]) { for (const [a, b, d, e] of [[p, 1.5, p, 4.5], [p, 13.5, p, 16.5], [1.5, p, 4.5, p], [13.5, p, 16.5, p]]) { c.beginPath(); c.moveTo(a, b); c.lineTo(d, e); c.stroke() } } }
            else if (kind === "temp") { c.beginPath(); c.moveTo(7.5, 11); c.lineTo(7.5, 3.5); c.arc(9, 3.5, 1.5, Math.PI, 0); c.lineTo(10.5, 11); c.stroke(); c.beginPath(); c.arc(9, 13.3, 3, -1.0, 4.15); c.stroke() }
        }
    }
    component SideItem: Rectangle {
        property string kind
        property string label
        property bool selected
        width: parent.width; height: 34; radius: S.Theme.radiusControl
        color: selected ? S.Theme.selection : "transparent"
        Pict { x: 10; anchors.verticalCenter: parent.verticalCenter; kind: parent.kind; ink: parent.selected ? S.Theme.text : S.Theme.accent }
        Txt { x: 38; anchors.verticalCenter: parent.verticalCenter; text: parent.label; font.weight: parent.selected ? Font.DemiBold : Font.Medium }
    }

    // ---------- fenêtre ----------
    Rectangle {
        id: win
        x: 40; y: 32; width: parent.width - 80; height: parent.height - 64
        radius: S.Theme.radiusWindow; color: S.Theme.window; clip: true
        border.color: S.Theme.border

        // Barre latérale : pages et résumé permanent
        Rectangle {
            id: side
            width: 216; height: parent.height; color: S.Theme.sidebar; radius: S.Theme.radiusWindow
            Rectangle { anchors.right: parent.right; width: 12; height: parent.height; color: parent.color }
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: S.Theme.sideEdge }
            Column {
                x: 10; y: 52; width: parent.width - 20; spacing: 2
                SideItem { kind: "pulse"; label: "Aperçu"; selected: root.page === 0 }
                SideItem { kind: "apps"; label: "Applications"; selected: root.page === 1 || root.page === 4 }
                SideItem { kind: "procs"; label: "Processus"; selected: root.page === 2 }
                SideItem { kind: "chip"; label: "Matériel"; selected: root.page === 3 }
            }
            // Mini-jauges toujours visibles en bas de la barre latérale
            Column {
                x: 20; anchors.bottom: parent.bottom; anchors.bottomMargin: 22; width: parent.width - 40; spacing: 12
                Repeater {
                    model: [["Processeur", root.cpu, 0.38, "38 %"], ["Mémoire", root.mem, 0.46, "14,6 Go"], ["Carte graphique", root.gpu, 0.12, "12 %"]]
                    Column {
                        required property var modelData
                        width: parent.width; spacing: 5
                        Item {
                            width: parent.width; height: 14
                            Dim { text: modelData[0] }
                            Dim { anchors.right: parent.right; text: modelData[3]; color: S.Theme.text }
                        }
                        Meter { width: parent.width; value: modelData[2]; tint: modelData[1] }
                    }
                }
            }
        }

        // En-tête : titre de page, période, recherche sur les listes
        Item {
            id: head
            x: side.width; width: parent.width - side.width; height: S.Theme.headerHeight
            Rectangle {
                visible: root.page === 1 || root.page === 2 || root.page === 4
                anchors.centerIn: parent; width: 340; height: 32; radius: S.Theme.radiusControl
                color: S.Theme.field; border.color: S.Theme.border
                S.Glyph { x: 10; anchors.verticalCenter: parent.verticalCenter; kind: "search" }
                Txt { x: 34; anchors.verticalCenter: parent.verticalCenter; text: root.page === 2 ? "Filtrer les processus" : "Filtrer les applications"; color: S.Theme.textDisabled }
            }
            S.Segmented {
                visible: root.page === 0
                anchors.centerIn: parent
                options: ["1 min", "5 min", "15 min"]; currentIndex: 0; segmentWidth: 70
            }
        }

        Item {
            id: body
            x: side.width; y: head.height; width: parent.width - side.width; height: parent.height - head.height
            clip: true

            // ===== Aperçu : liste des ressources + fiche détaillée =====
            Item {
                id: ov
                visible: root.page === 0
                anchors.fill: parent; anchors.margins: 24; anchors.topMargin: 4
                readonly property var r: root.resources[root.res]
                // Le plus gros consommateur, en une ligne
                Rectangle {
                    id: verdict
                    width: parent.width; height: 40; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                    Rectangle { x: 12; anchors.verticalCenter: parent.verticalCenter; width: 22; height: 22; radius: 6; color: "#e8622c"
                        Txt { anchors.centerIn: parent; text: "F"; color: "#fff"; font.weight: Font.Bold; font.pixelSize: 12 } }
                    Txt { x: 44; anchors.verticalCenter: parent.verticalCenter
                          text: "Firefox utilise le plus de ressources : 21 % du processeur et 2,1 Go de mémoire" }
                    Txt { anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                          text: "Voir les applications ›"; color: S.Theme.accent; font.weight: Font.Medium }
                }
                // Liste des ressources
                Column {
                    id: resList
                    y: verdict.height + 12; width: 238; spacing: 4
                    Repeater {
                        model: root.resources
                        Rectangle {
                            id: ri
                            required property var modelData
                            required property int index
                            readonly property bool sel: index === root.res
                            width: resList.width; height: 64; radius: S.Theme.radiusControl
                            color: sel ? S.Theme.selection : "transparent"
                            border.color: sel ? Qt.rgba(1, 1, 1, 0.08) : "transparent"
                            Rectangle {
                                x: 8; anchors.verticalCenter: parent.verticalCenter; width: 70; height: 46; radius: 5
                                color: Qt.rgba(0, 0, 0, 0.18); border.color: Qt.rgba(ri.modelData.tint.r, ri.modelData.tint.g, ri.modelData.tint.b, 0.45)
                                Curve { anchors.fill: parent; anchors.margins: 1; tint: ri.modelData.tint; grid: false
                                        values: root.series(40, ri.modelData.base, ri.modelData.amp, ri.modelData.seed, ri.modelData.spikes) }
                            }
                            Column {
                                x: 90; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 98; spacing: 1
                                Txt { text: ri.modelData.name; font.weight: Font.DemiBold; width: parent.width }
                                Dim { text: ri.modelData.sub; width: parent.width }
                                Dim { text: ri.modelData.line; width: parent.width; color: S.Theme.text; font.features: { "tnum": 1 } }
                            }
                        }
                    }
                }
                // Fiche détaillée
                Rectangle {
                    id: detail
                    x: resList.width + 14; y: verdict.height + 12
                    width: parent.width - x; height: parent.height - y
                    radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                    Item {
                        x: 20; y: 14; width: parent.width - 40; height: 30
                        Row { spacing: 10
                            Rectangle { width: 12; height: 12; radius: 6; color: ov.r.tint; anchors.verticalCenter: parent.verticalCenter }
                            Txt { text: ov.r.name; font.pixelSize: 20; font.weight: Font.DemiBold } }
                        Txt { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; text: ov.r.model; color: S.Theme.textSecondary; font.pixelSize: 14 }
                    }
                    // Grande courbe avec repères
                    Item {
                        id: chart
                        x: 20; y: 54; width: parent.width - 40; height: ov.r.extra === "cores" ? 170 : ov.r.extra ? 206 : 240
                        Dim { text: ov.r.curveLabel; font.pixelSize: 11 }
                        Dim { anchors.right: parent.right; text: ov.r.scale; font.pixelSize: 11 }
                        Rectangle {
                            y: 18; width: parent.width; height: parent.height - 36; radius: 6
                            color: Qt.rgba(0, 0, 0, 0.16); border.color: Qt.rgba(ov.r.tint.r, ov.r.tint.g, ov.r.tint.b, 0.35)
                            Curve { anchors.fill: parent; anchors.margins: 1; tint: ov.r.tint
                                    values: root.series(90, ov.r.base, ov.r.amp, ov.r.seed, ov.r.spikes)
                                    values2: ov.r.base2 ? root.series(90, ov.r.base2, ov.r.amp * 0.5, ov.r.seed + 4, 0) : [] }
                        }
                        Dim { anchors.bottom: parent.bottom; text: "il y a 60 s"; font.pixelSize: 11 }
                        Row {
                            anchors.right: parent.right; anchors.bottom: parent.bottom; spacing: 14
                            visible: !!ov.r.legend
                            Repeater { model: ov.r.legend || []
                                Row { required property var modelData; required property int index; spacing: 5
                                    Rectangle { width: 14; height: 2; color: index === 0 ? ov.r.tint : Qt.lighter(ov.r.tint, 1.5); anchors.verticalCenter: parent.verticalCenter }
                                    Dim { text: modelData; font.pixelSize: 11 } } }
                        }
                    }
                    // Extra : cœurs logiques (processeur) ou composition (mémoire, mémoire vidéo)
                    Item {
                        id: extraBox
                        x: 20; y: chart.y + chart.height + 6; width: parent.width - 40
                        height: ov.r.extra === "cores" ? 44 : ov.r.extra ? 34 : 0
                        Row {
                            visible: ov.r.extra === "cores"; spacing: 4; width: parent.width
                            Repeater { model: 16
                                Item { required property int index; width: (extraBox.width - 15 * 4) / 16; height: 44
                                    readonly property real u: [0.62, 0.18, 0.44, 0.09, 0.81, 0.23, 0.35, 0.12, 0.55, 0.07, 0.29, 0.66, 0.14, 0.38, 0.05, 0.47][index]
                                    Rectangle { width: parent.width; height: 32; radius: 3; color: S.Theme.control
                                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: parent.height * u; radius: 3; color: root.cpu; opacity: 0.55 + u * 0.45 } }
                                    Dim { anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter; text: index; font.pixelSize: 9 } } }
                        }
                        Column {
                            visible: ov.r.extra === "mem" || ov.r.extra === "vram"; width: parent.width; spacing: 6
                            Rectangle {
                                width: parent.width; height: 14; radius: 4; color: S.Theme.control; clip: true
                                Row { Repeater { model: ov.r.parts || []
                                    Rectangle { required property var modelData; width: extraBox.width * modelData[1]; height: 14; color: modelData[2] } } }
                            }
                            Row { spacing: 16
                                Repeater { model: ov.r.parts || []
                                    Row { required property var modelData; spacing: 5
                                        Rectangle { width: 8; height: 8; radius: 2; color: modelData[2]; anchors.verticalCenter: parent.verticalCenter }
                                        Dim { text: modelData[0]; font.pixelSize: 11 } } } }
                        }
                    }
                    // Valeurs en direct (gauche) et caractéristiques (droite)
                    Rectangle { x: 20; y: extraBox.y + extraBox.height + 10; width: parent.width - 40; height: 1; color: S.Theme.line }
                    Grid {
                        id: live
                        x: 20; y: extraBox.y + extraBox.height + 24; columns: 3; columnSpacing: 16; rowSpacing: 12
                        Repeater { model: ov.r.live
                            Column { required property var modelData; width: (detail.width - 40 - 32) / 3; spacing: 2
                                Dim { text: modelData[0]; font.pixelSize: 11 }
                                Txt { text: modelData[1]; font.pixelSize: 19; font.weight: Font.DemiBold; font.features: { "tnum": 1 }
                                      color: modelData[2] ? root.warn : S.Theme.text } } }
                    }
                    Rectangle { x: 20; y: live.y + live.height + 14; width: parent.width - 40; height: 1; color: S.Theme.line }
                    Grid {
                        x: 20; y: live.y + live.height + 28; columns: 4; columnSpacing: 12; rowSpacing: 8
                        Repeater { model: ov.r.specs
                            Item { required property var modelData; required property int index
                                width: index % 2 === 0 ? 140 : (detail.width - 40 - 36 - 280) / 2; height: 16
                                Txt { width: parent.width; text: modelData; color: index % 2 === 0 ? S.Theme.textSecondary : S.Theme.text
                                      font.pixelSize: index % 2 === 0 ? 12 : 13 } } }
                    }
                }
            }

            // ===== Applications =====
            Column {
                visible: root.page === 1 || root.page === 4
                x: 24; y: 4; width: parent.width - 48; spacing: 12
                Item {
                    width: parent.width; height: 20
                    Dim { x: 16; text: "Application"; width: 300 }
                    Row {
                        anchors.right: parent.right; anchors.rightMargin: 16; spacing: 0
                        Repeater { model: [["Processeur", root.cpu], ["Mémoire", root.mem], ["Graphique", root.gpu], ["Disque", root.disk]]
                            Item { required property var modelData; width: 120; height: 20
                                Dim { anchors.right: parent.right; text: modelData[0] + (modelData[0] === "Processeur" ? "  ↓" : ""); color: modelData[0] === "Processeur" ? S.Theme.text : S.Theme.textSecondary } } }
                    }
                }
                Rectangle {
                    width: parent.width; height: appsCol.height; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                    Column {
                        id: appsCol
                        width: parent.width
                        Repeater {
                            model: [
                                ["Firefox", "F", "#e8622c", "12 processus", 0.21, "21 %", "2,1 Go", "3 %", "0,4 Mo/s"],
                                ["Steam", "S", "#2a475e", "9 processus", 0.09, "9 %", "1,3 Go", "1 %", "38 Mo/s"],
                                ["OBS Studio", "O", "#3b3b46", "2 processus", 0.07, "7 %", "640 Mo", "6 %", "4,1 Mo/s"],
                                ["Discord", "D", "#5865f2", "6 processus", 0.03, "3 %", "780 Mo", "0 %", "—"],
                                ["Hako", "H", "#e8963c", "1 processus", 0.01, "1 %", "96 Mo", "—", "—"],
                                ["Kotoba", "K", "#3c4250", "2 processus", 0.0, "0 %", "54 Mo", "—", "—"],
                                ["Système", "", "#5b6b84", "Bureau Sora, services et noyau · 148 processus", 0.04, "4 %", "1,9 Go", "2 %", "1,2 Mo/s"]
                            ]
                            Item {
                                id: row
                                required property var modelData
                                required property int index
                                readonly property bool hot: index === 0
                                width: appsCol.width; height: 58
                                Rectangle { visible: row.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                                Rectangle { visible: row.hot && root.page === 1; anchors.fill: parent; anchors.margins: 1; radius: 9; color: S.Theme.control }
                                Rectangle {
                                    x: 16; anchors.verticalCenter: parent.verticalCenter; width: 34; height: 34; radius: 9
                                    gradient: Gradient { GradientStop { position: 0; color: Qt.lighter(row.modelData[2], 1.25) } GradientStop { position: 1; color: row.modelData[2] } }
                                    Txt { anchors.centerIn: parent; text: row.modelData[1]; color: "#fff"; font.weight: Font.DemiBold; font.pixelSize: 16 }
                                    Pict { visible: !row.modelData[1]; anchors.centerIn: parent; kind: "chip"; ink: "#fff" }
                                }
                                Txt { x: 64; y: 11; text: row.modelData[0]; font.weight: Font.Medium }
                                Dim { x: 64; y: 31; width: 330; text: row.modelData[3] }
                                S.Button { visible: row.hot && root.page === 1; x: 200; anchors.verticalCenter: parent.verticalCenter; text: "Forcer la fermeture" }
                                Row {
                                    anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                                    Item {
                                        width: 120; height: 30
                                        Txt { anchors.right: parent.right; y: 0; text: row.modelData[5]; font.features: { "tnum": 1 } }
                                        Meter { anchors.right: parent.right; y: 22; width: 64; height: 4; value: row.modelData[4] / 0.25; tint: root.cpu }
                                    }
                                    Repeater { model: [row.modelData[6], row.modelData[7], row.modelData[8]]
                                        Item { required property string modelData; width: 120; height: 30
                                            Txt { anchors.right: parent.right; text: modelData; color: modelData === "—" ? S.Theme.textDisabled : S.Theme.text; font.features: { "tnum": 1 } } } }
                                }
                            }
                        }
                    }
                }
                Dim { text: "Regroupées par application. Le détail de chaque processus est dans Processus."; font.pixelSize: S.Theme.fontSmall }
            }

            // ===== Processus =====
            Column {
                visible: root.page === 2
                x: 24; y: 4; width: parent.width - 48; spacing: 12
                Item {
                    width: parent.width; height: 20
                    Row {
                        x: 16; spacing: 0
                        Dim { width: 260; text: "Nom" }
                        Dim { width: 90; text: "Identifiant" }
                        Dim { width: 120; text: "Compte" }
                    }
                    Row {
                        anchors.right: parent.right; anchors.rightMargin: 16
                        Repeater { model: ["Processeur", "Mémoire ↓", "Disque"]
                            Item { required property string modelData; width: 110; height: 20
                                Dim { anchors.right: parent.right; text: modelData; color: modelData.endsWith("↓") ? S.Theme.text : S.Theme.textSecondary } } }
                    }
                }
                Rectangle {
                    width: parent.width; height: procCol.height; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                    Column {
                        id: procCol
                        width: parent.width
                        Repeater {
                            model: [
                                ["firefox", "Firefox", "4182", "getsugah", "6,2 %", "812 Mo", "0,1 Mo/s"],
                                ["Isolated Web Content", "Firefox · youtube.com", "4410", "getsugah", "11,8 %", "540 Mo", "—"],
                                ["steamwebhelper", "Steam", "5120", "getsugah", "2,4 %", "488 Mo", "—"],
                                ["kwin_wayland", "Bureau Sora", "1176", "getsugah", "1,9 %", "312 Mo", "—"],
                                ["obs", "OBS Studio", "6022", "getsugah", "6,4 %", "301 Mo", "4,1 Mo/s"],
                                ["sora-probe", "Bureau Sora", "1190", "getsugah", "0,6 %", "188 Mo", "—"],
                                ["Discord", "Discord", "5544", "getsugah", "1,1 %", "176 Mo", "—"],
                                ["Xwayland", "Bureau Sora", "1181", "getsugah", "0,2 %", "92 Mo", "—"],
                                ["packagekitd", "Service système", "1022", "root", "0,0 %", "64 Mo", "—"],
                                ["pipewire", "Son", "1203", "getsugah", "0,4 %", "21 Mo", "—"]
                            ]
                            Item {
                                id: proc
                                required property var modelData
                                required property int index
                                width: procCol.width; height: 46
                                Rectangle { visible: proc.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                                Rectangle { visible: proc.index === 1; anchors.fill: parent; anchors.margins: 1; radius: 9; color: S.Theme.selection }
                                Row {
                                    x: 16; anchors.verticalCenter: parent.verticalCenter
                                    Column { width: 260
                                        Txt { text: proc.modelData[0]; font.family: "JetBrains Mono"; font.pixelSize: 13 }
                                        Dim { text: proc.modelData[1] } }
                                    Txt { width: 90; text: proc.modelData[2]; color: S.Theme.textSecondary; anchors.verticalCenter: parent.verticalCenter; font.features: { "tnum": 1 } }
                                    Txt { width: 120; text: proc.modelData[3]; color: proc.modelData[3] === "root" ? root.warn : S.Theme.textSecondary; anchors.verticalCenter: parent.verticalCenter }
                                }
                                Row {
                                    anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                                    Repeater { model: [proc.modelData[4], proc.modelData[5], proc.modelData[6]]
                                        Item { required property string modelData; width: 110; height: 20
                                            Txt { anchors.right: parent.right; text: modelData; color: modelData === "—" ? S.Theme.textDisabled : S.Theme.text; font.features: { "tnum": 1 } } } }
                                }
                            }
                        }
                    }
                }
                Item {
                    width: parent.width; height: 34
                    Dim { anchors.verticalCenter: parent.verticalCenter; text: "Sélection : Isolated Web Content (4410), onglet youtube.com de Firefox"; font.pixelSize: S.Theme.fontBody }
                    Row { anchors.right: parent.right; spacing: 8
                        S.Button { text: "Détails" }
                        S.Button { text: "Arrêter le processus" } }
                }
            }

            // ===== Matériel =====
            Item {
                visible: root.page === 3
                anchors.fill: parent; anchors.margins: 24; anchors.topMargin: 4
                Row {
                    width: parent.width; spacing: 16
                    // Températures
                    Rectangle {
                        width: (parent.width - 16) * 0.5; height: tempCol.height + 32; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                        Column {
                            id: tempCol
                            x: 18; y: 16; width: parent.width - 36; spacing: 14
                            Row { spacing: 8; Pict { kind: "temp"; ink: S.Theme.text } Heading { text: "Températures" } }
                            Repeater {
                                model: [["Processeur", "61 °C", 61, 89, root.cpu, ""], ["Carte graphique", "48 °C", 48, 100, root.gpu, "point chaud 58 °C"],
                                        ["Mémoire vidéo", "62 °C", 62, 100, root.gpu, ""], ["SSD Windows (WD_BLACK)", "71 °C", 71, 80, root.warn, "proche de la limite de 80 °C"],
                                        ["SSD Fedora (Samsung 980)", "38 °C", 38, 80, root.disk, ""], ["Carte mère", "36 °C", 36, 90, "#6f86a8", ""]]
                                Column {
                                    required property var modelData
                                    width: tempCol.width; spacing: 6
                                    Item { width: parent.width; height: 18
                                        Txt { text: modelData[0] }
                                        Dim { anchors.right: parent.right; anchors.rightMargin: 60; visible: !!modelData[5]; text: modelData[5]; color: modelData[4] === root.warn ? root.warn : S.Theme.textSecondary; anchors.verticalCenter: parent.verticalCenter }
                                        Txt { anchors.right: parent.right; text: modelData[1]; font.weight: Font.DemiBold; color: modelData[4] === root.warn ? root.warn : S.Theme.text } }
                                    Meter { width: parent.width; value: modelData[2] / modelData[3]; tint: modelData[4] }
                                }
                            }
                            Dim { text: "Barres : part de la température maximale admise par chaque composant." }
                        }
                    }
                    Column {
                        width: (parent.width - 16) * 0.5; spacing: 16
                        // Composants
                        Rectangle {
                            width: parent.width; height: compCol.height + 32; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                            Column {
                                id: compCol
                                x: 18; y: 16; width: parent.width - 36; spacing: 10
                                Row { spacing: 8; Pict { kind: "chip"; ink: S.Theme.text } Heading { text: "Composants" } }
                                Grid {
                                    columns: 2; columnSpacing: 24; rowSpacing: 8
                                    Dim { text: "Processeur" } Txt { text: "AMD Ryzen 7 7800X3D, 8 cœurs, 16 fils" }
                                    Dim { text: "Mémoire" } Txt { text: "32 Go DDR5" }
                                    Dim { text: "Carte graphique" } Txt { text: "AMD Radeon RX 7800 XT, 16 Go" }
                                    Dim { text: "Pilote graphique" } Txt { text: "amdgpu · Mesa 25.0" }
                                    Dim { text: "Système" } Txt { text: "Debian 13 · noyau 6.12" }
                                    Dim { text: "Allumé depuis" } Txt { text: "3 h 12 min" }
                                }
                            }
                        }
                        // Disques
                        Rectangle {
                            width: parent.width; height: diskCol.height + 32; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                            Column {
                                id: diskCol
                                x: 18; y: 16; width: parent.width - 36; spacing: 12
                                Row { spacing: 8; S.Glyph { kind: "drive"; ink: S.Theme.text } Heading { text: "Disques" } }
                                Repeater {
                                    model: [["Système", "SSD EMTEC 960 Go · santé bonne · 4 % d'usure", 0.31, "298 Go sur 960 Go"],
                                            ["Windows", "WD_BLACK SN770 1 To · santé bonne", 0.58, "540 Go sur 1 To"],
                                            ["fedora", "Samsung 980 1 To · santé bonne", 0.22, "205 Go sur 1 To"]]
                                    Column {
                                        required property var modelData
                                        width: diskCol.width; spacing: 5
                                        Item { width: parent.width; height: 18
                                            Txt { text: modelData[0]; font.weight: Font.Medium }
                                            Dim { anchors.right: parent.right; text: modelData[3]; anchors.verticalCenter: parent.verticalCenter } }
                                        Meter { width: parent.width; value: modelData[2]; tint: root.disk }
                                        Dim { text: modelData[1] }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // ===== Confirmation : forcer la fermeture =====
        Rectangle {
            visible: root.page === 4
            anchors.fill: parent; color: "#80000000"; radius: S.Theme.radiusWindow
            Rectangle {
                anchors.centerIn: parent; width: 440; height: 176; radius: S.Theme.radiusWindow
                color: S.Theme.window; border.color: S.Theme.border
                Txt { x: 22; y: 20; text: "Forcer la fermeture de Firefox ?"; font.pixelSize: S.Theme.fontTitle + 1; font.weight: Font.DemiBold }
                Dim { x: 22; y: 54; width: parent.width - 44; wrapMode: Text.Wrap; font.pixelSize: S.Theme.fontBody
                      text: "Ses 12 processus seront arrêtés. Les onglets et documents non enregistrés seront perdus." }
                Row { anchors.right: parent.right; anchors.rightMargin: 20; anchors.bottom: parent.bottom; anchors.bottomMargin: 18; spacing: 8
                    S.Button { text: "Annuler" }
                    S.Button { text: "Forcer la fermeture"; primary: true } }
            }
        }

        // Boutons de fenêtre (décoration KWin de Sora)
        Row {
            anchors.right: parent.right; anchors.rightMargin: 14; y: 13; spacing: 8
            Repeater { model: ["min", "max", "close"]
                Rectangle { required property string modelData; width: 24; height: 24; radius: 12; color: S.Theme.control
                    S.Glyph { anchors.centerIn: parent; kind: modelData; width: 14; height: 14 } } }
        }
    }
}
