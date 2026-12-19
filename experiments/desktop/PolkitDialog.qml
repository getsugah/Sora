import QtQuick
import Sora.UI as S

// Demande d'autorisation administrateur (agent polkit du shell, polkitagent.cpp).
// Surface au-dessus de tout, voile sur l'écran ; Entrée valide, Échap annule.
// Le choix du compte n'apparaît que s'il y a plusieurs comptes administrateurs.
Item {
    id: root
    readonly property bool several: polkit.users.length > 1
    readonly property var current: polkit.users[polkit.user] || ({})
    property bool showDetails: false
    property bool choosing: false

    // Un seul signal (changed) pour tout l'état de l'agent.
    property bool wasOpen: false
    Connections {
        target: polkit
        function onChanged() {
            if (polkit.open && !root.wasOpen) root.reset()
            if (!polkit.open) field.text = ""
            root.wasOpen = polkit.open
        }
        function onFailed() {
            field.text = ""
            shake.restart()
            field.input.forceActiveFocus()
        }
    }
    // Le champ ne reçoit le clavier qu'une fois la surface active (montrée après la demande).
    Connections {
        target: root.Window.window
        function onActiveChanged() { if (root.Window.window.active && polkit.open) field.input.forceActiveFocus() }
    }
    function reset() {
        field.text = ""
        showDetails = false
        choosing = false
        appear.restart()
        field.input.forceActiveFocus()
    }
    function submit() {
        if (field.text.length && !polkit.busy) polkit.respond(field.text)
    }

    Rectangle { anchors.fill: parent; color: "#000000"; opacity: 0.55 * card.opacity }  // fixe : voile plein écran, identique en clair et en sombre
    MouseArea { anchors.fill: parent }   // le bureau reste inaccessible tant que la demande est ouverte

    Rectangle {
        id: card
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -20
        width: 420
        height: body.implicitHeight + 52
        radius: 16
        color: S.Theme.window
        border.color: S.Theme.border
        S.Shadow { anchors.fill: parent; radius: 16; depth: 24 }
        NumberAnimation on opacity { id: appear; from: 0; to: 1; duration: S.Theme.durationNormal; easing.type: Easing.OutCubic }
        Keys.onEscapePressed: polkit.cancel()

        Column {
            id: body
            x: 24; y: 28; width: parent.width - 48

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 52; height: 52; radius: 26
                color: Qt.rgba(0.376, 0.608, 0.773, 0.16)
                Canvas {
                    anchors.centerIn: parent; width: 24; height: 24
                    onPaint: {
                        const c = getContext("2d"); c.reset()
                        c.strokeStyle = S.Theme.link; c.fillStyle = S.Theme.link; c.lineWidth = 2; c.lineCap = "round"
                        c.beginPath(); c.moveTo(7, 11); c.lineTo(7, 8); c.arc(12, 8, 5, Math.PI, 0); c.lineTo(17, 11); c.stroke()
                        c.beginPath(); c.roundedRect(4.5, 11, 15, 10.5, 2.5, 2.5); c.fill()
                        c.fillStyle = S.Theme.window
                        c.beginPath(); c.arc(12, 15.6, 1.6, 0, 2 * Math.PI); c.fill(); c.fillRect(11.3, 16, 1.4, 3)
                    }
                }
            }
            Item { width: 1; height: 16 }
            S.Label {
                width: parent.width; horizontalAlignment: Text.AlignHCenter
                text: "Authentification requise"
                font.pixelSize: S.Theme.fontPage; font.weight: Font.DemiBold
            }
            Item { width: 1; height: 8 }
            S.Label {
                width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                color: S.Theme.textSecondary; lineHeight: 1.2
                text: polkit.message
            }
            Item { width: 1; height: 12; visible: !!polkit.appName }
            Row {
                visible: !!polkit.appName
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 6
                Image {
                    width: 18; height: 18; sourceSize: Qt.size(36, 36)
                    anchors.verticalCenter: parent.verticalCenter
                    source: polkit.appIcon ? "image://apps/" + encodeURIComponent(polkit.appIcon) : ""
                    visible: !!polkit.appIcon
                }
                S.Label { text: polkit.appName; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall; anchors.verticalCenter: parent.verticalCenter }
            }
            Item { width: 1; height: 22 }

            // Compte : seulement s'il y a plusieurs administrateurs.
            Rectangle {
                visible: root.several
                width: parent.width; height: 44; radius: S.Theme.radiusControl
                color: accountTap.pressed || root.choosing ? S.Theme.hover : S.Theme.control
                Row {
                    x: 10; anchors.verticalCenter: parent.verticalCenter; spacing: 10
                    Avatar { person: root.current }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        S.Label { text: root.current.name || ""; font.weight: Font.Medium }
                        S.Label { text: root.current.login || ""; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                    }
                }
                S.Glyph {
                    kind: root.choosing ? "up" : "fwd"; rotation: root.choosing ? 0 : 90
                    width: 16; height: 16; ink: S.Theme.textSecondary
                    anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
                }
                TapHandler { id: accountTap; enabled: !polkit.busy; onTapped: root.choosing = !root.choosing }
            }
            Item { width: 1; height: 10; visible: root.several }
            Rectangle {
                visible: root.several && root.choosing
                width: parent.width; height: accounts.implicitHeight + 8; radius: S.Theme.radiusControl
                color: S.Theme.menu; border.color: S.Theme.menuBorder
                Column {
                    id: accounts
                    x: 4; y: 4; width: parent.width - 8
                    Repeater {
                        model: polkit.users
                        Rectangle {
                            required property var modelData
                            required property int index
                            width: accounts.width; height: 44; radius: 6
                            color: index === polkit.user ? S.Theme.selection : rowHover.hovered ? S.Theme.hover : "transparent"
                            Row {
                                x: 8; anchors.verticalCenter: parent.verticalCenter; spacing: 10
                                Avatar { person: modelData }
                                Column {
                                    anchors.verticalCenter: parent.verticalCenter
                                    S.Label { text: modelData.name; font.weight: Font.Medium }
                                    S.Label { text: modelData.login; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                                }
                            }
                            HoverHandler { id: rowHover }
                            TapHandler { onTapped: { polkit.selectUser(index); root.choosing = false; field.text = ""; field.input.forceActiveFocus() } }
                        }
                    }
                }
            }
            Item { width: 1; height: 10; visible: root.several && root.choosing }

            Item {
                width: parent.width; height: 40
                S.TextField {
                    id: field
                    width: parent.width; height: 40
                    echoMode: TextInput.Password
                    placeholder: root.several ? "Mot de passe" : "Mot de passe de " + (root.current.name || "")
                    enabled: !polkit.busy
                    opacity: polkit.busy ? 0.6 : 1
                    border.color: polkit.error ? S.Theme.danger : input.activeFocus ? S.Theme.accent : S.Theme.border
                    border.width: polkit.error ? 1.5 : 1
                    onAccepted: root.submit()
                    input.Keys.onEscapePressed: polkit.cancel()
                    SequentialAnimation on x {
                        id: shake
                        running: false
                        NumberAnimation { to: 8; duration: 50 }
                        NumberAnimation { to: -8; duration: 70 }
                        NumberAnimation { to: 5; duration: 60 }
                        NumberAnimation { to: -3; duration: 50 }
                        NumberAnimation { to: 0; duration: 40 }
                    }
                }
            }
            Item { width: 1; height: 8 }
            S.Label {
                width: parent.width; height: 18
                text: polkit.error
                color: S.Theme.danger
                font.pixelSize: S.Theme.fontSmall
                elide: Text.ElideRight
            }
            Item { width: 1; height: 10 }

            Rectangle {
                visible: root.showDetails
                width: parent.width; height: detailsCol.implicitHeight + 20; radius: S.Theme.radiusControl
                color: S.Theme.field
                Column {
                    id: detailsCol
                    x: 12; y: 10; width: parent.width - 24; spacing: 6
                    Repeater {
                        model: polkit.details
                        Row {
                            required property var modelData
                            spacing: 10
                            S.Label { width: 92; text: modelData[0]; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                            S.Label { width: detailsCol.width - 102; text: modelData[1]; font.pixelSize: S.Theme.fontSmall; wrapMode: Text.WrapAtWordBoundaryOrAnywhere }
                        }
                    }
                }
            }
            Item { width: 1; height: 14; visible: root.showDetails }

            Item {
                width: parent.width; height: 34
                Row {
                    anchors.verticalCenter: parent.verticalCenter; spacing: 4
                    S.Glyph { kind: "fwd"; width: 14; height: 14; rotation: root.showDetails ? 90 : 0; ink: S.Theme.textSecondary; anchors.verticalCenter: parent.verticalCenter }
                    S.Label { text: "Détails"; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                    TapHandler { onTapped: root.showDetails = !root.showDetails }
                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                }
                Row {
                    anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; spacing: 8
                    S.Button { text: "Annuler"; implicitHeight: 34; onClicked: polkit.cancel() }
                    S.Button {
                        text: polkit.busy ? "Vérification…" : "Autoriser"
                        primary: true; implicitHeight: 34
                        enabled: !polkit.busy && field.text.length > 0
                        onClicked: root.submit()
                    }
                }
            }
        }
    }

    component Avatar: Rectangle {
        property var person: ({})
        width: 28; height: 28; radius: 14
        color: S.Theme.series[(person.uid || 0) % S.Theme.series.length]
        S.Label { anchors.centerIn: parent; text: (person.name || "?").charAt(0).toUpperCase(); color: S.Theme.tintText; font.weight: Font.DemiBold }
    }
}
