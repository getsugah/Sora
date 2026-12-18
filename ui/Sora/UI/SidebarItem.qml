// Entrée de barre latérale : pictogramme d'accent ou pastille pastel, sélection en pastille.
import QtQuick
import Sora.UI

Rectangle {
    id: root
    property string icon
    property string label
    property bool selected: false
    property bool muted: false          // fenêtre inactive : sélection neutre
    property bool dim: false            // entrée indisponible
    property color tint: "transparent"  // pastille pastel facultative
    readonly property bool tiled: tint.a > 0
    signal clicked()
    width: parent ? parent.width : 180
    height: tiled ? 31 : Theme.sidebarItemHeight
    radius: Theme.radiusControl
    color: selected ? (muted ? Theme.control : Theme.selection)
         : hover.hovered && !dim ? Theme.control : "transparent"
    Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    Accessible.role: Accessible.ListItem
    Accessible.name: label
    Accessible.selected: selected
    activeFocusOnTab: !dim
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()
    Keys.onSpacePressed: clicked()
    FocusRing { anchors.margins: -1 }
    readonly property color fg: selected && !muted ? Theme.selectionText : (dim ? Theme.textDisabled : Theme.text)
    Rectangle {
        visible: root.tiled; x: 6; anchors.verticalCenter: parent.verticalCenter
        width: 21; height: 21; radius: 6; color: root.tint
        Glyph { anchors.centerIn: parent; width: 13; height: 13; kind: root.icon; ink: Theme.accentText }
    }
    Glyph {
        visible: !root.tiled; x: 9; anchors.verticalCenter: parent.verticalCenter; kind: root.icon
        ink: root.selected && !root.muted ? Theme.selectionText : (root.dim ? Theme.textDisabled : Theme.accent)
    }
    Label {
        x: 33; height: parent.height; width: parent.width - 40; elide: Text.ElideRight
        text: root.label; color: root.fg
        font.weight: root.selected ? Font.Medium : Font.Normal
    }
    HoverHandler { id: hover; enabled: !root.dim }
    TapHandler { enabled: !root.dim; onTapped: root.clicked() }
}
