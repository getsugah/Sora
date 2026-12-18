// Maquette de l'agent polkit de Sora (demande d'autorisation administrateur) — images fixes.
// Rendu : bash design/maquettes/polkit/render.sh
import QtQuick
import Sora.UI as S
import ".."

Item {
    id: root
    width: 1280; height: 800
    property int step: 0   // 0 demande, 1 erreur, 2 détails, 3 comptes, 4 vérification
    property string iconDir

    Landscape { anchors.fill: parent }
    // Voile : tout le bureau passe derrière la demande.
    Rectangle { anchors.fill: parent; color: "#000000"; opacity: 0.55 }

    Rectangle {
        id: card
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -20
        width: 420
        height: body.implicitHeight + 48
        radius: 16
        color: S.Theme.window
        border.color: S.Theme.border
        S.Shadow { anchors.fill: parent; radius: 16; depth: 24 }

        Column {
            id: body
            x: 24; y: 28; width: parent.width - 48
            spacing: 0

            // Cadenas
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 52; height: 52; radius: 26
                color: Qt.rgba(0.376, 0.608, 0.773, 0.16)
                Canvas {
                    anchors.centerIn: parent; width: 24; height: 24
                    onPaint: {
                        const c = getContext("2d"); c.reset()
                        c.strokeStyle = "#8fc1e3"; c.fillStyle = "#8fc1e3"; c.lineWidth = 2; c.lineCap = "round"
                        c.beginPath(); c.moveTo(7, 11); c.lineTo(7, 8); c.arc(12, 8, 5, Math.PI, 0); c.lineTo(17, 11); c.stroke()
                        c.beginPath(); c.roundedRect(4.5, 11, 15, 10.5, 2.5, 2.5); c.fill()
                        c.fillStyle = "#2a2f37"; c.beginPath(); c.arc(12, 15.6, 1.6, 0, 2 * Math.PI); c.fill(); c.fillRect(11.3, 16, 1.4, 3)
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
                text: "Un mot de passe administrateur est nécessaire pour installer des logiciels."
            }
            Item { width: 1; height: 12 }
            // Programme demandeur
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 6
                Image { width: 18; height: 18; sourceSize: Qt.size(36, 36); source: "file://" + root.iconDir + "/org.sora.Tana.png"; anchors.verticalCenter: parent.verticalCenter }
                S.Label { text: "Tana"; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall; anchors.verticalCenter: parent.verticalCenter }
            }
            Item { width: 1; height: 22 }

            // Compte (choix seulement s'il y a plusieurs administrateurs)
            Rectangle {
                id: account
                // Seulement s'il y a plusieurs comptes administrateurs (état 3) : sinon, rien à choisir.
                visible: root.step === 3
                width: parent.width; height: 44; radius: S.Theme.radiusControl
                color: root.step === 3 ? S.Theme.hover : S.Theme.control
                Row {
                    x: 10; anchors.verticalCenter: parent.verticalCenter; spacing: 10
                    Rectangle {
                        width: 28; height: 28; radius: 14; color: "#4f8fb8"
                        S.Label { anchors.centerIn: parent; text: "G"; color: "white"; font.weight: Font.DemiBold }
                    }
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        S.Label { text: "Getsugah"; font.weight: Font.Medium }
                        S.Label { text: "getsugah · administrateur"; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                    }
                }
                S.Glyph { visible: root.step === 3; kind: "up"; width: 16; height: 16; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; ink: S.Theme.textSecondary }
            }

            // Liste des comptes (état 3)
            Rectangle {
                visible: root.step === 3
                width: parent.width; height: 96; radius: S.Theme.radiusControl
                color: S.Theme.menu; border.color: S.Theme.menuBorder
                Column {
                    anchors.fill: parent; anchors.margins: 4
                    Repeater {
                        model: [["G", "Getsugah", "getsugah", "#4f8fb8", true], ["A", "Administrateur", "admin", "#8b6fd0", false]]
                        Rectangle {
                            required property var modelData
                            width: parent.width; height: 44; radius: 6
                            color: modelData[4] ? S.Theme.selection : "transparent"
                            Row {
                                x: 8; anchors.verticalCenter: parent.verticalCenter; spacing: 10
                                Rectangle { width: 26; height: 26; radius: 13; color: modelData[3]
                                    S.Label { anchors.centerIn: parent; text: modelData[0]; color: "white"; font.weight: Font.DemiBold } }
                                Column { anchors.verticalCenter: parent.verticalCenter
                                    S.Label { text: modelData[1]; font.weight: Font.Medium }
                                    S.Label { text: modelData[2]; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall } }
                            }
                        }
                    }
                }
            }
            Item { width: 1; height: 10; visible: root.step === 3 }

            // Mot de passe
            Rectangle {
                width: parent.width; height: 40; radius: S.Theme.radiusControl
                color: S.Theme.field
                border.width: root.step === 1 ? 1.5 : 1
                border.color: root.step === 1 ? S.Theme.danger : root.step === 4 ? S.Theme.border : S.Theme.accent
                opacity: root.step === 4 ? 0.6 : 1
                x: root.step === 1 ? 4 : 0   // secousse figée à mi-course
                S.Label {
                    x: 12; anchors.verticalCenter: parent.verticalCenter
                    text: root.step === 0 ? "Mot de passe de Getsugah" : root.step === 3 ? "Mot de passe" : "••••••••••"
                    color: root.step === 0 || root.step === 3 ? S.Theme.textDisabled : S.Theme.text
                    font.pixelSize: root.step === 0 || root.step === 3 ? S.Theme.fontBody : 15
                }
                Rectangle { visible: root.step === 0 || root.step === 3; x: 11; anchors.verticalCenter: parent.verticalCenter; width: 1.5; height: 18; color: S.Theme.text; opacity: 0 }
            }
            Item { width: 1; height: 8 }
            S.Label {
                width: parent.width; height: 18
                text: root.step === 1 ? "Mot de passe incorrect. Réessayez." : ""
                color: root.step === 1 ? S.Theme.danger : S.Theme.textSecondary
                font.pixelSize: S.Theme.fontSmall
            }
            Item { width: 1; height: 10 }

            // Détails (état 2)
            Rectangle {
                visible: root.step === 2
                width: parent.width; height: detailsCol.implicitHeight + 20; radius: S.Theme.radiusControl
                color: S.Theme.field
                Column {
                    id: detailsCol
                    x: 12; y: 10; width: parent.width - 24; spacing: 6
                    Repeater {
                        model: [["Programme", "/usr/libexec/packagekitd"], ["Demandé par", "Tana (/usr/lib/sora/tana)"],
                                ["Action", "org.freedesktop.packagekit. package-install"], ["Fournie par", "PackageKit"]]
                        Row {
                            required property var modelData
                            spacing: 10
                            S.Label { width: 92; text: modelData[0]; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                            S.Label { width: detailsCol.width - 102; text: modelData[1]; font.pixelSize: S.Theme.fontSmall; wrapMode: Text.WrapAtWordBoundaryOrAnywhere }
                        }
                    }
                }
            }
            Item { width: 1; height: 14; visible: root.step === 2 }

            // Pied : détails à gauche, boutons à droite
            Item {
                width: parent.width; height: 34
                Row {
                    anchors.verticalCenter: parent.verticalCenter; spacing: 4
                    S.Glyph { kind: "fwd"; width: 14; height: 14; rotation: root.step === 2 ? 90 : 0; ink: S.Theme.textSecondary; anchors.verticalCenter: parent.verticalCenter }
                    S.Label { text: "Détails"; color: S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                }
                Row {
                    anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; spacing: 8
                    S.Button { text: "Annuler"; implicitHeight: 34 }
                    S.Button { text: root.step === 4 ? "Vérification…" : "Autoriser"; primary: true; implicitHeight: 34; enabled: root.step !== 4 && root.step !== 0 && root.step !== 3 || root.step === 2 }
                }
            }
        }
    }
}
