// Maquette V3 « Intention » — principes macOS, signature Sora.
// Scène logique 1600 × 900, exportée à 160 % (2560 × 1440).
import QtQuick

Item {
    id: screen
    width: 2560
    height: 1440
    property bool dark: true

    // Palette : sombre graphite par défaut, clair nacré en option.
    readonly property color winBg:      dark ? "#2a2f37" : "#ffffff"
    readonly property color sideBg:     dark ? "#1a1e25" : "#e3e8f1"
    readonly property color cardBg:     dark ? "#323843" : "#f5f7fb"
    readonly property color sideEdge:   dark ? "#66000000" : "#24000000"
    readonly property color line:       dark ? "#14ffffff" : "#14000000"
    readonly property color border:     dark ? "#2effffff" : "#1f000000"
    readonly property color text:       dark ? "#e7eaef" : "#202a38"
    readonly property color text2:      dark ? "#8e98a6" : "#687789"
    readonly property color textOff:    dark ? "#6b7480" : "#9aa5b3"
    readonly property color accent:     "#609bc5"
    readonly property color selBg:      dark ? "#4d609bc5" : "#40609bc5"
    readonly property color selText:    dark ? "#ffffff" : "#1d4f75"
    readonly property color btnBg:      dark ? "#14ffffff" : "#0f000000"
    readonly property color islandBg:   dark ? "#c41b1f26" : "#d2f5f6fa"
    readonly property color islandLine: dark ? "#24ffffff" : "#80ffffff"
    readonly property color dockBg:     dark ? "#b01b1f26" : "#bff5f6fa"

    component Label: Text {
        font.family: "Inter"
        font.pixelSize: 13
        color: screen.text
        verticalAlignment: Text.AlignVCenter
        renderType: Text.NativeRendering
    }

    // Pictogrammes symboliques dessinés au trait, 16 × 16.
    component Glyph: Canvas {
        property string kind
        property color ink: screen.text2
        width: 16; height: 16
        onInkChanged: requestPaint()
        onKindChanged: requestPaint()
        onPaint: {
            const c = getContext("2d")
            c.reset()
            c.scale(width/16, height/16)
            c.strokeStyle = ink; c.fillStyle = ink
            c.lineWidth = 1.4; c.lineCap = "round"; c.lineJoin = "round"
            const L = (pts) => { c.beginPath(); c.moveTo(pts[0], pts[1]); for (let i = 2; i < pts.length; i += 2) c.lineTo(pts[i], pts[i+1]); c.stroke() }
            const R = (x, y, w, h, r) => { c.beginPath(); c.roundedRect(x, y, w, h, r, r); c.stroke() }
            const O = (x, y, r, f) => { c.beginPath(); c.arc(x, y, r, 0, 2*Math.PI); f ? c.fill() : c.stroke() }
            switch (kind) {
            case "back": L([10,3, 5,8, 10,13]); break
            case "fwd": L([6,3, 11,8, 6,13]); break
            case "grid": R(2.5,2.5,4.5,4.5,1); R(9,2.5,4.5,4.5,1); R(2.5,9,4.5,4.5,1); R(9,9,4.5,4.5,1); break
            case "list": L([3,4,13,4]); L([3,8,13,8]); L([3,12,13,12]); break
            case "search": O(7,7,4.3); L([10.3,10.3,13.5,13.5]); break
            case "more": O(4,8,1.1,true); O(8,8,1.1,true); O(12,8,1.1,true); break
            case "min": L([4.5,8,11.5,8]); break
            case "max": R(4.5,4.5,7,7,1.5); break
            case "close": L([5,5,11,11]); L([11,5,5,11]); break
            case "home": L([2.5,8, 8,3, 13.5,8]); L([4,7, 4,13.5, 12,13.5, 12,7]); break
            case "folder": c.beginPath(); c.moveTo(2,4.5); c.lineTo(6,4.5); c.lineTo(7.5,6); c.lineTo(14,6); c.lineTo(14,13); c.lineTo(2,13); c.closePath(); c.stroke(); break
            case "desktop": R(2.5,3,11,8,1.5); L([6,13.5,10,13.5]); L([8,11,8,13.5]); break
            case "download": L([8,2.5,8,10]); L([4.5,7,8,10.5,11.5,7]); L([3,13.5,13,13.5]); break
            case "doc": c.beginPath(); c.moveTo(4,2.5); c.lineTo(9.5,2.5); c.lineTo(12.5,5.5); c.lineTo(12.5,13.5); c.lineTo(4,13.5); c.closePath(); c.stroke(); L([6,8,10.5,8]); L([6,10.5,10.5,10.5]); break
            case "image": R(2.5,3.5,11,9,1.5); L([3.5,11.5, 6.5,8.5, 9,11, 10.5,9.5, 12.5,11.5]); O(10.5,6.3,1.1,true); break
            case "music": L([6,12, 6,4, 12,2.8, 12,10.5]); O(4.4,12,1.7,true); O(10.4,10.5,1.7,true); break
            case "video": R(2.5,4,8,8,1.5); L([10.5,7, 13.5,5, 13.5,11, 10.5,9]); break
            case "drive": R(2,5,12,6,1.5); O(11,8,0.9,true); break
            case "trash": L([3,4.5,13,4.5]); L([6.5,4.5,6.5,3,9.5,3,9.5,4.5]); L([4,4.5,5,13.5,11,13.5,12,4.5]); break
            case "network": O(8,8,5.5); c.beginPath(); c.ellipse(5.5,2.5,5,11); c.stroke(); L([2.5,8,13.5,8]); break
            case "sliders": L([2.5,4,13.5,4]); L([2.5,8,13.5,8]); L([2.5,12,13.5,12]); O(10,4,1.6,true); O(5.5,8,1.6,true); O(9,12,1.6,true); break
            case "palette": O(8,8,5.5); O(6,6,1,true); O(10,6,1,true); O(5.5,9.5,1,true); break
            case "dock": R(2.5,9,11,4.5,1.5); L([5.5,11.2,6.5,11.2]); L([8,11.2,9,11.2]); L([10.5,11.2,11.5,11.2]); break
            case "screen": R(2.5,3,11,8,1.5); L([8,11,8,13.5]); L([5.5,13.5,10.5,13.5]); break
            case "keyboard": R(2,4.5,12,7.5,1.5); L([5,9.5,11,9.5]); O(5,7,0.6,true); O(8,7,0.6,true); O(11,7,0.6,true); break
            case "wifi": c.beginPath(); c.arc(8,13,9,-2.3,-0.84); c.stroke(); c.beginPath(); c.arc(8,13,5.5,-2.3,-0.84); c.stroke(); O(8,12.3,1.2,true); break
            case "sound": L([2.5,6.5,5,6.5,8.5,3.5,8.5,12.5,5,9.5,2.5,9.5]); c.closePath(); c.beginPath(); c.arc(9,8,3.5,-0.9,0.9); c.stroke(); c.beginPath(); c.arc(9,8,6,-0.9,0.9); c.stroke(); break
            case "battery": R(2,5,11,6,1.5); c.fillRect(3.5,6.5,6.5,3); c.fillRect(13.5,7,1.2,2); break
            case "power": c.beginPath(); c.arc(8,8.5,5,-1.05,4.19); c.stroke(); L([8,2.5,8,7.5]); break
            case "terminal": L([4,5.5,7,8,4,10.5]); L([8.5,11,12,11]); break
            case "bell": L([4,11.5,4,7.5]); c.beginPath(); c.arc(8,7.5,4,Math.PI,0); c.stroke(); L([12,7.5,12,11.5]); L([3,11.5,13,11.5]); L([7,13.5,9,13.5]); break
            }
        }
    }

    // Ombre diffuse simulée (le rendu logiciel n'offre pas MultiEffect).
    component Shadow: Item {
        property real radius: 12
        property real strength: screen.dark ? 0.30 : 0.13
        Repeater {
            model: 9
            Rectangle {
                required property int index
                anchors.fill: parent
                anchors.margins: -(index * 3 + 1)
                anchors.topMargin: -(index * 2)
                anchors.bottomMargin: -(index * 4 + 4)
                radius: parent.radius + index * 3
                color: Qt.rgba(0, 0, 0, parent.strength / (index * 1.6 + 2))
            }
        }
    }

    component WinButtons: Row {
        property bool active: true
        spacing: 8
        Repeater {
            model: ["min", "max", "close"]
            Rectangle {
                required property string modelData
                width: 22; height: 22; radius: 11
                color: screen.btnBg
                Glyph {
                    anchors.centerIn: parent
                    width: 12; height: 12
                    kind: parent.modelData
                    ink: active ? screen.text2 : screen.textOff
                }
            }
        }
    }

    component SideItem: Rectangle {
        property string icon
        property string label
        property bool selected: false
        property bool dim: false
        property bool muted: false
        property color tint: "transparent"
        readonly property bool tiled: tint.a > 0
        width: parent ? parent.width : 180
        height: tiled ? 31 : 28; radius: 7
        color: selected ? (muted ? screen.btnBg : screen.selBg) : "transparent"
        Rectangle { visible: parent.tiled; x: 6; anchors.verticalCenter: parent.verticalCenter
                    width: 21; height: 21; radius: 6; color: parent.tint
                    Glyph { anchors.centerIn: parent; width: 13; height: 13; kind: parent.parent.icon; ink: "#ffffff" } }
        Glyph { visible: !parent.tiled; x: 9; anchors.verticalCenter: parent.verticalCenter; kind: parent.icon
                ink: parent.selected && !parent.muted ? screen.selText : (parent.dim ? screen.textOff : screen.accent) }
        Label { x: 33; height: parent.height; text: parent.label; font.pixelSize: 13
                color: parent.selected && !parent.muted ? screen.selText : (parent.dim ? screen.textOff : screen.text)
                font.weight: parent.selected ? Font.Medium : Font.Normal }
    }

    component SideHeading: Label {
        height: 26; leftPadding: 10; verticalAlignment: Text.AlignBottom; bottomPadding: 5
        font.pixelSize: 11; font.weight: Font.DemiBold; color: screen.text2
    }

    component Folder: Item {
        width: 64; height: 52
        Rectangle { width: parent.width*.42; height: parent.height*.45; radius: 5; color: "#5b93c3" }
        Rectangle {
            anchors.bottom: parent.bottom; width: parent.width; height: parent.height*.80; radius: 6
            gradient: Gradient {
                GradientStop { position: 0; color: "#9dcdf0" }
                GradientStop { position: 1; color: "#5f9ccc" }
            }
            Rectangle { width: parent.width; height: 1; color: "#66ffffff"; y: 1; x: 0; radius: 1 }
        }
    }

    component Switch: Rectangle {
        property bool on: true
        width: 34; height: 20; radius: 10
        color: on ? screen.accent : (screen.dark ? "#3c434d" : "#d3d8e1")
        Rectangle { width: 16; height: 16; radius: 8; y: 2; x: parent.on ? 16 : 2; color: "#ffffff" }
    }

    // ----- Fond d'écran -----
    Landscape { anchors.fill: parent; dawn: !screen.dark; onDawnChanged: requestPaint() }

    Item {
        width: 1600; height: 900
        scale: 1.6
        transformOrigin: Item.TopLeft

        // ----- Îlots supérieurs -----
        Rectangle {
            x: 14; y: 10; height: 30; radius: 10
            width: leftRow.width + 28
            color: screen.islandBg; border.color: screen.islandLine
            Row {
                id: leftRow
                x: 14; height: parent.height; spacing: 10
                Canvas {
                    width: 20; height: 30
                    onPaint: {
                        const c = getContext("2d")
                        c.fillStyle = screen.dark ? "#ffdab0" : "#f0a868"
                        c.beginPath(); c.arc(10,16,6.5,Math.PI,2*Math.PI); c.fill()
                        c.fillStyle = screen.accent
                        c.fillRect(0,17,20,1.4); c.fillRect(4,20.5,12,1.4)
                    }
                }
                Label { height: parent.height; text: "Hako"; font.weight: Font.DemiBold }
            }
        }
        Rectangle {
            anchors.right: parent.right; anchors.rightMargin: 14
            y: 10; height: 30; radius: 10
            width: rightRow.width + 28
            color: screen.islandBg; border.color: screen.islandLine
            Row {
                id: rightRow
                x: 14; height: parent.height; spacing: 13
                Glyph { anchors.verticalCenter: parent.verticalCenter; kind: "wifi"; ink: screen.text }
                Glyph { anchors.verticalCenter: parent.verticalCenter; kind: "sound"; ink: screen.text }
                Glyph { anchors.verticalCenter: parent.verticalCenter; kind: "battery"; ink: screen.text }
                Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 1; height: 14; color: screen.line }
                Label { height: parent.height; text: "mar. 15 déc."; color: screen.text2 }
                Label { height: parent.height; text: "20:52"; font.weight: Font.DemiBold }
            }
        }

        // ----- Musubi, fenêtre inactive -----
        Item {
            x: 990; y: 62; width: 568; height: 640
            Shadow { anchors.fill: parent; strength: screen.dark ? 0.20 : 0.09 }
            Rectangle {
                anchors.fill: parent; radius: 12; clip: true
                color: screen.winBg; border.color: screen.border
                Rectangle { x: 1; y: 1; width: 180; height: parent.height-2; radius: 11; color: screen.sideBg
                    Rectangle { anchors.right: parent.right; width: 12; height: parent.height; color: screen.sideBg }
                    Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: screen.sideEdge }
                }
                Label { x: 16; y: 14; height: 22; text: "Réglages"; color: screen.textOff; font.weight: Font.Medium }
                Rectangle {
                    x: 10; y: 46; width: 160; height: 26; radius: 7; color: screen.btnBg
                    Glyph { x: 8; anchors.verticalCenter: parent.verticalCenter; width: 13; height: 13; kind: "search"; ink: screen.textOff }
                    Label { x: 28; height: parent.height; text: "Rechercher"; font.pixelSize: 12; color: screen.textOff }
                }
                Column {
                    x: 9; y: 82; width: 163; spacing: 1
                    SideItem { icon: "home"; label: "Accueil"; tint: "#8fa6c2" }
                    SideItem { icon: "dock"; label: "Bureau et dock"; tint: "#6fa9d8"; selected: true; muted: true }
                    SideItem { icon: "palette"; label: "Apparence"; tint: "#b89ad8" }
                    SideItem { icon: "network"; label: "Connexions"; tint: "#5fb0e6" }
                    SideItem { icon: "screen"; label: "Écrans"; tint: "#6cc0a0" }
                    SideItem { icon: "sound"; label: "Son"; tint: "#e8998a" }
                    SideItem { icon: "keyboard"; label: "Clavier et souris"; tint: "#9aa6b8" }
                    SideItem { icon: "bell"; label: "Notifications"; tint: "#e3b264" }
                    SideItem { icon: "power"; label: "Énergie"; tint: "#7cbf7a" }
                }
                WinButtons { active: false; anchors.right: parent.right; anchors.rightMargin: 12; y: 13 }

                Item {
                    x: 181 + 24; y: 46; width: parent.width - 181 - 48
                    Row {
                        spacing: 12
                        Rectangle { width: 40; height: 40; radius: 11; color: "#6fa9d8"
                            Glyph { anchors.centerIn: parent; width: 24; height: 24; kind: "dock"; ink: "#ffffff" } }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter; spacing: 2
                            Label { text: "Bureau et dock"; font.pixelSize: 19; font.weight: Font.DemiBold }
                            Label { text: "Fond d’écran, horloge et comportement du dock"; font.pixelSize: 12; color: screen.text2 }
                        }
                    }
                    // Aperçu vivant du réglage
                    Rectangle {
                        y: 58; width: parent.width; height: 112; radius: 10; clip: true
                        border.color: screen.border
                        Landscape { anchors.fill: parent; anchors.margins: 1; dawn: !screen.dark; onDawnChanged: requestPaint() }
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter; y: 80; width: 132; height: 22; radius: 7
                            color: screen.dockBg; border.color: screen.islandLine
                            Row { anchors.centerIn: parent; spacing: 5
                                Repeater { model: ["#5d6b7e", "#6fa9d8", "#e0a07c", "#f1f3f7", "#6db0b3", "#3a4250"]
                                    Rectangle { required property string modelData; width: 15; height: 15; radius: 4; color: modelData } } }
                        }
                    }
                    Label { y: 184; text: "Fond d’écran"; font.pixelSize: 12; font.weight: Font.DemiBold; color: screen.text2 }
                    Row {
                        y: 204; spacing: 10
                        Repeater {
                            model: [["Nuit", false, true], ["Aube", true, false], ["Ardoise", false, false]]
                            Column {
                                required property var modelData
                                spacing: 4
                                Rectangle {
                                    width: 96; height: 56; radius: 8; clip: true
                                    border.width: modelData[2] ? 2 : 1
                                    border.color: modelData[2] ? screen.accent : screen.border
                                    Landscape { visible: modelData[0] !== "Ardoise"; anchors.fill: parent; anchors.margins: 2; dawn: modelData[1] }
                                    Rectangle { visible: modelData[0] === "Ardoise"; anchors.fill: parent; anchors.margins: 2; radius: 6
                                        gradient: Gradient { GradientStop { position: 0; color: "#7f97ab" } GradientStop { position: 1; color: "#3e5568" } } }
                                }
                                Label { width: 96; horizontalAlignment: Text.AlignHCenter; text: modelData[0]; font.pixelSize: 12
                                        color: modelData[2] ? screen.text : screen.text2 }
                            }
                        }
                    }
                    Label { y: 300; text: "Dock"; font.pixelSize: 12; font.weight: Font.DemiBold; color: screen.text2 }
                    Rectangle {
                        y: 320; width: parent.width; height: 4*44; radius: 10
                        color: screen.cardBg; border.color: screen.line
                        Column {
                            anchors.fill: parent
                            Repeater {
                                model: ["Taille des icônes", "Masquer automatiquement", "Repères des applications ouvertes", "Opacité du fond"]
                                Item {
                                    required property string modelData
                                    required property int index
                                    width: parent.width; height: 44
                                    Label { x: 14; height: parent.height; text: modelData }
                                    Rectangle { visible: index > 0; x: 14; width: parent.width - 28; height: 1; color: screen.line }
                                    Switch { visible: index === 1 || index === 2; on: index === 2; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter }
                                    Rectangle {
                                        visible: index === 0
                                        anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                                        width: 168; height: 24; radius: 7; color: screen.btnBg
                                        Rectangle { x: 56; y: 2; width: 56; height: 20; radius: 6; color: screen.dark ? "#454c58" : "#ffffff"; border.color: screen.line }
                                        Row { Repeater { model: ["Petite", "Normale", "Grande"]; Label { required property string modelData; required property int index; width: 56; height: 24; horizontalAlignment: Text.AlignHCenter; text: modelData; font.pixelSize: 12; color: index === 1 ? screen.text : screen.text2 } } }
                                    }
                                    Rectangle {
                                        visible: index === 3
                                        anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                                        width: 130; height: 4; radius: 2; color: screen.line
                                        Rectangle { width: 92; height: 4; radius: 2; color: screen.accent }
                                        Rectangle { x: 86; y: -6; width: 16; height: 16; radius: 8; color: "#ffffff"; border.color: screen.border }
                                    }
                                }
                            }
                        }
                    }
                    Label { y: 506; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 12; color: screen.textOff
                            text: "Le dock reste visible dans la vue des fenêtres. Les changements s’appliquent immédiatement." }
                }
            }
        }

        // ----- Hako, fenêtre active -----
        Item {
            id: hako
            x: 96; y: 150; width: 860; height: 500
            Shadow { anchors.fill: parent }
            Rectangle {
                anchors.fill: parent; radius: 12; clip: true
                color: screen.winBg; border.color: screen.border

                // Barre latérale pleine hauteur
                Rectangle { x: 1; y: 1; width: 208; height: parent.height-2; radius: 11; color: screen.sideBg
                    Rectangle { anchors.right: parent.right; width: 12; height: parent.height; color: screen.sideBg }
                    Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: screen.sideEdge }
                }
                Column {
                    x: 10; y: 48; width: 189; spacing: 2
                    SideHeading { text: "Favoris" }
                    SideItem { icon: "home"; label: "Accueil"; selected: true }
                    SideItem { icon: "desktop"; label: "Bureau" }
                    SideItem { icon: "doc"; label: "Documents" }
                    SideItem { icon: "download"; label: "Téléchargements" }
                    SideItem { icon: "image"; label: "Images" }
                    SideItem { icon: "music"; label: "Musique" }
                    SideItem { icon: "video"; label: "Vidéos" }
                    SideHeading { text: "Emplacements" }
                    SideItem { icon: "drive"; label: "Système" }
                    SideItem { icon: "drive"; label: "Données — 2 To" }
                    SideItem { icon: "trash"; label: "Corbeille" }
                    SideHeading { text: "Réseau" }
                    SideItem { icon: "network"; label: "Rechercher des partages"; dim: true }
                }

                // Barre unifiée : navigation, titre, affichage, recherche, boutons
                Item {
                    x: 209; width: parent.width - 209; height: 52
                    Row {
                        x: 16; height: parent.height; spacing: 4
                        Repeater { model: ["back", "fwd"]
                            Item { required property string modelData; required property int index; width: 26; height: 52
                                Glyph { anchors.centerIn: parent; kind: modelData; ink: index ? screen.textOff : screen.text } } }
                        Item { width: 8; height: 1 }
                        Label { height: parent.height; text: "Accueil"; font.pixelSize: 15; font.weight: Font.DemiBold }
                    }
                    Row {
                        anchors.right: parent.right; anchors.rightMargin: 14
                        height: parent.height; spacing: 6
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 62; height: 26; radius: 7; color: screen.btnBg
                            Rectangle { x: 2; y: 2; width: 28; height: 22; radius: 6; color: screen.dark ? "#3a404a" : "#ffffff"; border.color: screen.line }
                            Glyph { x: 8; y: 5; kind: "grid"; ink: screen.text }
                            Glyph { x: 38; y: 5; kind: "list" }
                        }
                        Item { width: 30; height: parent.height; Glyph { anchors.centerIn: parent; kind: "search" } }
                        Item { width: 30; height: parent.height; Glyph { anchors.centerIn: parent; kind: "more" } }
                        Item { width: 10; height: 1 }
                        WinButtons { anchors.verticalCenter: parent.verticalCenter }
                    }
                }

                // Contenu
                Grid {
                    x: 209 + 22; y: 66; columns: 5; columnSpacing: 6; rowSpacing: 10
                    Repeater {
                        model: ["Bureau", "Documents", "Téléchargements", "Images", "Musique", "Vidéos", "Projets", "Public", "Lac.png", "Notes.txt"]
                        Rectangle {
                            required property string modelData
                            required property int index
                            width: 118; height: 104; radius: 10
                            color: index === 1 ? screen.selBg : "transparent"
                            Folder { visible: index < 8; anchors.horizontalCenter: parent.horizontalCenter; y: 12 }
                            Rectangle {
                                visible: index === 8; clip: true
                                anchors.horizontalCenter: parent.horizontalCenter; y: 10; width: 70; height: 54; radius: 5
                                border.color: screen.border
                                Landscape { anchors.fill: parent; anchors.margins: 1; dawn: true }
                            }
                            Rectangle {
                                visible: index === 9
                                anchors.horizontalCenter: parent.horizontalCenter; y: 6; width: 46; height: 60; radius: 5
                                color: "#fbfcfe"; border.color: screen.border
                                Column { x: 8; y: 12; spacing: 5
                                    Repeater { model: [28, 30, 22, 29, 16]; Rectangle { required property int modelData; width: modelData; height: 2; radius: 1; color: "#b7c0cc" } } }
                            }
                            Label { y: 72; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: modelData; font.pixelSize: 13
                                    color: index === 1 ? screen.selText : screen.text; font.weight: index === 1 ? Font.Medium : Font.Normal; elide: Text.ElideRight; leftPadding: 4; rightPadding: 4 }
                        }
                    }
                }

                // Barre d'état discrète
                Rectangle { x: 209; y: parent.height - 30; width: parent.width - 210; height: 1; color: screen.line }
                Label { x: 209 + 18; y: parent.height - 30; height: 29; text: "1 sur 10 éléments sélectionné  ·  412 Go disponibles"; font.pixelSize: 12; color: screen.text2 }
                Row {
                    anchors.right: parent.right; anchors.rightMargin: 18; y: parent.height - 30; height: 29; spacing: 8
                    Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 90; height: 3; radius: 2; color: screen.line
                        Rectangle { width: 42; height: 3; radius: 2; color: screen.text2 }
                        Rectangle { x: 36; y: -4; width: 11; height: 11; radius: 6; color: screen.dark ? "#d9dde3" : "#ffffff"; border.color: screen.border } }
                }
            }
        }

        // ----- Dock Minato -----
        Rectangle {
            id: dock
            anchors.horizontalCenter: parent.horizontalCenter
            y: 900 - 14 - 64; height: 64; radius: 18
            width: dockRow.width + 24
            color: screen.dockBg; border.color: screen.islandLine
            Row {
                id: dockRow
                anchors.centerIn: parent; spacing: 10
                Repeater {
                    model: [
                        ["grid",    "#5d6b7e", "#3f4b5b", false],
                        ["folder",  "#7fb6e0", "#3f7fb4", true ],
                        ["image",   "#e0a07c", "#b3645a", false],
                        ["doc",     "#f1f3f7", "#c9d0dc", false],
                        ["sliders", "#6db0b3", "#357a80", true ],
                        ["more",    "#3a4250", "#232933", false]
                    ]
                    Item {
                        required property var modelData
                        required property int index
                        width: 46; height: 46
                        Rectangle {
                            anchors.fill: parent; radius: 12
                            gradient: Gradient {
                                GradientStop { position: 0; color: modelData[1] }
                                GradientStop { position: 1; color: modelData[2] }
                            }
                            border.color: "#26ffffff"
                        }
                        Glyph {
                            anchors.centerIn: parent; width: 24; height: 24
                            kind: modelData[0] === "more" ? "terminal" : modelData[0]
                            ink: index === 3 ? "#4d5b6e" : "#ffffff"
                        }
                        Rectangle {
                            visible: modelData[3]
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 50; width: 4; height: 4; radius: 2
                            color: screen.dark ? "#e7eaef" : "#202a38"
                        }
                    }
                }
            }
        }
    }
}
