// Écran de connexion de Sora (greetd). Paysage sur chaque écran, carte de
// connexion sur l'écran principal. Même langage que l'écran de verrouillage.
import QtQuick

Item {
    id: root
    readonly property color text: "#e7eaef"
    readonly property color textSecondary: "#8e98a6"
    readonly property color accent: "#609bc5"
    readonly property color warm: "#ffcdaf"
    property int current: 0
    property string notice: ""
    property bool opening: false
    readonly property var keypad: ({
        [Qt.Key_Insert]: "0", [Qt.Key_End]: "1", [Qt.Key_Down]: "2", [Qt.Key_PageDown]: "3",
        [Qt.Key_Left]: "4", [Qt.Key_Clear]: "5", [Qt.Key_Right]: "6", [Qt.Key_Home]: "7",
        [Qt.Key_Up]: "8", [Qt.Key_PageUp]: "9", [Qt.Key_Delete]: "."
    })
    readonly property var user: greetd.users.length ? greetd.users[current] : null

    Repeater {
        model: greetd.screens
        Item {
            x: modelData.x; y: modelData.y; width: modelData.width; height: modelData.height
            Landscape { anchors.fill: parent }
            Rectangle { anchors.fill: parent; color: "#730d1624" }
        }
    }

    Item {
        id: screen
        x: greetd.main.x; y: greetd.main.y; width: greetd.main.width; height: greetd.main.height
        opacity: root.opening ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: 250 } }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.16
            spacing: 4
            Text {
                id: clock
                anchors.horizontalCenter: parent.horizontalCenter
                color: root.text; font.family: "Inter"; font.pixelSize: 72; font.weight: Font.Light
            }
            Text {
                id: day
                anchors.horizontalCenter: parent.horizontalCenter
                color: root.textSecondary; font.family: "Inter"; font.pixelSize: 18
            }
            Timer {
                interval: 1000; running: true; repeat: true; triggeredOnStart: true
                onTriggered: {
                    const now = new Date()
                    clock.text = now.toLocaleTimeString(Qt.locale("fr_FR"), "HH:mm")
                    const d = now.toLocaleDateString(Qt.locale("fr_FR"), "dddd d MMMM")
                    day.text = d.charAt(0).toUpperCase() + d.slice(1)
                }
            }
        }

        Rectangle {
            id: card
            width: 360; height: content.implicitHeight + 48
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.46
            radius: 16
            color: "#d92a2f37"
            border.color: "#2effffff"

            Column {
                id: content
                anchors.centerIn: parent
                width: parent.width - 48
                spacing: 14

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 72; height: 72; radius: 36
                    color: "#33609bc5"
                    border.color: "#66609bc5"
                    Text {
                        anchors.centerIn: parent
                        color: root.text; font.family: "Inter"; font.pixelSize: 30; font.weight: Font.Medium
                        text: root.user ? root.user.realName.charAt(0).toUpperCase() : "?"
                    }
                }
                // Plusieurs comptes : flèches pour passer de l'un à l'autre.
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 10
                    Text {
                        visible: greetd.users.length > 1
                        anchors.verticalCenter: parent.verticalCenter
                        color: previous.containsMouse ? root.text : root.textSecondary
                        font.family: "Inter"; font.pixelSize: 18; text: "‹"
                        MouseArea { id: previous; anchors.fill: parent; anchors.margins: -8; hoverEnabled: true
                            onClicked: root.pick(-1) }
                    }
                    Text {
                        id: name
                        color: root.text; font.family: "Inter"; font.pixelSize: 18; font.weight: Font.DemiBold
                        text: root.user ? root.user.realName : ""
                        visible: !!root.user
                    }
                    Text {
                        visible: greetd.users.length > 1
                        anchors.verticalCenter: parent.verticalCenter
                        color: next.containsMouse ? root.text : root.textSecondary
                        font.family: "Inter"; font.pixelSize: 18; text: "›"
                        MouseArea { id: next; anchors.fill: parent; anchors.margins: -8; hoverEnabled: true
                            onClicked: root.pick(1) }
                    }
                }
                // Aucun compte trouvé : saisie de l'identifiant.
                Field {
                    id: login
                    visible: !root.user
                    hint: "Identifiant"
                    secret: false
                    onAccepted: password.forceActiveFocus()
                }
                Field {
                    id: password
                    hint: "Mot de passe"
                    secret: true
                    focus: true
                    onAccepted: root.submit()
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    color: root.warm; font.family: "Inter"; font.pixelSize: 13
                    visible: text.length > 0
                    text: root.notice
                }
                Rectangle {
                    width: parent.width; height: 40; radius: 8
                    color: go.containsMouse ? "#6fa8d0" : root.accent
                    opacity: greetd.busy ? 0.6 : 1
                    Text {
                        anchors.centerIn: parent
                        color: "#0d1624"; font.family: "Inter"; font.pixelSize: 14; font.weight: Font.DemiBold
                        text: root.opening ? "Ouverture de la session…" : greetd.busy ? "Vérification…" : "Se connecter"
                    }
                    MouseArea { id: go; anchors.fill: parent; hoverEnabled: true; onClicked: root.submit() }
                }
            }
        }

        Row {
            anchors.right: parent.right; anchors.bottom: parent.bottom
            anchors.margins: 28
            spacing: 8
            Action { label: "Redémarrer"; onClicked: greetd.power("reboot") }
            Action { label: "Éteindre"; onClicked: greetd.power("poweroff") }
        }
    }

    component Field: Rectangle {
        id: field
        property alias text: input.text
        property string hint
        property bool secret
        signal accepted()
        function forceActiveFocus() { input.forceActiveFocus() }
        width: parent.width; height: 42; radius: 8
        color: "#1f232a"
        border.color: input.activeFocus ? root.accent : "#2effffff"
        opacity: greetd.busy ? 0.6 : 1
        onFocusChanged: if (focus) input.forceActiveFocus()
        TextInput {
            id: input
            anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
            verticalAlignment: TextInput.AlignVCenter
            color: root.text; font.family: "Inter"; font.pixelSize: 15
            echoMode: field.secret ? TextInput.Password : TextInput.Normal
            passwordCharacter: "•"
            enabled: !greetd.busy
            focus: field.focus
            Keys.onReturnPressed: field.accepted()
            Keys.onEnterPressed: field.accepted()
            Keys.onEscapePressed: text = ""
            // Pavé numérique toujours en chiffres : cage ne sait pas allumer Verr. Num.
            Keys.onPressed: event => {
                if (!(event.modifiers & Qt.KeypadModifier) || event.text.length) return
                const digit = root.keypad[event.key]
                if (digit === undefined) return
                input.insert(input.cursorPosition, digit)
                event.accepted = true
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: !input.text.length
                color: root.textSecondary; font: input.font
                text: field.hint
            }
        }
    }

    component Action: Rectangle {
        id: action
        property string label
        signal clicked()
        width: caption.implicitWidth + 28; height: 34; radius: 9
        color: area.containsMouse ? "#24ffffff" : "#14ffffff"
        Text { id: caption; anchors.centerIn: parent; text: action.label
            color: root.text; font.family: "Inter"; font.pixelSize: 13 }
        MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; onClicked: action.clicked() }
    }

    function pick(step) {
        current = (current + step + greetd.users.length) % greetd.users.length
        notice = ""
        password.text = ""
        password.forceActiveFocus()
    }
    function submit() {
        if (greetd.busy || opening) return
        const name = user ? user.name : login.text.trim()
        if (!name.length) { login.forceActiveFocus(); return }
        notice = ""
        greetd.login(name, password.text)
    }
    Connections {
        target: greetd
        function onFailed(message) {
            root.notice = message
            password.text = ""
            password.forceActiveFocus()
        }
        function onStarting() { root.opening = true }
    }
    // Fondu au noir avant l'ouverture : la console, noircie par le lanceur, prend le relais sans texte visible.
    Rectangle {
        anchors.fill: parent
        color: "black"
        opacity: root.opening ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 300 } }
    }
    Component.onCompleted: (user ? password : login).forceActiveFocus()
}
