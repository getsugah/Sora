import QtQuick

// Ombre douce en couches superposées : fonctionne aussi sans MultiEffect
// (rendu logiciel). À placer sous une surface flottante, mêmes dimensions.
Item {
    id: root
    property real radius: Theme.radiusWindow
    property int depth: 10
    property real strength: Theme.dark ? 0.32 : 0.10
    z: -1
    Repeater {
        model: 5
        Rectangle {
            required property int index
            readonly property real grow: root.depth * (index + 1) / 5
            x: -grow / 2; y: -grow / 2 + root.depth * 0.35
            width: root.width + grow; height: root.height + grow
            radius: root.radius + grow / 2
            color: "transparent"
            border.width: Math.max(1, grow / 2)
            border.color: Qt.rgba(Theme.shadow.r, Theme.shadow.g, Theme.shadow.b, root.strength * (1 - index / 5) / 2)
        }
    }
}
