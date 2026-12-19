import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    required property bool startup
    property var rows: []
    property string problem: ""
    spacing: 14
    function reload() {
        rows = startup ? appSettings.startup() : appSettings.defaults()
    }
    function finish(error) {
        problem = error
        Qt.callLater(reload)
    }
    Component.onCompleted: reload()
    onStartupChanged: Qt.callLater(reload)
    Connections {
        target: view.Window.window
        function onActiveChanged() {
            if (view.Window.active && !picker.visible && !confirmation.visible) view.reload()
        }
    }
    S.Label {
        width: parent.width; visible: !!text; text: view.problem
        color: S.Theme.warning; wrapMode: Text.Wrap; textFormat: Text.PlainText
    }
    Item {
        width: parent.width; height: 34
        S.Title { anchors.verticalCenter: parent.verticalCenter; text: view.startup ? "À la prochaine connexion" : "Ouvrir avec" }
        S.Button {
            anchors.right: parent.right
            text: view.startup ? "Ajouter une application" : "Actualiser"
            primary: view.startup
            onClicked: {
                if (!view.startup) { view.reload(); return }
                picker.options = appSettings.candidates()
                picker.open()
            }
        }
    }
    S.Card {
        width: parent.width
        Repeater {
            model: view.startup ? [] : view.rows
            S.SettingRow {
                id: category
                required property var modelData
                required property int index
                first: index === 0
                label: modelData.label
                readonly property var options: modelData.options
                C.ComboBox {
                    width: Math.min(350, category.width * 0.53)
                    Accessible.name: category.label
                    model: category.options.map(a => a.name)
                    currentIndex: category.options.findIndex(a => a.id === category.modelData.current)
                    displayText: currentIndex >= 0 ? currentText : count ? "Choisir une application" : "Aucune application compatible"
                    enabled: count > 1 || (count === 1 && currentIndex < 0)
                    onActivated: i => view.finish(appSettings.setDefault(category.index, category.options[i].id))
                }
            }
        }
        Repeater {
            model: view.startup ? view.rows : []
            Item {
                id: entry
                required property var modelData
                required property int index
                width: parent.width; height: 64
                Rectangle { visible: entry.index > 0; x: 14; width: parent.width - 28; height: 1; color: S.Theme.line }
                Column {
                    x: 16; width: actions.x - 26; spacing: 4; anchors.verticalCenter: parent.verticalCenter
                    S.Label {
                        width: parent.width; font.weight: Font.Medium; textFormat: Text.PlainText
                        elide: Text.ElideRight; text: entry.modelData.name
                    }
                    S.Caption {
                        width: parent.width; textFormat: Text.PlainText
                        text: entry.modelData.comment || (entry.modelData.personal ? "Ajout personnel" : "Programme système")
                    }
                }
                Row {
                    id: actions
                    anchors.right: parent.right; anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter; spacing: 13
                    S.Button {
                        text: "Retirer"; visible: entry.modelData.personal
                        onClicked: { confirmation.entry = entry.modelData; confirmation.open() }
                    }
                    C.Switch {
                        anchors.verticalCenter: parent.verticalCenter
                        Accessible.name: entry.modelData.name
                        checked: entry.modelData.active
                        onToggled: view.finish(appSettings.enable(entry.modelData.id, checked))
                    }
                }
            }
        }
    }
    S.Caption { visible: view.startup && !view.rows.length; text: "Aucune application au démarrage" }
    C.Dialog {
        id: picker
        property var options: []
        parent: T.Overlay.overlay
        title: "Ajouter au démarrage"; modal: true; focus: true; width: 464
        onOpened: { filterField.text = ""; filterField.focusAndSelect() }
        contentItem: Column {
            spacing: 12
            S.TextField {
                id: filterField
                width: parent.width; placeholder: "Rechercher une application"
                onTextChanged: list.currentIndex = 0
                input.Keys.onDownPressed: list.incrementCurrentIndex()
                input.Keys.onUpPressed: list.decrementCurrentIndex()
            }
            ListView {
                id: list
                width: parent.width; height: Math.min(320,(picker.parent?.height || 540) - 235)
                clip: true; boundsBehavior: Flickable.StopAtBounds
                readonly property string query: filterField.text.trim().toLowerCase()
                model: picker.options.filter(a => a.name.toLowerCase().includes(query))
                C.ScrollBar.vertical: C.ScrollBar {}
                delegate: C.ItemDelegate {
                    required property var modelData
                    required property int index
                    width: list.width - 12; text: modelData.name
                    highlighted: ListView.isCurrentItem
                    onClicked: list.currentIndex = index
                }
                S.Label { anchors.centerIn: parent; visible: !list.count; text: "Aucune application trouvée" }
            }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: picker.reject() }
                S.Button {
                    text: "Ajouter"; primary: true; enabled: list.currentIndex >= 0 && list.currentIndex < list.count
                    onClicked: {
                        view.finish(appSettings.add(list.model[list.currentIndex].id))
                        picker.accept()
                    }
                }
            }
        }
    }
    C.Dialog {
        id: confirmation
        property var entry: ({})
        parent: T.Overlay.overlay
        width: 445; title: "Retirer du démarrage ?"; modal: true; focus: true
        onAccepted: view.finish(appSettings.remove(entry.id))
        contentItem: Column {
            spacing: 16
            S.Label {
                width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
                text: (confirmation.entry.name || "") + " restera installée."
            }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: confirmation.reject() }
                S.Button { text: "Retirer"; onClicked: confirmation.accept() }
            }
        }
    }
}
