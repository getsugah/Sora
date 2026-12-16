// Écran de verrouillage de Sora, chargé par kscreenlocker_greet (verrou de KWin).
// Le dialogue d'authentification suit l'écran de secours de kscreenlocker :
// startAuthenticating(), réponse au mot de passe demandé, Qt.quit() une fois déverrouillé.
// Aucune dépendance à Plasma : QtQuick seul.
import QtQuick

Item {
    id: root
    // Propriétés écrites par le verrou.
    property bool locked: true
    property bool viewVisible: false
    property bool suspendToRamSupported: false
    property bool suspendToDiskSupported: false
    property string notification: ""

    readonly property color text: "#e7eaef"
    readonly property color textSecondary: "#8e98a6"
    readonly property color accent: "#609bc5"

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#0d1624" }
            GradientStop { position: 0.6; color: "#1b2a3f" }
            GradientStop { position: 1.0; color: "#2c3a4f" }
        }
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * 0.18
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
                const now = new Date();
                clock.text = now.toLocaleTimeString(Qt.locale("fr_FR"), "HH:mm");
                const d = now.toLocaleDateString(Qt.locale("fr_FR"), "dddd d MMMM");
                day.text = d.charAt(0).toUpperCase() + d.slice(1);
            }
        }
    }

    Rectangle {
        id: card
        width: 340; height: content.implicitHeight + 40
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * 0.52
        radius: 16
        color: "#d92a2f37"
        border.color: "#2effffff"

        Column {
            id: content
            anchors.centerIn: parent
            width: parent.width - 40
            spacing: 14
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                color: root.text; font.family: "Inter"; font.pixelSize: 16; font.weight: Font.DemiBold
                elide: Text.ElideRight
                text: kscreenlocker_userName.length ? kscreenlocker_userName : "Session verrouillée"
            }
            Rectangle {
                width: parent.width; height: 40; radius: 8
                color: "#1f232a"
                border.color: password.activeFocus ? root.accent : "#2effffff"
                opacity: authenticator.busy ? 0.6 : 1
                TextInput {
                    id: password
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                    verticalAlignment: TextInput.AlignVCenter
                    color: root.text; font.family: "Inter"; font.pixelSize: 15
                    echoMode: TextInput.Password; passwordCharacter: "•"
                    enabled: !authenticator.busy
                    focus: true
                    Keys.onReturnPressed: root.unlock()
                    Keys.onEnterPressed: root.unlock()
                    Keys.onEscapePressed: text = ""
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: !password.text.length
                        color: root.textSecondary; font: password.font
                        text: "Mot de passe"
                    }
                }
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                color: "#ffcdaf"; font.family: "Inter"; font.pixelSize: 13
                visible: text.length > 0
                text: root.notification
            }
            Rectangle {
                width: parent.width; height: 38; radius: 8
                color: unlockArea.containsMouse ? "#6fa8d0" : root.accent
                opacity: authenticator.graceLocked || authenticator.busy ? 0.5 : 1
                Text {
                    anchors.centerIn: parent
                    color: "#0d1624"; font.family: "Inter"; font.pixelSize: 14; font.weight: Font.DemiBold
                    text: authenticator.busy ? "Vérification…" : "Déverrouiller"
                }
                MouseArea {
                    id: unlockArea
                    anchors.fill: parent; hoverEnabled: true
                    onClicked: root.unlock()
                }
            }
        }
    }

    function unlock() {
        if (authenticator.busy || authenticator.graceLocked) return;
        notification = "";
        authenticator.startAuthenticating();
    }

    Connections {
        target: authenticator
        function onFailed() {
            root.notification = "Mot de passe incorrect.";
            password.selectAll();
            password.forceActiveFocus();
        }
        function onBusyChanged() {
            if (!authenticator.busy) password.forceActiveFocus();
        }
        function onInfoMessageChanged() {
            if (authenticator.infoMessage) root.notification = authenticator.infoMessage;
        }
        function onErrorMessageChanged() {
            if (authenticator.errorMessage) root.notification = authenticator.errorMessage;
        }
        function onPromptForSecretChanged() {
            authenticator.respond(password.text);
        }
        function onSucceeded() {
            Qt.quit();
        }
    }

    Component.onCompleted: password.forceActiveFocus()
}
