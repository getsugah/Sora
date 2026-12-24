// Champ de saisie sur une ligne (texte ou mot de passe).
import QtQuick
import QtQuick.Window
import Sora.UI

Rectangle {
    id: root
    property alias text: input.text
    property alias echoMode: input.echoMode
    property alias input: input
    property string placeholder
    signal accepted()
    implicitWidth: 240; implicitHeight: 32
    radius: Theme.radiusControl
    color: Theme.field
    border.color: input.activeFocus ? Theme.accent : Theme.border
    Accessible.role: Accessible.EditableText
    Accessible.name: placeholder
    function focusAndSelect() { input.forceActiveFocus(); input.selectAll() }
    TextInput {
        id: input
        anchors.fill: parent
        leftPadding: 10; rightPadding: 10
        verticalAlignment: TextInput.AlignVCenter
        clip: true
        color: Theme.text
        selectionColor: Theme.selection
        selectedTextColor: Theme.text
        font.family: Theme.font; font.pixelSize: Theme.fontBody
        passwordCharacter: "•"
        onAccepted: root.accepted()
        // Clic droit : couper, copier, coller, tout sélectionner.
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: (point) => menu.show(point.position.x, point.position.y)
        }
    }
    // Menu posé au-dessus de toute la fenêtre (rien ne le rogne) ; un clic ailleurs le ferme.
    Item {
        id: menu
        visible: false
        readonly property bool secret: input.echoMode !== TextInput.Normal
        readonly property bool selected: input.selectedText !== ""
        readonly property var rows: [
            { label: "Couper", shown: selected && !secret && !input.readOnly, act: () => input.cut() },
            { label: "Copier", shown: selected && !secret, act: () => input.copy() },
            { label: "Coller", shown: input.canPaste && !input.readOnly, act: () => input.paste() },
            { label: "Tout sélectionner", shown: input.text !== "", act: () => input.selectAll() }
        ].filter(r => r.shown)
        function show(px, py) {
            const win = root.Window.window
            if (!win || !rows.length) return
            input.forceActiveFocus()
            parent = win.contentItem
            const p = input.mapToItem(parent, px, py)
            card.x = Math.min(p.x, parent.width - card.width - 4)
            card.y = p.y + card.height > parent.height ? p.y - card.height : p.y
            visible = true
        }
        anchors.fill: parent
        z: 1000
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onPressed: menu.visible = false
        }
        Rectangle {
            id: card
            width: 190; height: list.implicitHeight + 12
            radius: Theme.radiusCard; color: Theme.menu; border.color: Theme.menuBorder
            Column {
                id: list
                x: 6; y: 6; spacing: 2
                Repeater {
                    model: menu.visible ? menu.rows : []
                    Rectangle {
                        required property var modelData
                        width: 178; height: 28; radius: Theme.radiusControl
                        color: hover.hovered ? Theme.hover : "transparent"
                        Label { anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter } text: modelData.label }
                        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: { const a = modelData.act; menu.visible = false; a() } }
                    }
                }
            }
        }
        Keys.onEscapePressed: visible = false
    }
    Label {
        x: 10; anchors.verticalCenter: parent.verticalCenter
        visible: !input.text && !input.preeditText
        text: root.placeholder; color: Theme.textDisabled
    }
}
