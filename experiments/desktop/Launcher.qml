import QtQuick
import QtQuick.Controls.Basic as C

Rectangle {
    id: root
    width: Math.min(780, Screen.width - 30)
    height: Math.min(512, Screen.height - 170)
    color: "#162538"; radius: 20; border.color: "#55728e"
    component Label: Text {
        textFormat: Text.PlainText
        font.family: "Inter"; font.pixelSize: 14; color: "#edf5ff"
    }
    component Action: C.Button {
        property bool marked: false
        height: 32
        Accessible.name: text
        contentItem: Label {
            text: parent.text; font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 8
            color: parent.hovered ? "#406487" : parent.marked ? "#26555b" : "#30465f"
            border.color: parent.visualFocus ? "#afdcff" : "transparent"
        }
    }
    Shortcut { sequence: "Escape"; enabled: apps.opened; onActivated: apps.close() }
    Connections {
        target: apps
        function onOpenedChanged() {
            if (apps.opened) {
                field.text = ""
                grid.positionViewAtBeginning()
                field.forceActiveFocus()
            }
        }
        function onResultsChanged() {
            if (field.text !== apps.query) field.text = apps.query
            grid.positionViewAtBeginning()
        }
    }
    Label { x: 24; y: 20; text: "Applications"; font.pixelSize: 21; font.bold: true }
    Action { anchors.right: parent.right; anchors.rightMargin: 22; y: 16; width: 84; text: "Fermer"; onClicked: apps.close() }
    C.TextField {
        id: field
        x: 22; y: 62; width: parent.width - 44; height: 40
        leftPadding: 14; font.pixelSize: 15; color: "#edf5ff"
        placeholderText: "Rechercher une application…"
        placeholderTextColor: "#a9c1da"
        Accessible.name: "Rechercher une application"
        background: Rectangle {
            radius: 10; color: "#101e30"; border.color: field.activeFocus ? "#82bfe9" : "#45627e"
        }
        onTextChanged: apps.search(text)
        onAccepted: if (grid.count) apps.start(apps.results[0].id)
        KeyNavigation.down: grid
    }
    GridView {
        id: grid
        x: 18; y: 117; width: parent.width - 36; height: parent.height - y - 45
        cellWidth: width / Math.max(1, Math.floor(width / 176))
        cellHeight: 116
        clip: true; model: apps.results
        C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
        Keys.onReturnPressed: if (currentItem) apps.start(currentItem.modelData.id)
        Keys.onSpacePressed: if (currentItem) apps.pin(currentItem.modelData.id)
        delegate: Item {
            id: tile
            required property var modelData
            width: grid.cellWidth; height: grid.cellHeight
            readonly property bool pinned: apps.pinned.some(app => app.id === modelData.id)
            Rectangle {
                anchors.fill: parent; anchors.margins: 4; radius: 12
                color: open.hovered ? "#2e4661" : "#203248"
                border.color: grid.activeFocus && tile.GridView.isCurrentItem ? "#aad9fc" : "transparent"
            }
            C.AbstractButton {
                id: open
                x: 5; y: 5; width: parent.width - 10; height: 69
                Accessible.name: "Ouvrir " + tile.modelData.name
                background: Rectangle { radius: 9; color: "transparent"; border.color: open.visualFocus ? "#aad9fc" : "transparent" }
                contentItem: Item {
                    Image {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 38; height: 38; y: 3
                        sourceSize: Qt.size(48,48); source: tile.modelData.icon
                        fillMode: Image.PreserveAspectFit
                    }
                    Label {
                        y: 44; width: parent.width; text: tile.modelData.name
                        elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 13
                    }
                }
                onClicked: apps.start(tile.modelData.id)
            }
            Action {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 77; height: 28; width: 138
                text: tile.pinned ? "Retirer du dock" : "Épingler au dock"
                Accessible.name: text + " · " + tile.modelData.name
                marked: tile.pinned
                onClicked: apps.pin(tile.modelData.id)
            }
        }
    }
    Label {
        visible: !grid.count; anchors.centerIn: parent
        text: "Aucune application trouvée. Essayez un autre nom."
    }
    Label {
        x: 24; y: parent.height - 33; font.pixelSize: 13
        color: apps.error ? "#ffc2b8" : "#aec8e1"
        text: apps.error || "Cliquez sur une icône pour ouvrir l’application. Épinglez-la pour la retrouver dans le dock."
    }
}
