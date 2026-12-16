import QtQuick
import QtQuick.Controls.Basic as C
import Sora.UI as S

// Accès rapide au son, ouvert depuis l'icône son de l'îlot : sortie, micro, volume.
Rectangle {
    id: root
    width: Math.min(340, Screen.width - 32)
    height: content.implicitHeight + 28
    radius: 18; color: S.Theme.menu; border.color: S.Theme.menuBorder
    Shortcut { sequence: "Escape"; enabled: audio.open; onActivated: audio.close() }

    component Heading: Text {
        width: parent.width; topPadding: 6
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; font.weight: Font.DemiBold
        color: S.Theme.textSecondary
    }
    component Button: C.Button {
        id: key
        height: 34
        palette.buttonText: S.Theme.text
        property string glyph: ""
        icon.source: glyph ? "symbols/" + glyph + ".png" : ""
        icon.width: 16; icon.height: 16; icon.color: palette.buttonText
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        Accessible.name: text
        background: Rectangle {
            radius: 10
            color: key.hovered || key.visualFocus ? S.Theme.hover : S.Theme.control
            border.color: key.visualFocus ? S.Theme.accent : "transparent"
        }
    }
    // Un appareil : cliquer le choisit ; l'actif est marqué par l'accent.
    component Device: C.AbstractButton {
        id: device
        required property var modelData
        property bool output: true
        width: parent.width; height: modelData.detail ? 46 : 36
        Accessible.role: Accessible.RadioButton
        Accessible.name: modelData.label
        Accessible.checked: modelData.active
        onClicked: if (!modelData.active) audio.choose(output, modelData.name)
        background: Rectangle {
            radius: 10
            color: device.modelData.active ? S.Theme.selection : device.hovered || device.visualFocus ? S.Theme.hover : "transparent"
            border.color: device.visualFocus ? S.Theme.accent : "transparent"
        }
        contentItem: Item {
            Rectangle {
                x: 10; anchors.verticalCenter: parent.verticalCenter
                width: 8; height: 8; radius: 4
                color: device.modelData.active ? S.Theme.accent : "transparent"
                border.color: device.modelData.active ? S.Theme.accent : S.Theme.textDisabled
            }
            Column {
                x: 28; width: parent.width - 36; anchors.verticalCenter: parent.verticalCenter
                Text {
                    width: parent.width; elide: Text.ElideRight; textFormat: Text.PlainText
                    text: device.modelData.label
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                    color: device.modelData.active ? S.Theme.selectionText : S.Theme.text
                }
                Text {
                    visible: !!device.modelData.detail
                    width: parent.width; elide: Text.ElideRight; textFormat: Text.PlainText
                    text: device.modelData.detail || ""
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
                    color: S.Theme.textSecondary
                }
            }
        }
    }

    Column {
        id: content
        x: 14; y: 14; width: parent.width - 28; spacing: 4
        Row {
            width: parent.width; height: 34; spacing: 6
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - 40
                text: "Son"; font.family: S.Theme.font; font.pixelSize: 18; font.weight: Font.DemiBold
                color: S.Theme.text
            }
            Button { width: 34; glyph: "window-close-symbolic"; Accessible.name: "Fermer"; onClicked: audio.close() }
        }
        Row {
            width: parent.width; spacing: 6
            visible: quickStatus.volume >= 0
            Button {
                width: parent.width - 100
                text: quickStatus.muted ? "Réactiver le son" : "Volume   " + quickStatus.sound
                glyph: quickStatus.muted ? "audio-volume-muted-symbolic" : "audio-volume-high-symbolic"
                Accessible.name: quickStatus.muted ? "Réactiver le son" : "Couper le son"
                onClicked: quickStatus.adjust(0)
            }
            Button { width: 44; text: "−"; Accessible.name: "Baisser le volume"; onClicked: quickStatus.adjust(-1) }
            Button { width: 44; text: "+"; Accessible.name: "Monter le volume"; onClicked: quickStatus.adjust(1) }
        }
        Heading { text: "Sortie" }
        Repeater { model: audio.outputs; Device { output: true } }
        Text {
            visible: !audio.outputs.length
            width: parent.width; wrapMode: Text.WordWrap; leftPadding: 10
            text: audio.available ? "Aucune sortie audio détectée." : "Son indisponible dans cette session."
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
        }
        Heading { text: "Micro" }
        Repeater { model: audio.inputs; Device { output: false } }
        Text {
            visible: !audio.inputs.length
            width: parent.width; leftPadding: 10
            text: "Aucun micro branché."
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
        }
        Item { width: 1; height: 6 }
        Button {
            width: parent.width
            text: "Réglages du son…"; glyph: "preferences-system-symbolic"
            onClicked: { audio.close(); sessionSettings.openMusubi("sound") }
        }
    }
}
