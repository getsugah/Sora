import QtQuick
import QtQuick.Controls.Basic as C

Column {
    id: page
    component Label: Text {
        color: "#edf5ff"; font.family: "Inter"; font.pixelSize: 14
        verticalAlignment: Text.AlignVCenter
    }
    component Choice: C.Button {
        property bool chosen: false
        height: 36
        Accessible.name: text
        Accessible.checked: chosen
        contentItem: Label { horizontalAlignment: Text.AlignHCenter; text: parent.text }
        background: Rectangle {
            radius: 9
            color: parent.chosen ? "#335f85" : parent.hovered ? "#406487" : "#293f58"
            border.color: parent.visualFocus ? "white" : parent.chosen ? "#9ad5ff" : "transparent"
        }
    }
    Label { height: 30; text: "Fond d’écran"; color: "#add7ff"; font.bold: true }
    Row {
        spacing: 8
        Repeater {
            model: [["night","Nuit"], ["dawn","Aube"], ["slate","Ardoise"]]
            Choice {
                id: scene
                required property var modelData
                text: modelData[1]
                width: 120; height: 96
                chosen: sessionSettings.wallpaper === modelData[0]
                contentItem: Column {
                    Rectangle {
                        width: 108; height: 60; color: "#263c54"; clip: true
                        Landscape {
                            anchors.fill: parent
                            visible: scene.modelData[0] !== "slate"
                            dawn: scene.modelData[0] === "dawn"
                        }
                    }
                    Label { width: 108; height: 26; text: scene.text; horizontalAlignment: Text.AlignHCenter }
                }
                onClicked: sessionSettings.SetWallpaper(modelData[0])
            }
        }
    }
    Label {
        height: 60; width: parent.width; wrapMode: Text.Wrap
        text: "Pour choisir une photo, faites un clic droit sur une image dans Hako puis choisissez « Définir comme fond d’écran »."
        font.pixelSize: 12; color: "#bdd1e4"
    }
    Label { height: 32; text: "Horloge de la barre du haut"; color: "#add7ff"; font.bold: true }
    Row {
        spacing: 8
        Choice { width: 184; text: "24 heures · 14:30"; chosen: !sessionSettings.twelveHour
            onClicked: sessionSettings.clockFormat(false, sessionSettings.seconds) }
        Choice { width: 184; text: "12 heures · 02:30 PM"; chosen: sessionSettings.twelveHour
            onClicked: sessionSettings.clockFormat(true, sessionSettings.seconds) }
    }
    SettingsSwitch {
        text: "Afficher les secondes"
        checked: sessionSettings.seconds
        onToggled: sessionSettings.clockFormat(sessionSettings.twelveHour, checked)
    }
    Label {
        height: 46; width: parent.width; wrapMode: Text.Wrap
        text: sessionSettings.error || "Les changements s’appliquent immédiatement."
        color: sessionSettings.error ? "#ffc2b8" : "#bdd1e4"; font.pixelSize: 12
    }
    Row {
        spacing: 8
        Choice { width: 108; text: "Retour"; onClicked: sessionSettings.showAppearance(false) }
        Choice { width: 260; text: "Rétablir le fond et l’heure par défaut"; onClicked: sessionSettings.defaults() }
    }
}
