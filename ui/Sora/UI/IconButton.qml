// Bouton à pictogramme, discret. Le nom accessible sert aussi d'infobulle.
import QtQuick
import Sora.UI

Rectangle {
    id: root
    property string icon
    property string name
    property bool round: false
    property bool enabled: true
    property bool destructive: false
    signal clicked()
    implicitWidth: 30; implicitHeight: 30
    radius: round ? height / 2 : Theme.radiusControl
    color: !enabled ? "transparent"
         : tap.pressed ? Qt.darker(Theme.control, 1.6)
         : hover.hovered ? (destructive ? Theme.danger : Theme.control) : (round ? Theme.control : "transparent")
    Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    Accessible.role: Accessible.Button
    Accessible.name: name
    activeFocusOnTab: enabled
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()
    Keys.onSpacePressed: clicked()
    FocusRing { }
    Glyph {
        anchors.centerIn: parent
        width: root.round ? 12 : 16; height: width
        kind: root.icon
        ink: !root.enabled ? Theme.textDisabled
           : (hover.hovered && root.destructive) ? "#ffffff"
           : hover.hovered ? Theme.text : Theme.textSecondary
    }
    HoverHandler { id: hover; enabled: root.enabled }
    TapHandler { id: tap; enabled: root.enabled; onTapped: root.clicked() }
    ToolTip { visible: hover.hovered && root.name.length > 0; text: root.name }
    component ToolTip: Rectangle {
        property string text
        z: 10; visible: false
        y: parent.height + 6; x: (parent.width - width) / 2
        width: tipText.implicitWidth + 16; height: 24; radius: 6
        color: Theme.dark ? "#101318" : "#202a38"
        Label { id: tipText; anchors.centerIn: parent; text: parent.text; font.pixelSize: Theme.fontSmall; color: "#ffffff" }
    }
}
