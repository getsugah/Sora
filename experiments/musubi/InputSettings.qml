import QtQuick
import Sora.UI as S
import Sora.Controls as C

Column {
    id: view
    signal openHako()
    spacing: 12
    readonly property var state: centerApi.state
    readonly property var kb: state.keyboard || ({})
    readonly property var hw: state.hardware || ({})
    readonly property var layouts: hw.layouts || []
    readonly property var choices: kb.choices || []
    readonly property var secondary: [{code:"", label:"Aucune"}].concat(choices.filter(c => c.code !== kb.primary))
    readonly property bool locked: !!state.busy || state.remaining > 0 || centerApi.pending
    property bool refreshed: false
    property string selectedPath: ""
    // Garder les indices de la liste de KWin même si le sélecteur change d’ordre.
    function rank(p) {
        if (p.pointerAcceleration === undefined) return 2
        return /\b(kb|keyboard|consumer control)\b/i.test(p.name) ? 1 : 0
    }
    readonly property var devices: (hw.pointers || []).map((p,i) => ({data:p, index:i}))
                                  .sort((a,b) => rank(a.data) - rank(b.data))
    readonly property int selected: Math.max(0, devices.findIndex(d => d.data.path === selectedPath))
    readonly property var pointer: devices[selected]?.data || ({})
    function setPointer(key, value) {
        if (locked || !devices.length || pointer[key] === undefined) return
        centerApi.request({key:key, index:devices[selected].index, pointerPath:pointer.path,
                           pointerName:pointer.name, value:value})
    }
    function refresh() {
        refreshed = true
        centerApi.request({key:"refresh"})
    }
    Timer {
        interval: 60
        running: !view.refreshed && !view.locked && view.state.hardware !== undefined
        onTriggered: view.refresh()
    }
    component Select: S.SettingRow {
        id: row
        required property var options
        required property int position
        signal pick(int index)
        C.ComboBox {
            Accessible.name: row.label
            width: Math.min(350, row.width * 0.55)
            model: row.options; currentIndex: row.position
            enabled: !view.locked && row.options.length > 1
            onActivated: index => row.pick(index)
        }
    }
    S.Title { text: "Clavier" }
    S.Card {
        width: parent.width; visible: view.choices.length > 0
        Select {
            first: true; label: "Disposition principale"
            options: view.choices.map(c => c.label)
            position: view.choices.findIndex(c => c.code === view.kb.primary)
            onPick: i => {
                const code = view.choices[i].code
                const second = code === view.kb.secondary ? view.kb.primary : view.kb.secondary
                centerApi.request({key:"keyboardLayouts", value:code, second:second})
            }
        }
        Select {
            label: "Seconde disposition"
            description: view.kb.secondary ? "Alterner avec Super + Alt + K" : ""
            options: view.secondary.map(c => c.label)
            position: view.secondary.findIndex(c => c.code === view.kb.secondary)
            onPick: i => centerApi.request({key:"keyboardLayouts", value:view.kb.primary, second:view.secondary[i].code})
        }
        Select {
            visible: view.layouts.length > 1; label: "Disposition active"
            options: view.layouts; position: view.hw.layout ?? -1
            onPick: i => centerApi.request({key:"layout", index:i, layoutName:view.layouts[i]})
        }
        Select {
            label: "Délai avant répétition"
            options: ["Court · 250 ms","Moyen · 400 ms","Long · 600 ms"]
            readonly property var delays: [250,400,600]
            position: delays.indexOf(view.kb.delay)
            onPick: i => centerApi.request({key:"keyRepeat", value:delays[i], rate:view.kb.rate})
        }
        Select {
            label: "Vitesse de répétition"
            options: ["Lente · 15 / s","Normale · 25 / s","Rapide · 40 / s"]
            readonly property var rates: [15,25,40]
            position: rates.indexOf(view.kb.rate)
            onPick: i => centerApi.request({key:"keyRepeat", value:view.kb.delay, rate:rates[i]})
        }
    }
    S.TextField { width: parent.width; placeholder: "Zone de test du clavier" }
    Item {
        width: parent.width; height: 32
        S.Title { anchors.verticalCenter: parent.verticalCenter; text: "Souris et pavé tactile" }
        S.Button { anchors.right: parent.right; text: "Actualiser"; enabled: !view.locked; onClicked: view.refresh() }
    }
    S.Caption {
        visible: !view.devices.length
        text: view.state.busy ? "Détection en cours…" : "Aucun périphérique de pointage configurable"
    }
    S.Label {
        width: parent.width; visible: !!text; textFormat: Text.PlainText
        text: view.state.message || ""; wrapMode: Text.Wrap
    }
    S.Card {
        width: parent.width; visible: view.devices.length > 0
        Select {
            first: true; label: "Périphérique"
            options: view.devices.map(d => d.data.name)
            position: view.selected
            onPick: i => view.selectedPath = view.devices[i].data.path
        }
        S.SettingRow {
            visible: view.pointer.pointerAcceleration !== undefined
            label: "Vitesse du pointeur"
            Row {
                spacing: 10
                C.Slider {
                    id: speed
                    width: Math.min(280, view.width * 0.4)
                    Accessible.name: "Vitesse du pointeur"
                    from: 0; to: 100; stepSize: 5
                    value: Math.round(((view.pointer.pointerAcceleration ?? 0)+1)*50)
                    enabled: !view.locked
                    onMoved: {
                        update.device = view.pointer.path
                        update.restart()
                    }
                    Timer {
                        id: update
                        property string device
                        interval: 150
                        onTriggered: {
                            if (speed.pressed) restart()
                            else if (device === view.pointer.path)
                                view.setPointer("pointerAcceleration", (speed.value-50)/50)
                        }
                    }
                }
                S.Label { width: 51; height: speed.height; text: Math.round(speed.value) + " %" }
            }
        }
        Repeater {
            model: [["leftHanded","Inverser les boutons"],["naturalScroll","Défilement naturel"],["tapToClick","Toucher pour cliquer"]]
            S.SettingRow {
                id: setting
                required property var modelData
                label: modelData[1]
                visible: view.pointer[modelData[0]] !== undefined
                C.Switch {
                    Accessible.name: setting.label
                    checked: !!view.pointer[setting.modelData[0]]; enabled: !view.locked
                    onToggled: view.setPointer(setting.modelData[0], checked)
                }
            }
        }
    }
    S.Button { text: "Simple ou double clic dans Hako"; onClicked: view.openHako() }
}
