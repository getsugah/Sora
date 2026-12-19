import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    signal navigate(string page)
    spacing: 12
    readonly property var items: peripheralApi.items
    readonly property var groups: peripheralApi.groups
    Component.onCompleted: { peripheralApi.watch(true); peripheralApi.refresh() }
    Component.onDestruction: peripheralApi.watch(false)
    function ask(key,value,title,description) {
        dialog.key = key
        dialog.value = value
        dialog.title = title
        dialog.description = description
        dialog.open()
    }
    Item {
        width: parent.width; height: 36
        S.Title { anchors.verticalCenter: parent.verticalCenter; text: "Manettes, volants et joysticks" }
        S.Button {
            anchors.right: parent.right; text: peripheralApi.busy ? "En cours…" : "Actualiser"
            enabled: !peripheralApi.busy; onClicked: peripheralApi.refresh()
        }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: [peripheralApi.message,peripheralApi.progress].filter(Boolean).join("\n")
        visible: !!text
    }
    component Device: Item {
        id: device
        required property var entry
        required property int index
        width: parent.width; height: labels.height + (commands.visible ? 68 : 26)
        Rectangle { visible: device.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
        Column {
            id: labels
            x: 16; y: 12; width: parent.width - 32; spacing: 4
            S.Label {
                width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap; font.weight: Font.Medium
                text: [device.entry.title,device.entry.value].filter(Boolean).join(" · ")
            }
            S.Caption {
                width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
                text: device.entry.subtitle || ""; visible: !!text
            }
        }
        Row {
            id: commands
            x: 16; y: labels.height + 22; spacing: 8
            visible: !!device.entry.action; enabled: !peripheralApi.busy
            Repeater {
                model: [device.entry.action].concat(device.entry.more || []).filter(Boolean)
                S.Button {
                    required property var modelData
                    text: modelData.label; primary: modelData.item === "test"
                    onClicked: peripheralApi.apply(modelData.item,modelData.value)
                }
            }
        }
    }
    S.Card {
        width: parent.width
        Repeater {
            model: view.items.connected?.rows || []
            Device { required property var modelData; entry: modelData }
        }
        Device {
            visible: !!view.items.connected && !view.items.connected.rows?.length
            index: 0
            entry: ({title:"Aucun appareil de jeu détecté",subtitle:"Branchez un appareil en USB ou associez-le en Bluetooth."})
        }
    }
    Flow {
        width: parent.width; spacing: 8
        Repeater {
            model: [["Bluetooth","bluetooth"],["Clavier et souris","input"],["Écrans","screens"]]
            S.Button { required property var modelData; text: modelData[0]; onClicked: view.navigate(modelData[1]) }
        }
    }
    Repeater {
        model: view.groups.filter(g => ["drivers","displays"].includes(g.id) || g.id.startsWith("ecran_"))
        Column {
            id: group
            required property var modelData
            width: parent.width; spacing: 8
            S.Title { width: parent.width; text: group.modelData.title; textFormat: Text.PlainText; elide: Text.ElideRight }
            S.Card {
                width: parent.width
                Repeater {
                    model: group.modelData.items.filter(i => i.type !== "list")
                    Item {
                        id: option
                        required property var modelData
                        required property int index
                        readonly property var stateInfo: view.items[modelData.id] || ({})
                        readonly property bool number: modelData.type === "number"
                        readonly property bool choice: modelData.type === "choice"
                        visible: modelData.id !== "search" || !!stateInfo.available
                        width: parent.width; height: Math.max(70, labels.height + 24)
                        Rectangle { visible: option.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                        Column {
                            id: labels
                            x: 16; width: actions.x - 26; anchors.verticalCenter: parent.verticalCenter; spacing: 4
                            S.Label {
                                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                text: option.modelData.title; font.weight: Font.Medium
                            }
                            S.Caption {
                                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                text: option.stateInfo.reason || option.stateInfo.detail || option.modelData.subtitle || ""
                                visible: !!text
                            }
                        }
                        Row {
                            id: actions
                            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                            enabled: !peripheralApi.busy && !!option.stateInfo.available
                            spacing: 8
                            S.Button {
                                visible: !option.number && !option.choice
                                text: option.modelData.label || (!option.stateInfo.available ? (option.stateInfo.value ? "Actif" : "Indisponible")
                                    : option.stateInfo.value ? "Désactiver" : "Activer")
                                onClicked: {
                                    const spec = option.modelData
                                    if (spec.id === "search") { peripheralApi.apply("search",""); return }
                                    const on = !option.stateInfo.value
                                    const msg = on ? spec.confirm : spec.confirm_off
                                    view.ask(spec.id,on ? "on" : "off",text,
                                        spec.title + "\n\n" + (msg || (spec.id === "ddc" && on
                                        ? "Musubi installera ddcutil et chargera le module i2c-dev pour communiquer avec les écrans."
                                        : spec.subtitle)))
                                }
                            }
                            C.Slider {
                                id: level
                                visible: option.number; width: Math.min(196,option.width * 0.32); height: 34
                                Accessible.name: option.modelData.title
                                from: option.modelData.min || 0; to: option.modelData.max || 100; stepSize: 1
                                value: option.number ? Number(option.stateInfo.value || 0) : 0
                                onMoved: { if (!pressed) commit.restart() }
                                onPressedChanged: { if (!pressed && option.number && value !== option.stateInfo.value) commit.restart() }
                                Timer {
                                    id: commit; interval: 220
                                    onTriggered: if (!level.pressed) peripheralApi.apply(option.modelData.id,String(Math.round(level.value)))
                                }
                            }
                            S.Label { visible: option.number; width: 36; anchors.verticalCenter: parent.verticalCenter; text: Math.round(level.value) }
                            C.ComboBox {
                                id: source
                                visible: option.choice; width: 170; Accessible.name: option.modelData.title
                                readonly property var choices: option.modelData.options || []
                                model: choices.map(o => o.label)
                                currentIndex: choices.findIndex(o => o.value === option.stateInfo.value)
                                onActivated: i => {
                                    view.ask(option.modelData.id,choices[i].value,choices[i].label,option.modelData.confirm)
                                    currentIndex = Qt.binding(() => choices.findIndex(o => o.value === option.stateInfo.value))
                                }
                            }
                        }
                    }
                }
                Repeater {
                    model: group.modelData.id === "displays" ? view.items.screens?.rows || [] : []
                    Device { required property var modelData; entry: modelData }
                }
            }
        }
    }
    S.Button {
        visible: !view.items.connected && !peripheralApi.busy
        text: "Ouvrir Sobi"; onClicked: centerApi.open("--module","sobi")
    }
    C.Dialog {
        id: dialog
        property string key
        property string value
        property string description
        parent: T.Overlay.overlay
        modal: true; focus: true; width: 452
        onAccepted: peripheralApi.apply(key,value)
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.description; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: dialog.reject() }
                S.Button { text: "Confirmer"; onClicked: dialog.accept() }
            }
        }
    }
}
