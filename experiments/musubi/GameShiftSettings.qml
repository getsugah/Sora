import QtQuick
import QtQuick.Dialogs as D
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    signal navigate(string page)
    spacing: 14
    readonly property string path: gameShiftApi.selected
    Component.onCompleted: gameShiftApi.refresh()
    S.Card {
        width: parent.width
        Item {
            width: parent.width; height: intro.height + 36
            Column {
                id: intro
                x: 18; y: 18; width: parent.width - 36; spacing: 12
                Item {
                    width: parent.width; height: 36
                    S.Title { text: "GameShift"; anchors.verticalCenter: parent.verticalCenter }
                    S.Button {
                        anchors.right: parent.right; primary: true
                        text: gameShiftApi.ready ? "Ouvrir GameShift" : "Choisir une AppImage…"
                        onClicked: gameShiftApi.ready ? gameShiftApi.launch() : picker.open()
                    }
                }
                S.Label {
                    width: parent.width; wrapMode: Text.Wrap
                    text: "Surveillez les températures, réglez les profils du processeur et de la carte graphique, puis mesurez les performances dans la fenêtre de GameShift."
                }
                S.Caption {
                    width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                    color: gameShiftApi.ready ? S.Theme.textSecondary : S.Theme.warning
                    text: !view.path ? "GameShift introuvable. Placez son AppImage dans ~/Applications et autorisez son exécution."
                        : gameShiftApi.ready ? view.path : view.path + "\nAutorisez l’exécution du fichier dans ses propriétés, puis actualisez."
                }
                C.ComboBox {
                    visible: count > 1; width: parent.width
                    Accessible.name: "Version de GameShift"
                    model: gameShiftApi.paths
                    currentIndex: gameShiftApi.paths.indexOf(view.path)
                    onActivated: i => gameShiftApi.select(i)
                }
                Flow {
                    width: parent.width; spacing: 8
                    S.Button { text: "Actualiser"; onClicked: gameShiftApi.refresh() }
                    S.Button { visible: gameShiftApi.ready; text: "Autre AppImage…"; onClicked: picker.open() }
                }
                S.Label {
                    visible: !!text; width: parent.width; textFormat: Text.PlainText
                    wrapMode: Text.Wrap; text: gameShiftApi.message
                }
            }
        }
    }
    S.Title { text: "Matériel détecté" }
    S.Card {
        width: parent.width
        Repeater {
            model: [["Processeur",machine.cpu],["Carte graphique",machine.gpu],["Mémoire",machine.memory],["Noyau",machine.kernel]]
            S.SettingRow { required property var modelData; required property int index; first: index === 0; label: modelData[0]; description: modelData[1] || "Non détecté" }
        }
    }
    S.Title { text: "Réglages associés" }
    Flow {
        width: parent.width; spacing: 8
        Repeater {
            model: [["Énergie et veille","power"],["Pilotes et micrologiciels","kudo"],["Jeux","gaming"]]
            S.Button { required property var modelData; text: modelData[0]; onClicked: view.navigate(modelData[1]) }
        }
    }
    D.FileDialog {
        id: picker
        title: "Choisir GameShift"
        nameFilters: ["AppImage (*.AppImage *.appimage)"]
        onAccepted: gameShiftApi.choose(selectedFile)
    }
}
