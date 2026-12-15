import QtQuick
import QtQuick.Controls.Basic as C

Rectangle {
    id: root
    readonly property bool hardware: sessionSettings.hardwarePage >= 0
    width: 420; height: hardware ? Math.max(240, Math.min(524, Screen.height - 155)) : sessionSettings.appearance ? 480 : 518; radius: 18
    color: "#162538"; border.color: "#55728e"
    Shortcut { enabled: sessionSettings.opened; sequence: "Escape"; onActivated: sessionSettings.appearance || root.hardware ? sessionSettings.showAppearance(false) : sessionSettings.close() }
    component Label: Text {
        font.family: "Inter"; font.pixelSize: 14; color: "#edf5ff"
        verticalAlignment: Text.AlignVCenter
    }
    component Action: C.Button {
        height: 40
        Accessible.name: text
        contentItem: Label { text: parent.text; horizontalAlignment: Text.AlignHCenter }
        background: Rectangle {
            radius: 9
            color: parent.hovered ? "#406487" : "#293f58"
            border.color: parent.visualFocus ? "#bce6ff" : "transparent"
        }
    }
    Label { x: 22; y: 17; height: 32; text: root.hardware ? "Matériel et connexions" : sessionSettings.appearance ? "Apparence" : "Réglages"; font.bold: true; font.pixelSize: 20 }
    Action { x: 310; y: 17; width: 88; height: 32; text: "Fermer"; onClicked: sessionSettings.close() }
    DevicePanel {
        visible: root.hardware
        x: 22; y: 62; width: 376; height: parent.height - y - 16
        onVisibleChanged: if (visible) devices.refresh()
    }
    Appearance {
        visible: sessionSettings.appearance
        x: 22; y: 62; width: 376
    }
    Column {
        visible: !root.hardware && !sessionSettings.appearance
        x: 22; y: 62; width: 376
        Label { height: 32; text: "Bureau Sora"; color: "#add7ff"; font.bold: true }
        Row {
            spacing: 8
            Action { width: 184; text: "Fond et horloge"; onClicked: sessionSettings.showAppearance(true) }
            Action { width: 184; text: "Personnaliser le dock"; onClicked: desktop.configure(true) }
        }
        Item { height: 8; width: 1 }
        Row {
            spacing: 8
            Action { width: 184; text: "Wi-Fi et Bluetooth"; onClicked: sessionSettings.showHardware(0) }
            Action { width: 184; text: "Écrans et saisie"; onClicked: sessionSettings.showHardware(1) }
        }
        SettingsSwitch {
            text: "Afficher le numéro du bureau"
            checked: sessionSettings.numbered
            onToggled: sessionSettings.setNumbered(checked)
        }
        Rectangle { width: parent.width; height: 1; color: "#3d536c" }
        Label { height: 44; text: "Système · Musubi"; color: "#add7ff"; font.bold: true }
        Grid {
            columns: 2; spacing: 8
            Repeater {
                model: [["hibiki", "Son et microphone"], ["tsunagu", "Réseau et partage"],
                        ["sobi", "Appareils"], ["inku", "Imprimantes"],
                        ["kura", "Disques"], ["mamori", "Entretien et mises à jour"]]
                Action {
                    required property var modelData
                    width: 184; text: modelData[1]
                    visible: sessionSettings.available(modelData[0])
                    onClicked: sessionSettings.openMusubi(modelData[0])
                }
            }
        }
        Item { height: 12; width: 1 }
        Action {
            width: parent.width; height: 44
            text: "Ouvrir tous les réglages de Musubi"
            enabled: sessionSettings.available("")
            background: Rectangle {
                radius: 10; color: parent.hovered ? "#427bad" : "#335f85"
                border.color: parent.visualFocus ? "white" : "#577ea2"
            }
            onClicked: sessionSettings.openMusubi("")
        }
        Label {
            width: parent.width; height: 46; wrapMode: Text.Wrap
            font.pixelSize: 12
            color: sessionSettings.error ? "#ffc2b8" : "#b7cde3"
            text: sessionSettings.error || (sessionSettings.available("") ?
                  "Les rubriques s’ouvrent dans Musubi." : "Musubi est absent. Les réglages du bureau restent disponibles.")
        }
    }
}
