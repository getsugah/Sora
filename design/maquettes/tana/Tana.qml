// Maquette de Tana (logithèque) — images fixes, aucune logique réelle.
// Rendu : bash design/maquettes/tana/render.sh
import QtQuick
import Sora.UI as S

Rectangle {
    id: root
    width: 1240; height: 800
    color: "#0f1217"
    property int page: 0          // 0 découvrir, 1 fiche, 2 mises à jour, 3 installées, 4 sources, 5 .deb, 6 catégorie
    property bool tiles: false    // variante B : catégories en tuiles sur Découvrir, absentes de la barre latérale
    readonly property var categories: [
        ["network", "Internet", "#4f9fd6", "Navigateurs, messageries, téléchargement"],
        ["game", "Jeux", "#8b6fd0", "Lanceurs, émulateurs, jeux libres"],
        ["brush", "Graphisme et photo", "#d86a8f", "Retouche, dessin, 3D"],
        ["video", "Audio et vidéo", "#e09a4a", "Lecteurs, montage, enregistrement"],
        ["doc", "Bureautique", "#4fae8c", "Traitement de texte, tableur, PDF"],
        ["terminal", "Développement", "#6f86a8", "Éditeurs de code, outils, conteneurs"],
        ["tool", "Outils", "#6da864", "Utilitaires et système"]
    ]
    readonly property var pageNames: ["Découvrir", "Fiche", "Mises à jour", "Installées", "Sources", "Découvrir"]

    // ---------- petits composants ----------
    component Txt: Text {
        color: S.Theme.text; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        elide: Text.ElideRight
    }
    component Dim: Txt { color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
    // Icône d'application provisoire : tuile colorée et initiale.
    component AppIcon: Rectangle {
        property string letter
        property color tint: S.Theme.accent
        property int size: 44
        width: size; height: size; radius: size * 0.24
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.lighter(tint, 1.25) }
            GradientStop { position: 1; color: tint }
        }
        Text {
            anchors.centerIn: parent; text: letter; color: "#ffffff"
            font.family: S.Theme.font; font.pixelSize: size * 0.46; font.weight: Font.DemiBold
        }
    }
    // Pastille d'origine : Flathub, Debian, AppImage, sécurité…
    component Badge: Rectangle {
        property string text
        property color tone: S.Theme.textSecondary
        width: label.implicitWidth + 14; height: 19; radius: 9.5
        color: Qt.rgba(tone.r, tone.g, tone.b, 0.16)
        Text {
            id: label; anchors.centerIn: parent; text: parent.text; color: Qt.lighter(parent.tone, 1.15)
            font.family: S.Theme.font; font.pixelSize: 11; font.weight: Font.Medium
        }
    }
    readonly property color flathub: "#7aa7e0"
    readonly property color debian: "#d77a95"
    readonly property color appimage: "#9fb6c9"
    component Heading: Txt { font.pixelSize: S.Theme.fontTitle; font.weight: Font.DemiBold }
    // Tuile de catégorie : dégradé de sa couleur, grand pictogramme en filigrane.
    component CategoryTile: Rectangle {
        property var info
        radius: S.Theme.radiusCard; clip: true
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Qt.darker(info[2], 1.15) }
            GradientStop { position: 1; color: Qt.lighter(info[2], 1.12) }
        }
        S.Glyph { x: parent.width - 86; y: (parent.height - 70) / 2; width: 70; height: 70; kind: info[0]; ink: "#30ffffff"; rotation: -12 }
        Rectangle {
            x: 14; y: 14; width: 30; height: 30; radius: 8; color: "#2bffffff"
            S.Glyph { anchors.centerIn: parent; width: 17; height: 17; kind: info[0]; ink: "#ffffff" }
        }
        Text {
            x: 14; y: parent.height - 32; width: parent.width - 28; text: info[1]; elide: Text.ElideRight
            color: "#ffffff"; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody + 1; font.weight: Font.DemiBold
        }
    }

    // ---------- fenêtre ----------
    Rectangle {
        id: win
        x: 40; y: 32; width: parent.width - 80; height: parent.height - 64
        radius: S.Theme.radiusWindow; color: S.Theme.window; clip: true
        border.color: S.Theme.border

        // Barre latérale
        Rectangle {
            id: side
            width: 216; height: parent.height; color: S.Theme.sidebar; radius: S.Theme.radiusWindow
            Rectangle { anchors.right: parent.right; width: 12; height: parent.height; color: parent.color }
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: S.Theme.sideEdge }
            Column {
                x: 10; y: 52; width: parent.width - 20; spacing: 2
                S.SidebarItem { icon: "star"; label: "Découvrir"; selected: root.page === 0 || root.page === 1 || root.page === 5 || (root.page === 6 && root.tiles) }
                Item {
                    width: parent.width; height: upd.height
                    S.SidebarItem { id: upd; icon: "refresh"; label: "Mises à jour"; selected: root.page === 2 }
                    Rectangle {
                        anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                        width: 20; height: 18; radius: 9; color: S.Theme.accent
                        Text { anchors.centerIn: parent; text: "5"; color: "#fff"; font.family: S.Theme.font; font.pixelSize: 11; font.weight: Font.DemiBold }
                    }
                }
                S.SidebarItem { icon: "list"; label: "Installées"; selected: root.page === 3 }
                S.SidebarItem { icon: "sliders"; label: "Sources"; selected: root.page === 4 }
                S.SidebarHeading { visible: !root.tiles; text: "Catégories"; topPadding: 12 }
                Repeater {
                    model: root.tiles ? [] : root.categories
                    S.SidebarItem {
                        required property var modelData
                        icon: modelData[0]; label: modelData[1]; tint: modelData[2]
                        selected: root.page === 6 && modelData[1] === "Jeux"
                    }
                }
            }
        }

        // En-tête : recherche et boutons de fenêtre
        Item {
            id: head
            x: side.width; width: parent.width - side.width; height: S.Theme.headerHeight
            Rectangle {
                anchors.centerIn: parent; width: 380; height: 32; radius: S.Theme.radiusControl
                color: S.Theme.field; border.color: S.Theme.border
                S.Glyph { x: 10; anchors.verticalCenter: parent.verticalCenter; kind: "search" }
                Txt {
                    x: 34; anchors.verticalCenter: parent.verticalCenter
                    text: root.page === 0 ? "Rechercher une application" : root.page === 1 ? "obs" : "Rechercher une application"
                    color: root.page === 1 ? S.Theme.text : S.Theme.textDisabled
                }
            }
            S.WindowButtons { anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter }
        }

        Item {
            id: body
            x: side.width; y: head.height; width: parent.width - side.width; height: parent.height - head.height
            clip: true

            // ===== 0 / 5 : Découvrir =====
            Column {
                visible: root.page === 0 || root.page === 5
                x: 28; y: 6; width: body.width - 56; spacing: 22
                // Bandeau sobre : mises à jour en attente
                Rectangle {
                    width: parent.width; height: 54; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                    S.Glyph { x: 18; anchors.verticalCenter: parent.verticalCenter; kind: "refresh"; ink: S.Theme.accent }
                    Txt { x: 46; y: 10; text: "5 mises à jour disponibles"; font.weight: Font.Medium }
                    Dim { x: 46; y: 29; text: "Dont 2 correctifs de sécurité · 312 Mo" }
                    S.Button { anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; text: "Voir" }
                }
                Heading { text: "Applications appréciées" }
                Grid {
                    columns: 3; columnSpacing: 12; rowSpacing: 12; width: parent.width
                    Repeater {
                        model: [
                            ["OBS Studio", "Enregistrement et diffusion vidéo", "O", "#5b6b84", "Flathub", true],
                            ["Discord", "Discussions vocales et textuelles", "D", "#6b74d6", "Flathub", false],
                            ["GIMP", "Retouche d'images", "G", "#8a7a5c", "Debian", false],
                            ["Steam", "Boutique et bibliothèque de jeux", "S", "#2f4a68", "Flathub", false],
                            ["VLC", "Lecteur multimédia", "V", "#e08a3c", "Debian", true],
                            ["Krita", "Peinture numérique", "K", "#c0567a", "Flathub", false]
                        ]
                        Rectangle {
                            required property var modelData
                            width: (parent.width - 24) / 3; height: 78; radius: S.Theme.radiusCard
                            color: S.Theme.card; border.color: S.Theme.line
                            AppIcon { x: 14; anchors.verticalCenter: parent.verticalCenter; letter: modelData[2]; tint: modelData[3] }
                            Txt { x: 70; y: 15; width: parent.width - 84; text: modelData[0]; font.weight: Font.Medium }
                            Dim { x: 70; y: 34; width: parent.width - 84; text: modelData[1] }
                            Row {
                                x: 70; y: 52; spacing: 6
                                Badge { text: modelData[4]; tone: modelData[4] === "Flathub" ? root.flathub : root.debian }
                                Dim { visible: modelData[5]; text: "✓ Installée"; anchors.verticalCenter: parent.verticalCenter; color: "#7cbf7a" }
                            }
                        }
                    }
                }
                Heading { visible: root.tiles; text: "Catégories" }
                Grid {
                    visible: root.tiles
                    columns: 4; columnSpacing: 12; rowSpacing: 12; width: parent.width
                    Repeater {
                        model: root.categories.concat([["grid", "Toutes les applications", "#59606c", ""]])
                        CategoryTile { required property var modelData; info: modelData; width: (parent.width - 36) / 4; height: 92 }
                    }
                }
                Heading { visible: !root.tiles; text: "Nouveautés et mises à jour notables" }
                Row {
                    visible: !root.tiles
                    spacing: 12
                    Repeater {
                        model: [["Blender", "4.3", "B", "#d9853b"], ["Inkscape", "1.4", "I", "#4f4f4f"], ["Bottles", "51", "B", "#c44f4f"], ["Shotcut", "25.01", "S", "#3f7fb6"]]
                        Rectangle {
                            required property var modelData
                            width: (body.width - 56 - 36) / 4; height: 116; radius: S.Theme.radiusCard
                            color: S.Theme.card; border.color: S.Theme.line
                            AppIcon { x: 14; y: 14; letter: modelData[2]; tint: modelData[3]; size: 40 }
                            Txt { x: 14; y: 64; text: modelData[0]; font.weight: Font.Medium }
                            Dim { x: 14; y: 84; text: "Version " + modelData[1] }
                        }
                    }
                }
            }

            // ===== 1 : Fiche =====
            Item {
                visible: root.page === 1
                anchors.fill: parent
                S.IconButton { x: 20; y: 4; width: 28; height: 28; icon: "back"; name: "Retour" }
                AppIcon { x: 28; y: 46; letter: "O"; tint: "#5b6b84"; size: 72 }
                Txt { x: 118; y: 50; text: "OBS Studio"; font.pixelSize: S.Theme.fontPage; font.weight: Font.DemiBold }
                Dim { x: 118; y: 78; text: "OBS Project · enregistrement et diffusion vidéo"; font.pixelSize: S.Theme.fontBody }
                Row {
                    x: 118; y: 98; spacing: 6
                    Badge { text: "Flathub · vérifiée"; tone: root.flathub }
                    Badge { text: "Logiciel libre"; tone: "#7cbf7a" }
                }
                // Choix de la source
                Column {
                    anchors.right: parent.right; anchors.rightMargin: 28; y: 50; spacing: 8
                    S.Button { anchors.right: parent.right; text: "Installer"; primary: true; implicitWidth: 150 }
                    Rectangle {
                        width: 290; height: 58; radius: S.Theme.radiusControl; color: S.Theme.control
                        Dim { x: 12; y: 9; text: "Source" }
                        Txt { x: 12; y: 27; text: "Flathub · 31.0.1 · recommandée"; width: 250 }
                        S.Glyph { anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; kind: "up"; rotation: 180 }
                    }
                    Dim { anchors.right: parent.right; text: "Aussi dans Debian — version 30.2.3" }
                }
                // Captures d'écran (provisoires)
                Row {
                    x: 28; y: 186; spacing: 12
                    Repeater {
                        model: ["#2c3a4f", "#33303f", "#2d3b38"]
                        Rectangle {
                            required property string modelData
                            required property int index
                            width: index === 0 ? 440 : 212; height: 200; radius: S.Theme.radiusCard; color: modelData
                            border.color: S.Theme.line
                            Rectangle { x: 16; y: 16; width: parent.width - 32; height: parent.height - 72; radius: 6; color: "#20000000" }
                            Repeater {
                                model: 4
                                Rectangle { required property int index; x: 16 + index * (parent.width - 32) / 4; y: parent.height - 44; width: (parent.width - 32) / 4 - 8; height: 28; radius: 5; color: "#26ffffff" }
                            }
                        }
                    }
                }
                Column {
                    x: 28; y: 404; width: 540; spacing: 8
                    Heading { text: "Description" }
                    Txt {
                        width: parent.width; wrapMode: Text.Wrap; elide: Text.ElideNone; lineHeight: 1.25
                        text: "Enregistrez votre écran, une fenêtre ou une caméra, mélangez plusieurs sources et diffusez en direct. Encodage matériel sur les cartes AMD (VA-API)."
                    }
                    Item { width: 1; height: 6 }
                    Heading { text: "Informations" }
                    Grid {
                        columns: 2; columnSpacing: 30; rowSpacing: 6
                        Dim { text: "Taille" } Txt { text: "143 Mo (et 412 Mo de bibliothèques partagées)" }
                        Dim { text: "Licence" } Txt { text: "GPL-2.0" }
                        Dim { text: "Mise à jour" } Txt { text: "12 décembre 2026" }
                    }
                }
                // Autorisations Flatpak
                Rectangle {
                    x: 592; y: 404; width: body.width - 592 - 28; height: 252; radius: S.Theme.radiusCard
                    color: S.Theme.card; border.color: S.Theme.line
                    Heading { x: 16; y: 14; text: "Autorisations" }
                    Dim { x: 16; y: 36; text: "Modifiables après installation" }
                    Column {
                        x: 16; y: 64; width: parent.width - 32; spacing: 0
                        Repeater {
                            model: [["video", "Dossier Vidéos", "Lecture et écriture", true], ["network", "Réseau", "Diffusion en direct", true],
                                    ["screen", "Écran", "Par le portail de capture, avec accord", true], ["sound", "Caméra et micro", "Périphériques", true],
                                    ["home", "Dossier personnel entier", "Non demandé", false]]
                            Item {
                                required property var modelData
                                width: parent.width; height: 36
                                S.Glyph { y: 10; kind: modelData[0]; ink: modelData[3] ? S.Theme.accent : S.Theme.textDisabled }
                                Txt { x: 28; y: 2; text: modelData[1]; color: modelData[3] ? S.Theme.text : S.Theme.textDisabled }
                                Dim { x: 28; y: 19; text: modelData[2]; font.pixelSize: 11 }
                                S.Switch { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; checked: modelData[3] }
                            }
                        }
                    }
                }
            }

            // ===== 2 : Mises à jour =====
            Item {
                visible: root.page === 2
                anchors.fill: parent
                Txt { x: 28; y: 4; text: "Mises à jour"; font.pixelSize: S.Theme.fontPage; font.weight: Font.DemiBold }
                Dim { x: 28; y: 32; text: "5 mises à jour · 312 Mo à télécharger · vérifié il y a 10 min"; font.pixelSize: S.Theme.fontBody }
                Row {
                    anchors.right: parent.right; anchors.rightMargin: 28; y: 6; spacing: 8
                    S.IconButton { width: 32; height: 32; icon: "refresh"; name: "Rechercher" }
                    S.Button { text: "Tout mettre à jour"; primary: true }
                }
                Column {
                    x: 28; y: 72; width: body.width - 56; spacing: 18
                    S.Card {
                        width: parent.width
                        Repeater {
                            model: [
                                ["Système Debian", "linux-image, openssl et 9 autres paquets", "Sécurité", "#e06c6c", "186 Mo", "D", "#a33f5c", "Redémarrage conseillé après installation"],
                                ["Firefox ESR", "128.6 → 128.7", "Sécurité", "#e06c6c", "68 Mo", "F", "#d9633b", ""],
                                ["OBS Studio", "31.0.0 → 31.0.1", "Flathub", root.flathub, "21 Mo", "O", "#5b6b84", ""],
                                ["Discord", "0.0.79 → 0.0.80", "Flathub", root.flathub, "34 Mo", "D", "#6b74d6", ""],
                                ["Mesa (bibliothèque Flatpak)", "24.3.1 → 24.3.2", "Flathub", root.flathub, "3 Mo", "M", "#5f7f6c", ""]
                            ]
                            Item {
                                required property var modelData
                                required property int index
                                width: parent.width; height: 62
                                Rectangle { visible: index > 0; width: parent.width - 32; x: 16; height: 1; color: S.Theme.line }
                                AppIcon { x: 16; anchors.verticalCenter: parent.verticalCenter; letter: modelData[5]; tint: modelData[6]; size: 36 }
                                Txt { x: 66; y: 12; text: modelData[0]; font.weight: Font.Medium }
                                Dim { x: 66; y: 32; text: modelData[1] + (modelData[7] ? " · " + modelData[7] : "") }
                                Row {
                                    anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; spacing: 14
                                    Badge { text: modelData[2]; tone: modelData[3]; anchors.verticalCenter: parent.verticalCenter }
                                    Dim { text: modelData[4]; width: 54; horizontalAlignment: Text.AlignRight; anchors.verticalCenter: parent.verticalCenter }
                                }
                            }
                        }
                    }
                    Heading { text: "Réglages" }
                    S.Card {
                        width: parent.width
                        Repeater {
                            model: [["Installer les correctifs de sécurité automatiquement", "Debian uniquement, en arrière-plan, jamais de redémarrage imposé", true],
                                    ["Prévenir des mises à jour disponibles", "Notification discrète, une fois par jour au plus", true],
                                    ["Mettre à jour les applications Flathub automatiquement", "Appliqué au prochain lancement de chaque application", false]]
                            Item {
                                required property var modelData
                                required property int index
                                width: parent.width; height: 56
                                Rectangle { visible: index > 0; width: parent.width - 32; x: 16; height: 1; color: S.Theme.line }
                                Txt { x: 16; y: 11; text: modelData[0] }
                                Dim { x: 16; y: 30; text: modelData[1] }
                                S.Switch { anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; checked: modelData[2] }
                            }
                        }
                    }
                }
            }

            // ===== 3 : Installées =====
            Item {
                visible: root.page === 3
                anchors.fill: parent
                Txt { x: 28; y: 4; text: "Installées"; font.pixelSize: S.Theme.fontPage; font.weight: Font.DemiBold }
                Dim { x: 28; y: 32; text: "23 applications · 4,1 Go"; font.pixelSize: S.Theme.fontBody }
                S.Segmented {
                    anchors.right: parent.right; anchors.rightMargin: 28; y: 8
                    options: ["Toutes", "Flathub", "Debian", "AppImage"]; segmentWidth: 78
                }
                S.Card {
                    x: 28; y: 72; width: body.width - 56
                    Repeater {
                        model: [
                            ["Discord", "Discussions vocales et textuelles", "Flathub", root.flathub, "412 Mo", "D", "#6b74d6"],
                            ["Firefox ESR", "Navigateur web", "Debian", root.debian, "251 Mo", "F", "#d9633b"],
                            ["GIMP", "Retouche d'images", "Debian", root.debian, "118 Mo", "G", "#8a7a5c"],
                            ["Heroic Games Launcher", "Ajouté depuis Hako · ~/Applications", "AppImage", root.appimage, "176 Mo", "H", "#4a5d7c"],
                            ["OBS Studio", "Enregistrement et diffusion vidéo", "Flathub", root.flathub, "143 Mo", "O", "#5b6b84"],
                            ["Steam", "Boutique et bibliothèque de jeux", "Flathub", root.flathub, "1,2 Go", "S", "#2f4a68"],
                            ["VLC", "Lecteur multimédia", "Debian", root.debian, "64 Mo", "V", "#e08a3c"]
                        ]
                        Item {
                            required property var modelData
                            required property int index
                            width: parent.width; height: 60
                            Rectangle { visible: index > 0; width: parent.width - 32; x: 16; height: 1; color: S.Theme.line }
                            Rectangle { visible: index === 4; anchors.fill: parent; anchors.margins: 1; radius: 8; color: S.Theme.control }
                            AppIcon { x: 16; anchors.verticalCenter: parent.verticalCenter; letter: modelData[5]; tint: modelData[6]; size: 36 }
                            Txt { x: 66; y: 11; text: modelData[0]; font.weight: Font.Medium }
                            Dim { x: 66; y: 31; text: modelData[1] }
                            Row {
                                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; spacing: 14
                                Badge { text: modelData[2]; tone: modelData[3]; anchors.verticalCenter: parent.verticalCenter }
                                Dim { text: modelData[4]; width: 54; horizontalAlignment: Text.AlignRight; anchors.verticalCenter: parent.verticalCenter }
                                Item {
                                    width: 118; height: 32
                                    S.Button { visible: index === 4; anchors.right: parent.right; text: "Désinstaller" }
                                }
                            }
                        }
                    }
                }
            }

            // ===== 4 : Sources =====
            Flickable {
                visible: root.page === 4
                anchors.fill: parent; contentHeight: srcCol.height + 40
                Column {
                    id: srcCol
                    x: 28; y: 4; width: body.width - 56; spacing: 14
                    Txt { text: "Sources"; font.pixelSize: S.Theme.fontPage; font.weight: Font.DemiBold }
                    S.Card {
                        width: parent.width
                        Repeater {
                            model: [["Debian 13 « Trixie »", "Système et applications de base · principal, contrib, non-free", "Toujours active", false, true],
                                    ["Debian Backports", "Versions plus récentes de quelques logiciels (noyau, Mesa…), installées seulement à la demande", "", true, false],
                                    ["Flathub", "Applications grand public récentes, isolées du système", "", true, true]]
                            Item {
                                required property var modelData
                                required property int index
                                width: parent.width; height: 58
                                Rectangle { visible: index > 0; width: parent.width - 32; x: 16; height: 1; color: S.Theme.line }
                                Txt { x: 16; y: 11; text: modelData[0]; font.weight: Font.Medium }
                                Dim { x: 16; y: 31; text: modelData[1] }
                                Dim { visible: !modelData[3]; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: modelData[2] }
                                S.Switch { visible: modelData[3]; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; checked: modelData[4] }
                            }
                        }
                    }
                    Item { width: 1; height: 4 }
                    Heading { text: "Dépôts d'éditeurs" }
                    Dim { width: parent.width; wrapMode: Text.Wrap; text: "Liste tenue par Debian (extrepo) : adresses et clés de signature vérifiées. Les logiciels qui en viennent ne sont pas contrôlés par Debian."; font.pixelSize: S.Theme.fontBody }
                    S.Card {
                        width: parent.width
                        Repeater {
                            model: [["Mozilla", "Firefox à jour, directement de Mozilla", true],
                                    ["VSCodium", "Éditeur de code", false],
                                    ["Signal", "Messagerie chiffrée", false],
                                    ["Brave", "Navigateur web", false]]
                            Item {
                                required property var modelData
                                required property int index
                                width: parent.width; height: 52
                                Rectangle { visible: index > 0; width: parent.width - 32; x: 16; height: 1; color: S.Theme.line }
                                Txt { x: 16; y: 9; text: modelData[0]; font.weight: Font.Medium }
                                Dim { x: 16; y: 28; text: modelData[1] }
                                S.Switch { anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; checked: modelData[2] }
                            }
                        }
                    }
                    Row {
                        spacing: 8
                        S.Button { text: "Autres dépôts d'éditeurs…" }
                        S.Button { text: "Ajouter une source manuellement…" }
                    }
                }
            }
        }

        // ===== 6 : page d'une catégorie (Jeux) =====
        Item {
            visible: root.page === 6
            x: side.width; y: head.height; width: parent.width - side.width; height: parent.height - head.height
            clip: true
            Rectangle {
                id: banner
                x: 28; y: 6; width: parent.width - 56; height: 150; radius: S.Theme.radiusCard; clip: true
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#5b45a0" }
                    GradientStop { position: 0.6; color: "#8b6fd0" }
                    GradientStop { position: 1; color: "#b493e6" }
                }
                S.Glyph { x: parent.width - 230; y: -30; width: 220; height: 220; kind: "game"; ink: "#26ffffff"; rotation: -14 }
                S.Glyph { x: parent.width - 350; y: 70; width: 110; height: 110; kind: "game"; ink: "#14ffffff"; rotation: 10 }
                Rectangle {
                    x: 24; y: 24; width: 44; height: 44; radius: 12; color: "#2bffffff"
                    S.Glyph { anchors.centerIn: parent; width: 26; height: 26; kind: "game"; ink: "#ffffff" }
                }
                Text { x: 24; y: 82; text: "Jeux"; color: "#ffffff"; font.family: S.Theme.font; font.pixelSize: 26; font.weight: Font.Bold }
                Text { x: 24; y: 116; text: "Lanceurs, émulateurs et jeux libres · 214 applications"; color: "#e6ffffff"; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody }
            }
            Row {
                x: 28; y: banner.y + banner.height + 16; spacing: 8
                Repeater {
                    model: ["Tout", "Lanceurs", "Jeux libres", "Émulateurs", "Stratégie", "Action", "Outils de jeu"]
                    Rectangle {
                        required property string modelData
                        required property int index
                        width: chip.implicitWidth + 26; height: 30; radius: 15
                        color: index === 0 ? "#8b6fd0" : S.Theme.control
                        Text { id: chip; anchors.centerIn: parent; text: modelData; color: index === 0 ? "#ffffff" : S.Theme.text; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; font.weight: index === 0 ? Font.DemiBold : Font.Normal }
                    }
                }
            }
            Grid {
                x: 28; y: banner.y + banner.height + 64; width: parent.width - 56
                columns: 3; columnSpacing: 12; rowSpacing: 12
                Repeater {
                    model: [
                        ["Steam", "Boutique et bibliothèque de jeux", "S", "#2f4a68", "Flathub", false],
                        ["Heroic Games Launcher", "Jeux Epic, GOG et Amazon", "H", "#4a5d7c", "AppImage", true],
                        ["Lutris", "Tous vos jeux au même endroit", "L", "#d18a3c", "Flathub", false],
                        ["Bottles", "Programmes Windows dans des bouteilles", "B", "#c44f4f", "Flathub", false],
                        ["RetroArch", "Émulateurs de consoles", "R", "#4b4b5a", "Flathub", false],
                        ["SuperTuxKart", "Course de karts libre", "S", "#3f8f4f", "Debian", false],
                        ["0 A.D.", "Stratégie historique en temps réel", "0", "#8a6a3c", "Flathub", false],
                        ["ProtonUp-Qt", "Versions de Proton et Wine-GE", "P", "#5e6f8f", "Flathub", false],
                        ["MangoHud", "Images par seconde et températures en jeu", "M", "#6b8f3c", "Debian", false]
                    ]
                    Rectangle {
                        required property var modelData
                        width: (parent.width - 24) / 3; height: 78; radius: S.Theme.radiusCard
                        color: S.Theme.card; border.color: S.Theme.line
                        AppIcon { x: 14; anchors.verticalCenter: parent.verticalCenter; letter: modelData[2]; tint: modelData[3] }
                        Txt { x: 70; y: 15; width: parent.width - 84; text: modelData[0]; font.weight: Font.Medium }
                        Dim { x: 70; y: 34; width: parent.width - 84; text: modelData[1] }
                        Row {
                            x: 70; y: 52; spacing: 6
                            Badge { text: modelData[4]; tone: modelData[4] === "Flathub" ? root.flathub : modelData[4] === "Debian" ? root.debian : root.appimage }
                            Dim { visible: modelData[5]; text: "✓ Installée"; anchors.verticalCenter: parent.verticalCenter; color: "#7cbf7a" }
                        }
                    }
                }
            }
        }

        // ===== 5 : installation d'un .deb téléchargé (ouvert depuis Hako) =====
        Rectangle {
            visible: root.page === 5
            anchors.fill: parent; radius: S.Theme.radiusWindow; color: "#80000000"
            Rectangle {
                anchors.centerIn: parent; width: 470; height: 300; radius: S.Theme.radiusWindow
                color: S.Theme.window; border.color: S.Theme.border
                AppIcon { x: 22; y: 22; letter: "D"; tint: "#6b74d6"; size: 48 }
                Txt { x: 84; y: 24; text: "Installer Discord ?"; font.pixelSize: S.Theme.fontTitle + 1; font.weight: Font.DemiBold }
                Dim { x: 84; y: 48; text: "discord-0.0.80.deb · Téléchargements · 98 Mo" }
                Column {
                    x: 22; y: 88; width: parent.width - 44; spacing: 12
                    Rectangle {
                        width: parent.width; height: 74; radius: S.Theme.radiusControl; color: Qt.rgba(0.89, 0.70, 0.39, 0.12)
                        border.color: Qt.rgba(0.89, 0.70, 0.39, 0.35)
                        Txt { x: 12; y: 10; width: parent.width - 24; text: "Fichier téléchargé, non vérifié par Debian"; color: "#e3b264"; font.weight: Font.Medium }
                        Dim { x: 12; y: 30; width: parent.width - 24; wrapMode: Text.Wrap; text: "Il aura accès à tout le système. Discord existe aussi sur Flathub, isolé et mis à jour automatiquement." }
                    }
                    Grid {
                        columns: 2; columnSpacing: 24; rowSpacing: 5
                        Dim { text: "Éditeur" } Txt { text: "Discord Inc." }
                        Dim { text: "À ajouter" } Txt { text: "3 paquets Debian (libappindicator3-1, …)" }
                    }
                }
                Row {
                    anchors.right: parent.right; anchors.rightMargin: 20; anchors.bottom: parent.bottom; anchors.bottomMargin: 18; spacing: 8
                    S.Button { text: "Annuler" }
                    S.Button { text: "Voir sur Flathub" }
                    S.Button { text: "Installer"; primary: true }
                }
            }
        }
    }
}
