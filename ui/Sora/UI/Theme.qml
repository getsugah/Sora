// Jetons de Sora UI : couleurs, rayons, espacements, typographie.
// Valeurs issues de la maquette V3 (design/maquettes/v3). Sombre par défaut.
pragma Singleton
import QtQuick

QtObject {
    property bool dark: true

    // Surfaces
    readonly property color window:     dark ? "#2a2f37" : "#ffffff"
    readonly property color sidebar:    dark ? "#1a1e25" : "#e3e8f1"
    readonly property color card:       dark ? "#323843" : "#f5f7fb"
    readonly property color cardHover:  dark ? "#3b414c" : "#ebeff5"
    readonly property color field:      dark ? "#1f232a" : "#f5f7fb"   // champ de saisie
    // Surfaces flottantes (menus, bulles) : plus claires que la fenêtre en sombre.
    readonly property color menu:       dark ? "#363c47" : "#ffffff"
    readonly property color menuBorder: dark ? "#1affffff" : "#1f000000"
    readonly property color shadow:     dark ? "#000000" : "#1b2a40"
    readonly property color raised:     dark ? "#454c58" : "#ffffff"   // pastille d'un sélecteur
    readonly property color control:    dark ? "#14ffffff" : "#0f000000" // fond des boutons discrets
    readonly property color hover:      dark ? "#24ffffff" : "#14000000" // survol d'un bouton du shell
    readonly property color island:     dark ? "#c41b1f26" : "#d2f5f6fa"
    readonly property color dock:       dark ? "#b01b1f26" : "#bff5f6fa"

    // Traits
    readonly property color line:       dark ? "#14ffffff" : "#14000000"
    readonly property color border:     dark ? "#2effffff" : "#1f000000"
    readonly property color sideEdge:   dark ? "#66000000" : "#24000000"
    readonly property color islandLine: dark ? "#24ffffff" : "#80ffffff"

    // Texte
    readonly property color text:       dark ? "#e7eaef" : "#202a38"
    readonly property color textSecondary: dark ? "#8e98a6" : "#687789"
    readonly property color textDisabled:  dark ? "#6b7480" : "#9aa5b3"

    // Accent et sélection
    readonly property color accent:     "#609bc5"
    readonly property color selection:  dark ? "#4d609bc5" : "#40609bc5"
    readonly property color selectionText: dark ? "#ffffff" : "#1d4f75"
    readonly property color danger:     "#e06c6c"
    readonly property color warm:       dark ? "#ffcdaf" : "#c4683f"     // éteindre, soleil du logo

    // Pastels des rubriques (Musubi, réglages)
    readonly property var tints: ({
        home: "#8fa6c2", dock: "#6fa9d8", appearance: "#b89ad8", network: "#5fb0e6",
        screen: "#6cc0a0", sound: "#e8998a", input: "#9aa6b8", notifications: "#e3b264", power: "#7cbf7a"
    })

    // Formes et rythme (unités logiques)
    readonly property int radiusWindow: 12
    readonly property int radiusCard: 10
    readonly property int radiusControl: 7
    readonly property int spacing: 8
    readonly property int headerHeight: 52
    readonly property int rowHeight: 44
    readonly property int sidebarItemHeight: 28

    // Typographie
    readonly property string font: "Inter"
    readonly property int fontSmall: 12
    readonly property int fontBody: 13
    readonly property int fontTitle: 15
    readonly property int fontPage: 19

    // Mouvement : court et interruptible (design/ANIMATIONS.md)
    readonly property int durationFast: 120
    readonly property int durationNormal: 200
}
