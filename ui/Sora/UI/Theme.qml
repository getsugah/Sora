// Jetons de Sora UI : couleurs, rayons, espacements, typographie, mouvement.
// Généré par ui/tokens/generate.py depuis ui/tokens/sora.json : ne pas modifier à la main.
pragma Singleton
import QtQuick

QtObject {
    property bool dark: true

    readonly property color window:          dark ? "#2a2f37" : "#ffffff"
    readonly property color sidebar:         dark ? "#1a1e25" : "#e3e8f1"
    readonly property color card:            dark ? "#323843" : "#f5f7fb"
    readonly property color cardHover:       dark ? "#3b414c" : "#ebeff5"
    readonly property color field:           dark ? "#1f232a" : "#f5f7fb"
    readonly property color view:            dark ? "#1f232a" : "#ffffff"
    readonly property color menu:            dark ? "#363c47" : "#ffffff"
    readonly property color menuBorder:      dark ? "#1affffff" : "#1f000000"
    readonly property color tooltip:         dark ? "#101318" : "#202a38"
    readonly property color tooltipText:     "#ffffff"
    readonly property color shadow:          dark ? "#000000" : "#1b2a40"
    readonly property color scrim:           dark ? "#80000000" : "#40000000"
    readonly property color raised:          dark ? "#454c58" : "#ffffff"
    readonly property color track:           dark ? "#3c434d" : "#d3d8e1"
    readonly property color knob:            "#ffffff"
    readonly property color control:         dark ? "#14ffffff" : "#0f000000"
    readonly property color hover:           dark ? "#24ffffff" : "#14000000"
    readonly property color island:          dark ? "#c41b1f26" : "#d2f5f6fa"
    readonly property color dock:            dark ? "#b01b1f26" : "#bff5f6fa"
    readonly property color titlebar:        dark ? "#23272e" : "#f3f5f9"
    readonly property color header:          dark ? "#1f232a" : "#e3e8f1"
    readonly property color line:            dark ? "#14ffffff" : "#14000000"
    readonly property color border:          dark ? "#2effffff" : "#1f000000"
    readonly property color sideEdge:        dark ? "#66000000" : "#24000000"
    readonly property color islandLine:      dark ? "#24ffffff" : "#80ffffff"
    readonly property color text:            dark ? "#e7eaef" : "#202a38"
    readonly property color textSecondary:   dark ? "#8e98a6" : "#687789"
    readonly property color textDisabled:    dark ? "#6b7480" : "#9aa5b3"
    readonly property color placeholder:     dark ? "#8b94a1" : "#8792a2"
    readonly property color accent:          "#609bc5"
    readonly property color accentText:      "#13202b"
    readonly property color tintText:        "#ffffff"
    readonly property color dangerText:      "#ffffff"
    readonly property color accentAlternate: "#4f86ad"
    readonly property color selection:       dark ? "#4d609bc5" : "#40609bc5"
    readonly property color selectionText:   dark ? "#ffffff" : "#1d4f75"
    readonly property color link:            dark ? "#8bbbe0" : "#3a74a3"
    readonly property color visited:         dark ? "#c49bd9" : "#8a55a8"
    readonly property color danger:          "#e06c6c"
    readonly property color dangerSoft:      "#33e06c6c"
    readonly property color warning:         "#e3b264"
    readonly property color success:         "#7cbf7a"
    readonly property color warm:            dark ? "#ffcdaf" : "#c4683f"
    readonly property color glyph:           dark ? "#c3cad4" : "#4a5566"
    readonly property color bevelLight:      dark ? "#3d434e" : "#ffffff"
    readonly property color bevelMidlight:   dark ? "#383e49" : "#eef1f6"
    readonly property color bevelMid:        dark ? "#2c313a" : "#d5dbe4"
    readonly property color bevelDark:       dark ? "#16191e" : "#b9c1cd"
    readonly property color bevelShadow:     dark ? "#000000" : "#7a8494"
    readonly property color alternateBase:   dark ? "#252a32" : "#f0f3f8"

    // Noms des couleurs (Gallery, essais)
    readonly property var colorNames: ["window", "sidebar", "card", "cardHover", "field", "view", "menu", "menuBorder", "tooltip", "tooltipText", "shadow", "scrim", "raised", "track", "knob", "control", "hover", "island", "dock", "titlebar", "header", "line", "border", "sideEdge", "islandLine", "text", "textSecondary", "textDisabled", "placeholder", "accent", "accentText", "tintText", "dangerText", "accentAlternate", "selection", "selectionText", "link", "visited", "danger", "dangerSoft", "warning", "success", "warm", "glyph", "bevelLight", "bevelMidlight", "bevelMid", "bevelDark", "bevelShadow", "alternateBase"]

    // Pastels des rubriques (Musubi, réglages)
    readonly property var tints: ({ home: "#8fa6c2", dock: "#6fa9d8", appearance: "#b89ad8", network: "#5fb0e6", screen: "#6cc0a0", sound: "#e8998a", input: "#9aa6b8", notifications: "#e3b264", power: "#7cbf7a" })

    // Couleurs catégorielles ordonnées (avatars, courbes)
    readonly property var series: ["#4f9fd6", "#8b6fd0", "#d86a8f", "#e09a4a", "#4fae8c"]

    readonly property int radiusWindow: 12
    readonly property int radiusCard: 10
    readonly property int radiusControl: 7
    readonly property int spacing: 8
    readonly property int headerHeight: 52
    readonly property int rowHeight: 44
    readonly property int sidebarItemHeight: 28
    readonly property int titleBar: 32

    readonly property string font: "Inter"
    readonly property string fontMono: "JetBrains Mono"
    readonly property int fontSmall: 12
    readonly property int fontBody: 13
    readonly property int fontTitle: 15
    readonly property int fontPage: 19

    readonly property int durationFast: 120
    readonly property int durationNormal: 200
}
