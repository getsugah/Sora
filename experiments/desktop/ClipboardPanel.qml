import QtQuick
import QtQuick.Controls.Basic as C
import Sora.UI as S

// Historique du presse-papiers (Super+V) : saisir pour filtrer, flèches, Entrée remet
// l'élément dans le presse-papiers (Ctrl+V le colle), Suppr l'efface, Échap ferme.
// Épinglés en tête, conservés d'une session à l'autre ; le reste n'est gardé qu'en mémoire.
Rectangle {
    id: root
    width: Math.min(460, Screen.width - 32)
    height: Math.min(540, Screen.height - 220)  // entre la barre du haut et le dock
    radius: 18; color: S.Theme.menu; border.color: S.Theme.menuBorder
    readonly property var rows: {
        const term = field.text.trim().toLowerCase()
        return term ? clipboard.entries.filter(e => e.kind !== "image" && e.text.toLowerCase().includes(term)) : clipboard.entries
    }
    component Label: Text {
        textFormat: Text.PlainText; elide: Text.ElideRight
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.text
    }
    component Action: C.Button {
        id: key
        height: 30
        property string glyph: ""
        palette.buttonText: S.Theme.text
        icon.source: glyph ? "symbols/" + glyph + ".png" : ""
        icon.width: 15; icon.height: 15; icon.color: palette.buttonText
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
        focusPolicy: Qt.NoFocus
        Accessible.name: text
        background: Rectangle { radius: 8; color: key.hovered ? S.Theme.hover : S.Theme.control }
    }
    Connections {
        target: clipboard
        function onOpenChanged() {
            if (!clipboard.open) return
            field.text = ""
            list.currentIndex = 0
            list.positionViewAtBeginning()
            field.forceActiveFocus()
        }
    }
    Shortcut { sequence: "Escape"; enabled: clipboard.open; onActivated: clipboard.close() }

    Row {
        x: 16; y: 14; width: parent.width - 32; height: 30; spacing: 6
        Label {
            width: parent.width - pause.width - erase.width - 12
            anchors.verticalCenter: parent.verticalCenter
            text: "Presse-papiers"; font.pixelSize: 17; font.weight: Font.DemiBold
        }
        Action {
            id: pause
            text: clipboard.paused ? "Reprendre" : "Pause"
            Accessible.description: "Arrêter ou reprendre l'enregistrement de ce qui est copié"
            onClicked: clipboard.setPaused(!clipboard.paused)
        }
        Action { id: erase; text: "Tout effacer"; glyph: "user-trash-symbolic"; onClicked: clipboard.clear() }
    }
    C.TextField {
        id: field
        x: 16; y: 54; width: parent.width - 32; height: 38
        leftPadding: 12; font.family: S.Theme.font; font.pixelSize: 14; color: S.Theme.text
        placeholderText: "Rechercher"
        placeholderTextColor: S.Theme.textSecondary
        Accessible.name: "Rechercher dans le presse-papiers"
        background: Rectangle { radius: 10; color: S.Theme.field; border.color: field.activeFocus ? S.Theme.accent : S.Theme.border }
        onTextChanged: list.currentIndex = 0
        Keys.onDownPressed: list.incrementCurrentIndex()
        Keys.onUpPressed: list.decrementCurrentIndex()
        Keys.onReturnPressed: if (list.currentItem) clipboard.copy(list.currentItem.modelData.id)
        Keys.onEnterPressed: if (list.currentItem) clipboard.copy(list.currentItem.modelData.id)
        Keys.onDeletePressed: (event) => {
            if (field.text === "" && list.currentItem) clipboard.remove(list.currentItem.modelData.id)
            else event.accepted = false
        }
    }
    Label {
        visible: clipboard.paused
        x: 16; y: 100; width: parent.width - 32; height: 22
        text: "Enregistrement en pause"; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall
    }
    Label {
        visible: root.rows.length === 0
        anchors.centerIn: list
        text: field.text ? "Aucun résultat" : clipboard.available ? "Aucun élément copié" : "Presse-papiers indisponible"
        color: S.Theme.textSecondary
    }
    ListView {
        id: list
        x: 10; y: clipboard.paused ? 126 : 102; width: parent.width - 20; height: parent.height - y - 10
        clip: true; spacing: 4
        model: root.rows
        highlightMoveDuration: 0
        C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
        delegate: Rectangle {
            id: row
            required property var modelData
            required property int index
            readonly property bool current: ListView.isCurrentItem
            width: list.width - 6
            height: modelData.kind === "image" ? 96 : Math.min(74, content.implicitHeight + 20)
            radius: 10
            color: current ? S.Theme.selection : pick.hovered ? S.Theme.hover : "transparent"
            Accessible.role: Accessible.ListItem
            Accessible.name: modelData.text
            HoverHandler { id: pick; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: clipboard.copy(row.modelData.id) }
            Image {
                visible: row.modelData.kind === "image"
                x: 10; y: 8; height: parent.height - 16; width: parent.width - 110
                fillMode: Image.PreserveAspectFit; horizontalAlignment: Image.AlignLeft
                source: row.modelData.image || ""
                cache: false
            }
            Column {
                id: content
                visible: row.modelData.kind !== "image"
                x: 12; y: 10; width: parent.width - 110
                Label {
                    width: parent.width; maximumLineCount: 2; wrapMode: Text.Wrap
                    text: row.modelData.kind === "files" ? row.modelData.text.split("\n").map(p => p.split("/").pop()).join(", ") : row.modelData.text
                    color: row.current ? S.Theme.selectionText : S.Theme.text
                }
                Label {
                    visible: row.modelData.kind === "files"
                    width: parent.width; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
                    text: { const n = row.modelData.text.split("\n").length; return n > 1 ? n + " fichiers" : "Fichier" }
                }
            }
            Label {
                anchors.right: tools.left; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter
                text: row.modelData.time; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
            }
            Row {
                id: tools
                anchors.right: parent.right; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                Action {
                    width: 30; glyph: "bookmark-new-symbolic"
                    text: ""; Accessible.name: row.modelData.pinned ? "Désépingler" : "Épingler"
                    icon.color: row.modelData.pinned ? S.Theme.accent : S.Theme.textSecondary
                    opacity: row.modelData.pinned || pick.hovered || hovered || row.current ? 1 : 0
                    onClicked: clipboard.pin(row.modelData.id)
                }
                Action {
                    width: 30; glyph: "window-close-symbolic"
                    text: ""; Accessible.name: "Effacer"
                    icon.color: S.Theme.textSecondary
                    opacity: pick.hovered || hovered || row.current ? 1 : 0
                    onClicked: clipboard.remove(row.modelData.id)
                }
            }
        }
    }
}
