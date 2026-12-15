import QtQuick
import QtQuick.Controls.Basic as C

Rectangle {
    id: root
    width: 424; height: 342; radius: 19
    color: "#162538"; border.color: "#55728e"
    property bool failed: false
    Connections {
        target: desktop
        function onSaveFailed() { root.failed = true }
        function onPreferencesChanged() { root.failed = false }
    }
    Shortcut { sequence: "Escape"; enabled: desktop.configuring; onActivated: desktop.configure(false) }

    component Label: Text {
        color: "#edf5ff"; font.family: "Inter"; font.pixelSize: 14
    }
    component Choice: C.Button {
        property bool selected: false
        height: 36
        Accessible.name: text
        Accessible.checkable: checkable
        Accessible.checked: selected
        background: Rectangle {
            radius: 9
            color: parent.selected ? "#376389" : parent.hovered ? "#334b65" : "#253950"
            border.color: parent.visualFocus ? "white" : parent.selected ? "#85c7f7" : "transparent"
        }
        contentItem: Label {
            text: parent.text
            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        }
    }
    component Option: C.Switch {
        property string explanation
        width: 380; height: 56
        Accessible.name: text
        Accessible.description: explanation
        indicator: Rectangle {
            x: parent.width - width; anchors.verticalCenter: parent.verticalCenter
            width: 42; height: 24; radius: 12
            color: parent.checked ? "#5da7d9" : "#4a5b70"
            border.color: parent.visualFocus ? "white" : "transparent"
            Rectangle {
                x: parent.parent.checked ? 21 : 3; y: 3
                width: 18; height: 18; radius: 9; color: "#f7fbff"
            }
        }
        contentItem: Column {
            spacing: 4
            Label { text: parent.parent.text }
            Label { text: parent.parent.explanation; font.pixelSize: 12; color: "#b1c8df" }
        }
    }
    Column {
        x: 22; y: 19; width: 380
        Label { height: 36; text: "Personnaliser le dock"; font.pixelSize: 19; font.bold: true }
        Label { height: 25; text: "Taille des icônes"; color: "#c5daef" }
        Row {
            height: 52; spacing: 7
            Repeater {
                model: ["Petite", "Normale", "Grande"]
                Choice {
                    required property int index
                    required property string modelData
                    text: modelData; width: 122
                    checkable: true
                    selected: desktop.dockSize === index
                    checked: selected
                    onClicked: desktop.customize(index, desktop.solid, desktop.indicators)
                }
            }
        }
        Option {
            text: "Fond opaque"
            explanation: "Masquer le paysage derrière les icônes."
            checked: desktop.solid
            onToggled: desktop.customize(desktop.dockSize, checked, desktop.indicators)
        }
        Option {
            text: "Repères des applications ouvertes"
            explanation: "Afficher un point sous chaque application ouverte."
            checked: desktop.indicators
            onToggled: desktop.customize(desktop.dockSize, desktop.solid, checked)
        }
        Label {
            height: 37; font.pixelSize: 12
            color: root.failed ? "#ffc1b5" : "#a8c9dd"
            text: root.failed ? "Enregistrement impossible dans ce profil." : "Les changements s’appliquent immédiatement."
        }
        Row {
            spacing: 12
            Choice { width: 250; text: "Rétablir les réglages par défaut"; onClicked: desktop.resetDock() }
            Choice { width: 118; text: "Fermer"; onClicked: desktop.configure(false) }
        }
    }
}
