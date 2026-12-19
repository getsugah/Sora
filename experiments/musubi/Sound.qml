import QtQuick
import QtQuick.Templates as T
import Sora.UI as S
import Sora.Controls as C

Column {
    id: view
    spacing: 15
    property int tab: 0
    property string problem: ""
    readonly property var audio: hibikiApi.items
    function reload() {
        problem = ""
        soundDevices.refresh()
        hibikiApi.refresh()
    }
    function check(ok) { problem = ok ? "" : "Action impossible. Vérifiez le branchement de l’appareil." }
    Connections {
        target: soundDevices
        function onTestFailed() { view.problem = "Impossible de jouer le son de test sur cette sortie." }
    }
    Component.onCompleted: reload()
    Connections {
        target: view.Window.window
        function onActiveChanged() { if (view.Window.active && !editor.visible) soundDevices.refresh() }
    }
    Flow {
        width: parent.width; spacing: 7
        PageTabs {
            model: ["Appareils","Qualité et dépannage"]
            current: view.tab
            onSelected: position => view.tab = position
        }
        S.Button { text: "Actualiser"; enabled: !hibikiApi.busy; onClicked: view.reload() }
    }
    Connections {
        target: hibikiApi
        function onChanged() { if (!hibikiApi.busy && hibikiApi.message) soundDevices.refresh() }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: hibikiApi.message; visible: !!text
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; color: S.Theme.warning
        text: !soundDevices.available ? "Service audio indisponible." : view.problem
        visible: text.length > 0
    }
    component AudioGroup: Column {
        id: group
        required property bool output
        readonly property var devices: output ? soundDevices.outputs : soundDevices.inputs
        readonly property var selected: devices.find(d => d.active) || null
        width: parent.width; spacing: 8
        S.Title { text: group.output ? "Sorties audio" : "Microphones" }
        S.Caption {
            visible: !group.devices.length && soundDevices.available
            text: group.output ? "Aucune sortie détectée" : "Aucun microphone connecté"
        }
        Repeater {
            model: group.devices
            Rectangle {
                id: row
                required property var modelData
                width: group.width; height: 62; radius: S.Theme.radiusCard
                color: modelData.active ? S.Theme.selection : S.Theme.card
                C.AbstractButton {
                    width: actions.x - 6; height: parent.height
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: row.modelData.label
                    Accessible.checked: row.modelData.active
                    onClicked: if (!row.modelData.active) view.check(soundDevices.choose(group.output, row.modelData.name))
                    S.FocusRing { visible: parent.visualFocus }
                    Rectangle {
                        x: 15; anchors.verticalCenter: parent.verticalCenter
                        width: 13; height: 13; radius: 7; color: "transparent"
                        border.color: row.modelData.active ? S.Theme.accent : S.Theme.textSecondary
                        Rectangle { anchors.centerIn: parent; width: 7; height: 7; radius: 4; visible: row.modelData.active; color: S.Theme.accent }
                    }
                    Column {
                        x: 41; width: parent.width - 45; anchors.verticalCenter: parent.verticalCenter; spacing: 3
                        S.Label {
                            width: parent.width; elide: Text.ElideRight; textFormat: Text.PlainText
                            text: row.modelData.label; font.weight: Font.Medium
                            color: row.modelData.active ? S.Theme.selectionText : S.Theme.text
                        }
                        S.Caption {
                            width: parent.width; textFormat: Text.PlainText
                            text: [row.modelData.active ? "Par défaut" : "", row.modelData.detail,
                                   row.modelData.muted ? "Muet" : ""].filter(s => s).join(" · ")
                            visible: !!text
                        }
                    }
                }
                Row {
                    id: actions
                    anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; spacing: 8
                    S.Button {
                        text: "Tester"; visible: group.output; enabled: !row.modelData.muted && row.modelData.volume > 0
                        onClicked: view.check(soundDevices.playTest(row.modelData.name))
                    }
                    S.Button {
                        text: "Renommer"
                        onClicked: editor.edit(group.output, row.modelData)
                    }
                }
            }
        }
        Row {
            visible: !!group.selected; width: parent.width; spacing: 10
            S.Label { width: 80; height: 34; text: group.output ? "Volume" : "Gain" }
            C.Slider {
                id: level
                width: parent.width - 80 - readout.width - mute.width - 30
                height: 34; from: 0; to: 150; stepSize: 1
                Accessible.name: group.output ? "Volume de la sortie" : "Gain du microphone"
                value: group.selected ? group.selected.volume : 0
                onMoved: {
                    commit.targetName = group.selected ? group.selected.name : ""
                    commit.restart()
                }
                Timer {
                    id: commit
                    property string targetName
                    interval: 180
                    onTriggered: {
                        if (level.pressed) restart()
                        else if (group.selected && group.selected.name === targetName)
                            view.check(soundDevices.setLevel(group.output, targetName, Math.round(level.value)))
                    }
                }
            }
            S.Label { id: readout; width: 56; height: 34; text: Math.round(level.value) + " %" }
            S.Button {
                id: mute
                text: group.selected && group.selected.muted ? "Réactiver" : "Couper"
                onClicked: if (group.selected) view.check(soundDevices.setMuted(group.output, group.selected.name, !group.selected.muted))
            }
        }
    }
    AudioGroup { output: true; visible: view.tab === 0 }
    AudioGroup { output: false; visible: view.tab === 0 }
    Column {
        visible: view.tab === 1; width: parent.width; spacing: 12
        S.Title { text: view.audio.server?.value || "Serveur audio" }
        S.Card {
            width: parent.width
            Repeater {
                model: [
                    ["adaptive_rate","Fréquence adaptée au contenu","Adapter la fréquence au contenu lorsque la carte le permet (44,1 ou 48 kHz, par exemple)."],
                    ["restart_audio","Relancer le son","Redémarrer les services audio si le son ne fonctionne plus."],
                    ["pipewire","PipeWire complet","Serveur audio compatible PulseAudio, ALSA et JACK."]
                ]
                Item {
                    id: row
                    required property var modelData
                    required property int index
                    readonly property string key: modelData[0]
                    readonly property var info: view.audio[key] || ({})
                    width: parent.width; height: Math.max(70,labels.height + 26)
                    Rectangle { visible: row.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                    Column {
                        id: labels
                        x: 16; width: button.x - 26; anchors.verticalCenter: parent.verticalCenter; spacing: 5
                        S.Label { width: parent.width; wrapMode: Text.Wrap; text: row.modelData[1]; font.weight: Font.Medium }
                        S.Caption {
                            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                            text: row.info.reason || row.info.detail || row.modelData[2]
                        }
                    }
                    S.Button {
                        id: button
                        anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                        enabled: !hibikiApi.busy && !!row.info.available
                        visible: row.key !== "pipewire" || !row.info.value
                        text: row.key === "restart_audio" ? "Relancer" : row.key === "pipewire" ? "Installer" : row.info.value ? "Désactiver" : "Activer"
                        onClicked: {
                            confirm.key = row.key
                            confirm.value = row.info.value ? "off" : "on"
                            confirm.title = row.modelData[1]
                            confirm.open()
                        }
                    }
                }
            }
        }
        S.Button { visible: !view.audio.server && !hibikiApi.busy; text: "Ouvrir Hibiki dans GTK"; onClicked: centerApi.open("--module","hibiki") }
    }
    C.Dialog {
        id: confirm
        property string key
        property string value
        parent: T.Overlay.overlay
        width: 440; modal: true; focus: true
        onAccepted: hibikiApi.apply(key,value)
        contentItem: Column {
            spacing: 16
            S.Label {
                width: parent.width; wrapMode: Text.Wrap
                text: confirm.key === "pipewire" ? "Installer les paquets audio manquants ? Il faudra rouvrir votre session." :
                    "Le redémarrage de PipeWire interrompra le son et les enregistrements en cours."
            }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: confirm.reject() }
                S.Button { text: "Confirmer"; onClicked: confirm.accept() }
            }
        }
    }
    C.Dialog {
        id: editor
        parent: T.Overlay.overlay
        width: 485; modal: true; focus: true
        property var device: ({})
        property bool output: true
        title: output ? "Renommer la sortie" : "Renommer le microphone"
        function edit(isOutput, data) {
            output = isOutput
            device = data
            field.text = data.alias || data.original
            open()
        }
        onOpened: field.focusAndSelect()
        onAccepted: view.check(soundDevices.renameDevice(output, device.name, device.aliasKey, field.text))
        contentItem: Column {
            spacing: 15
            S.Label {
                width: parent.width; wrapMode: Text.WrapAnywhere; textFormat: Text.PlainText
                text: editor.device.original || ""
            }
            S.TextField {
                id: field
                width: parent.width; placeholder: "Nom personnalisé"; input.maximumLength: 64
                onAccepted: if (field.text.trim()) editor.accept()
            }
            Row {
                width: parent.width; spacing: 8
                S.Button {
                    text: "Nom d’origine"; enabled: !!editor.device.alias
                    onClicked: { field.text = ""; editor.accept() }
                }
                S.Button { text: "Annuler"; onClicked: editor.reject() }
                S.Button { text: "Enregistrer"; enabled: !!field.text.trim(); primary: true; onClicked: editor.accept() }
            }
        }
    }
}
