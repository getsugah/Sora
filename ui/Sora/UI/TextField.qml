// Champ de saisie sur une ligne (texte ou mot de passe).
import QtQuick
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
    }
    Label {
        x: 10; anchors.verticalCenter: parent.verticalCenter
        visible: !input.text && !input.preeditText
        text: root.placeholder; color: Theme.textDisabled
    }
}
