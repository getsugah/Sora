import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sora.UI as S

// Sora UI Gallery : une page par famille, barre latérale à gauche, bascule sombre/clair.
// Tout ce qui est montré vient de Sora UI (Sora.UI) et du style Sora.Controls : pas de dessin local.
Rectangle {
    id: root
    property bool dark: true
    property int page: 0
    readonly property var pageNames: ["couleurs", "typographie", "composants", "controles", "menus", "mouvement", "accessibilite"]
    readonly property var pageTitles: ["Couleurs", "Typographie", "Composants Sora UI", "Contrôles", "Menus et dialogues", "Mouvement", "Accessibilité"]
    readonly property var pageIcons: ["palette", "doc", "grid", "sliders", "list", "play", "keyboard"]
    readonly property int pageCount: pageNames.length
    color: S.Theme.window
    Binding { target: S.Theme; property: "dark"; value: root.dark }

    Accessible.role: Accessible.Pane
    Accessible.name: "Sora UI Gallery"

    // Barre latérale
    Rectangle {
        id: side
        width: 220; height: parent.height
        color: S.Theme.sidebar
        Column {
            x: 10; y: 16; width: parent.width - 20; spacing: 2
            S.Label { text: "Sora UI"; font.pixelSize: S.Theme.fontPage; font.weight: Font.DemiBold; leftPadding: 10; bottomPadding: 12 }
            S.SidebarHeading { text: "Fondations"; width: parent.width }
            Repeater {
                model: root.pageCount
                S.SidebarItem {
                    required property int index
                    width: parent.width
                    icon: root.pageIcons[index]
                    label: root.pageTitles[index]
                    selected: root.page === index
                    onClicked: root.page = index
                }
            }
        }
        Row {
            x: 20; anchors.bottom: parent.bottom; anchors.bottomMargin: 18; spacing: 10
            S.Switch { id: darkSwitch; name: "Thème sombre"; checked: root.dark; onToggled: (on) => root.dark = on }
            S.Label { text: "Sombre"; anchors.verticalCenter: parent.verticalCenter }
        }
    }

    // Contenu
    Item {
        anchors { left: side.right; right: parent.right; top: parent.top; bottom: parent.bottom }
        S.Label {
            id: title
            x: 32; y: 22
            text: root.pageTitles[root.page]
            font.pixelSize: S.Theme.fontPage; font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
        }
        Flickable {
            id: scroller
            anchors { fill: parent; topMargin: 64 }
            contentHeight: loader.height + 40
            clip: true
            ScrollBar.vertical: ScrollBar { }
            Loader {
                id: loader
                x: 32; width: scroller.width - 64
                sourceComponent: [colors, typography, components, controls, popups, motion, accessibility][root.page]
            }
        }
    }

    // ------------------------------------------------------------ Couleurs
    Component {
        id: colors
        Flow {
            spacing: 12
            Repeater {
                model: S.Theme.colorNames
                Rectangle {
                    required property string modelData
                    width: 150; height: 86; radius: S.Theme.radiusCard
                    color: S.Theme.card; border.color: S.Theme.line
                    // damier sous les couleurs translucides
                    Rectangle {
                        x: 8; y: 8; width: parent.width - 16; height: 40; radius: 6; clip: true
                        // Couleurs translucides : vues sur la fenêtre, là où elles servent (damier discret).
                        color: S.Theme.window
                        Grid {
                            columns: 18; Repeater { model: 72; Rectangle { width: 8; height: 8; color: (index + Math.floor(index / 18)) % 2 ? S.Theme.line : "transparent" } }
                        }
                        Rectangle { anchors.fill: parent; color: S.Theme[modelData] }
                    }
                    S.Label { x: 10; y: 54; text: modelData; font.pixelSize: S.Theme.fontSmall; font.weight: Font.Medium }
                    S.Label { x: 10; y: 69; text: String(S.Theme[modelData]); font.pixelSize: 10; color: S.Theme.textSecondary }
                }
            }
        }
    }

    // ------------------------------------------------------------ Typographie
    Component {
        id: typography
        Column {
            spacing: 14
            Repeater {
                model: [["Page", S.Theme.fontPage, Font.DemiBold], ["Titre", S.Theme.fontTitle, Font.DemiBold],
                        ["Corps", S.Theme.fontBody, Font.Normal], ["Corps moyen", S.Theme.fontBody, Font.Medium],
                        ["Petit", S.Theme.fontSmall, Font.Normal]]
                Row {
                    required property var modelData
                    spacing: 24
                    S.Label { width: 140; text: modelData[0] + " · " + modelData[1] + " px"; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall; anchors.baseline: sample.baseline }
                    S.Label { id: sample; text: "Sora, le ciel au-dessus du bureau"; font.pixelSize: modelData[1]; font.weight: modelData[2] }
                }
            }
            Row {
                spacing: 24
                S.Label { width: 140; text: "Mono · 13 px"; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                S.Label { text: "sudo apt install sora-session"; font.family: S.Theme.fontMono }
            }
            Row {
                spacing: 24
                S.Label { width: 140; text: "Secondaire / désactivé"; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                S.Label { text: "Texte secondaire"; color: S.Theme.textSecondary }
                S.Label { text: "Texte désactivé"; color: S.Theme.textDisabled }
                Label { text: "<a href='https://www.debian.org'>Lien</a>"; textFormat: Text.RichText }
            }
        }
    }

    // ------------------------------------------------------------ Composants Sora UI
    Component {
        id: components
        Column {
            spacing: 22
            Section { text: "Boutons" }
            Row {
                spacing: 10
                S.Button { text: "Principal"; primary: true }
                S.Button { text: "Discret" }
                S.Button { text: "Désactivé"; enabled: false }
                S.IconButton { icon: "search"; name: "Rechercher" }
                S.IconButton { icon: "trash"; name: "Supprimer"; destructive: true }
                S.IconButton { icon: "plus"; name: "Ajouter"; round: true }
            }
            Section { text: "Choix" }
            Row {
                spacing: 16
                S.Switch { name: "Exemple activé"; checked: true }
                S.Switch { name: "Exemple désactivé" }
                S.Segmented { options: ["Jour", "Semaine", "Mois"]; currentIndex: 1; name: "Période" }
            }
            Section { text: "Saisie" }
            Row {
                spacing: 10
                S.TextField { width: 240; placeholder: "Rechercher" }
                S.TextField { width: 240; text: "secret"; echoMode: TextInput.Password }
            }
            Section { text: "Carte de réglages" }
            S.Card {
                width: Math.min(parent.width, 520)
                S.SettingRow { first: true; label: "Sombre"; S.Switch { name: "Sombre"; checked: true } }
                S.SettingRow { label: "Taille du dock"; description: "Petite, moyenne ou grande"; S.Segmented { options: ["P", "M", "G"]; currentIndex: 1; name: "Taille" } }
            }
            Section { text: "Barre latérale" }
            Rectangle {
                width: 240; height: col.implicitHeight + 16; radius: S.Theme.radiusCard; color: S.Theme.sidebar
                Column {
                    id: col; x: 8; y: 8; width: parent.width - 16; spacing: 2
                    S.SidebarHeading { text: "Emplacements"; width: parent.width }
                    S.SidebarItem { width: parent.width; icon: "home"; label: "Dossier personnel"; selected: true }
                    S.SidebarItem { width: parent.width; icon: "download"; label: "Téléchargements" }
                    S.SidebarItem { width: parent.width; icon: "usb"; label: "Clé USB"; muted: true }
                }
            }
            Section { text: "Pictogrammes" }
            Flow {
                width: parent.width; spacing: 6
                Repeater {
                    model: ["back", "fwd", "up", "plus", "split", "tab", "star", "refresh", "phone", "grid", "list", "search", "more", "min", "max", "close",
                            "home", "folder", "desktop", "download", "doc", "image", "music", "video", "drive", "usb", "eject", "trash", "network", "sliders",
                            "palette", "dock", "screen", "keyboard", "wifi", "sound", "battery", "power", "terminal", "rotate-right", "rotate-left", "info",
                            "fullscreen", "copy", "play", "bell", "game", "brush", "tool"]
                    Rectangle {
                        required property string modelData
                        width: 34; height: 34; radius: 6; color: S.Theme.control
                        S.Glyph { anchors.centerIn: parent; width: 16; height: 16; kind: parent.modelData; ink: S.Theme.text }
                        ToolTip.visible: tipHover.hovered; ToolTip.text: modelData
                        HoverHandler { id: tipHover }
                    }
                }
            }
            Section { text: "Boutons de fenêtre et ombre" }
            Row {
                spacing: 24
                S.WindowButtons { active: true }
                Rectangle { width: 120; height: 60; radius: S.Theme.radiusWindow; color: S.Theme.window; border.color: S.Theme.border; S.Shadow { anchors.fill: parent; radius: parent.radius } }
            }
        }
    }

    // ------------------------------------------------------------ Contrôles (Sora.Controls)
    Component {
        id: controls
        Column {
            spacing: 22
            Section { text: "Boutons" }
            Row {
                spacing: 10
                Button { text: "Valider"; highlighted: true }
                Button { text: "Annuler" }
                Button { text: "Plat"; flat: true }
                Button { text: "Désactivé"; enabled: false }
                ToolButton { text: "Outil" }
            }
            Section { text: "Cases, boutons radio, interrupteurs" }
            Row {
                spacing: 18
                CheckBox { text: "Cochée"; checked: true }
                CheckBox { text: "Partielle"; tristate: true; checkState: Qt.PartiallyChecked }
                CheckBox { text: "Vide" }
                RadioButton { text: "Un"; checked: true }
                RadioButton { text: "Deux" }
                Switch { text: "Wi-Fi"; checked: true }
            }
            Section { text: "Valeurs" }
            Row {
                spacing: 24
                Slider { width: 200; value: 0.4 }
                Column {
                    spacing: 12; anchors.verticalCenter: parent.verticalCenter
                    ProgressBar { width: 200; value: 0.65 }
                    ProgressBar { width: 200; indeterminate: true }
                }
                BusyIndicator { running: true }
            }
            Section { text: "Saisie" }
            Row {
                spacing: 10
                TextField { width: 220; placeholderText: "Nom du fichier" }
                ComboBox { width: 180; model: ["Français", "English", "日本語"] }
                ComboBox { width: 180; editable: true; model: ["100 %", "125 %", "150 %"] }
            }
            TextArea { width: Math.min(parent.width, 460); placeholderText: "Notes" }
            Section { text: "Onglets et listes" }
            TabBar {
                TabButton { text: "Aperçu"; width: 110 }
                TabButton { text: "Applications"; width: 110 }
                TabButton { text: "Processus"; width: 110 }
            }
            Frame {
                width: 300; height: 150; padding: 4
                ListView {
                    anchors.fill: parent; clip: true; model: 20; currentIndex: 2
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AlwaysOn }
                    delegate: ItemDelegate { required property int index; width: ListView.view.width - 12; text: "Élément " + (index + 1); highlighted: ListView.isCurrentItem }
                }
            }
        }
    }

    // ------------------------------------------------------------ Menus et dialogues
    Component {
        id: popups
        Item {
            width: parent ? parent.width : 600; height: 460
            Row {
                spacing: 10
                Button { text: "Menu"; onClicked: menu.popup() }
                Button { text: "Dialogue"; onClicked: dialog.open() }
                Button { text: "Info-bulle"; ToolTip.visible: hovered || root.page === 4; ToolTip.text: "Info-bulle de Sora" }
            }
            Menu {
                id: menu
                x: 0; y: 48
                MenuItem { text: "Ouvrir" }
                MenuItem { text: "Renommer" }
                MenuSeparator { }
                MenuItem { text: "Afficher les fichiers cachés"; checkable: true; checked: true }
                Menu { title: "Envoyer vers"; MenuItem { text: "Clé USB" } }
                MenuItem { text: "Indisponible"; enabled: false }
            }
            Dialog {
                id: dialog
                x: 300; y: 48; anchors.centerIn: undefined
                title: "Remplacer « notes.txt » ?"
                modal: false
                standardButtons: Dialog.Cancel | Dialog.Ok
                Label { text: "Un fichier du même nom existe déjà."; color: S.Theme.textSecondary }
            }
            Component.onCompleted: { menu.open(); dialog.open() }
        }
    }

    // ------------------------------------------------------------ Mouvement
    Component {
        id: motion
        Column {
            spacing: 22
            S.Label { text: "Court et interruptible (design/ANIMATIONS.md). Cliquer sur une piste pour relancer."; color: S.Theme.textSecondary }
            Repeater {
                model: [["Rapide", S.Theme.durationFast], ["Normal", S.Theme.durationNormal]]
                Column {
                    required property var modelData
                    spacing: 6
                    S.Label { text: modelData[0] + " · " + modelData[1] + " ms · OutCubic"; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary }
                    Rectangle {
                        width: 420; height: 36; radius: S.Theme.radiusControl; color: S.Theme.control
                        Rectangle {
                            id: puck
                            width: 28; height: 28; y: 4; radius: 14; color: S.Theme.accent
                            x: 4
                            SequentialAnimation on x {
                                loops: Animation.Infinite
                                NumberAnimation { to: 388; duration: modelData[1]; easing.type: Easing.OutCubic }
                                PauseAnimation { duration: 700 }
                                NumberAnimation { to: 4; duration: modelData[1]; easing.type: Easing.OutCubic }
                                PauseAnimation { duration: 700 }
                            }
                        }
                    }
                }
            }
        }
    }

    // ------------------------------------------------------------ Accessibilité
    Component {
        id: accessibility
        Column {
            spacing: 14
            width: parent ? parent.width : 600
            S.Label {
                width: parent.width; wrapMode: Text.Wrap
                text: "Chaque composant a un rôle et un nom accessibles (lecteur d'écran via AT-SPI), se manipule au clavier (Tab, Espace, Entrée, flèches) et montre un contour d'accent quand il a le focus clavier. Appuyer sur Tab ici pour parcourir."
            }
            Row {
                spacing: 10
                Button { text: "Premier"; focus: true }
                CheckBox { text: "Case" }
                Switch { text: "Interrupteur" }
                Slider { width: 140; value: 0.5; Accessible.name: "Volume" }
                TextField { width: 160; placeholderText: "Champ"; Accessible.name: "Champ" }
                S.Button { text: "Sora UI" }
            }
            S.Card {
                width: Math.min(parent.width, 560)
                Repeater {
                    model: [["Contraste du texte", "Corps sur fenêtre : " + root.contrast(S.Theme.text, S.Theme.window).toLocaleString(Qt.locale(), "f", 1) + ":1 (AA ≥ 4,5)"],
                            ["Texte secondaire", "Sur fenêtre : " + root.contrast(S.Theme.textSecondary, S.Theme.window).toLocaleString(Qt.locale(), "f", 1) + ":1"],
                            ["Accent", "Texte sur accent : " + root.contrast(S.Theme.accentText, S.Theme.accent).toLocaleString(Qt.locale(), "f", 1) + ":1"]]
                    S.SettingRow {
                        required property var modelData
                        required property int index
                        first: index === 0
                        label: modelData[0]; description: modelData[1]
                    }
                }
            }
        }
    }

    // Rapport de contraste WCAG entre deux couleurs.
    function luminance(c) {
        const f = (v) => v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)
        return 0.2126 * f(c.r) + 0.7152 * f(c.g) + 0.0722 * f(c.b)
    }
    function contrast(a, b) {
        const la = luminance(a), lb = luminance(b)
        return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05)
    }

    component Section: S.Label {
        font.pixelSize: S.Theme.fontTitle; font.weight: Font.DemiBold
        Accessible.role: Accessible.Heading
    }
}
