import QtQuick
import QtQuick.Controls.Basic as C
import Sora.UI as S

Rectangle {
    id: root
    width: Math.min(364, Screen.width - 32)
    height: Math.min(394, Screen.height - 98)
    radius: 18; color: S.Theme.menu; border.color: S.Theme.menuBorder
    property string pending: ""
    Shortcut { sequence: "Escape"; enabled: desktop.sessionOpen; onActivated: desktop.toggleSession() }
    Connections { target: desktop; function onSessionChanged() { root.pending = "" } }
    component Action: C.Button {
        id: key
        height: 36; width: parent.width
        palette.buttonText: S.Theme.text
        property string glyph: ""
        icon.source: glyph ? "symbols/" + glyph + ".png" : ""
        icon.width: 17; icon.height: 17; icon.color: palette.buttonText
        font.family: "Inter"; font.pixelSize: 13
        Accessible.name: text
        background: Rectangle {
            radius: 10
            color: key.hovered || key.visualFocus ? S.Theme.hover : S.Theme.control
            border.color: key.visualFocus ? S.Theme.accent : "transparent"
        }
    }
    Column {
        x: 16; y: 14; width: parent.width - 32; spacing: 8
        Row {
            width: parent.width; height: 34; spacing: 6
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - 40; elide: Text.ElideRight; textFormat: Text.PlainText
                text: !quickStatus.user ? "Session Sora" : "Session de " + quickStatus.user; font.family: "Inter"; font.pixelSize: 18
                font.weight: Font.DemiBold; color: S.Theme.text
            }
            Action { width: 34; height: 32; glyph: "window-close-symbolic"; Accessible.name: "Fermer"; onClicked: desktop.toggleSession() }
        }
        Action {
            text: quickStatus.network + "   ·   Connexions"; glyph: quickStatus.networkIcon
            onClicked: { desktop.toggleSession(); sessionSettings.openMusubi("connections") }
        }
        Row {
            width: parent.width; spacing: 6
            Action {
                width: parent.width - 100
                text: quickStatus.volume < 0 ? "Son indisponible" : quickStatus.muted ? "Réactiver le son" : "Volume   " + quickStatus.sound
                glyph: quickStatus.muted ? "audio-volume-muted-symbolic" : "audio-volume-high-symbolic"
                enabled: quickStatus.volume >= 0
                Accessible.name: quickStatus.muted ? "Réactiver le son" : "Couper le son"
                onClicked: quickStatus.adjust(0)
            }
            Action { width: 44; text: "−"; Accessible.name: "Baisser le volume"; enabled: quickStatus.volume >= 0; onClicked: quickStatus.adjust(-1) }
            Action { width: 44; text: "+"; Accessible.name: "Monter le volume"; enabled: quickStatus.volume >= 0; onClicked: quickStatus.adjust(1) }
        }
        Action {
            text: "Ouvrir Musubi"; glyph: "preferences-system-symbolic"
            onClicked: { desktop.toggleSession(); sessionSettings.openMusubi("") }
        }
        Text {
            width: parent.width; height: 42; wrapMode: Text.WordWrap
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12; color: S.Theme.textSecondary
            text: root.pending ? "Enregistrez vos documents puis confirmez votre choix." : "Session et alimentation"
        }
        Grid {
            width: parent.width; columns: 2; spacing: 8
            Repeater {
                model: [{key:"lock",label:"Verrouiller",symbol:"system-lock-screen"}, {key:"logout",label:"Déconnexion",symbol:"system-log-out"},
                        {key:"reboot",label:"Redémarrer",symbol:"system-reboot"}, {key:"poweroff",label:"Éteindre",symbol:"system-shutdown"}]
                Action {
                    required property var modelData
                    property bool selected: root.pending === modelData.key
                    enabled: desktop.nativeSession || modelData.key === "logout"
                    width: (parent.width - 8)/2; height: Math.max(32, Math.min(62, (root.height-246)/2))
                    text: selected ? "Confirmer" : modelData.label
                    Accessible.name: selected ? "Confirmer · " + modelData.label : modelData.label
                    palette.buttonText: selected || modelData.key === "poweroff" ? S.Theme.warm : S.Theme.text
                    glyph: modelData.symbol + "-symbolic"
                    onClicked: {
                        if (selected && !desktop.nativeSession) desktop.leave()
                        else if (modelData.key === "lock" || selected) desktop.sessionAction(modelData.key)
                        else root.pending = modelData.key
                    }
                }
            }
        }
    }
}
