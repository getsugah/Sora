// Bouton texte : principal (accent) ou discret.
import QtQuick
import Sora.UI

Rectangle {
    id: root
    property string text
    property bool primary: false
    property bool enabled: true
    signal clicked()
    implicitWidth: Math.max(88, label.implicitWidth + 28); implicitHeight: 32
    radius: Theme.radiusControl
    color: !enabled ? Theme.control
         : primary ? (tap.pressed ? Qt.darker(Theme.accent, 1.2) : hover.hovered ? Qt.lighter(Theme.accent, 1.08) : Theme.accent)
         : tap.pressed ? Qt.darker(Theme.control, 1.6) : hover.hovered ? Theme.hover : Theme.control
    Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    Accessible.role: Accessible.Button
    Accessible.name: text
    activeFocusOnTab: enabled
    Keys.onReturnPressed: if (enabled) clicked()
    Keys.onEnterPressed: if (enabled) clicked()
    Keys.onSpacePressed: if (enabled) clicked()
    FocusRing { }
    Label {
        id: label
        anchors.centerIn: parent
        text: root.text
        font.weight: Font.Medium
        color: !root.enabled ? Theme.textDisabled : root.primary ? Theme.accentText : Theme.text
    }
    HoverHandler { id: hover; enabled: root.enabled }
    TapHandler { id: tap; enabled: root.enabled; onTapped: root.clicked() }
}
