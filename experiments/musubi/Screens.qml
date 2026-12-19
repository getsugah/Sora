import QtQuick
import Sora.UI as S
import Sora.Controls as C

Column {
    id: view
    spacing: 13
    readonly property var state: centerApi.state
    readonly property var outputs: state.hardware?.screens || []
    readonly property bool locked: !!state.busy || state.remaining > 0 || centerApi.pending
    property string preferred: ""
    property bool refreshed: false
    property bool advanced: false
    readonly property int selected: Math.max(0, outputs.findIndex(o => o.name === preferred))
    readonly property var current: outputs[selected] || ({})
    readonly property var modes: current.modes || []
    readonly property var mode: modes.find(m => m.id === current.currentModeId)
    readonly property var scales: {
        const list = [1, 1.25, 1.5, 1.75, 2]
        if (current.scale && !list.includes(current.scale)) list.push(current.scale)
        return list.sort((a,b) => a-b)
    }
    function dimensions(m) { return m ? m.size.width + " × " + m.size.height : "" }
    readonly property var sizes: {
        const list = []
        for (const m of modes) if (!list.includes(dimensions(m))) list.push(dimensions(m))
        return list
    }
    readonly property var frequencies: modes.filter(m => dimensions(m) === dimensions(mode))
                                          .sort((a,b) => b.refreshRate - a.refreshRate)
    function title(i) { return "Écran " + (i+1) + " · " + outputs[i].name }
    function changeMode(m, scale) {
        if (!m || locked || (m.id === current.currentModeId && scale === current.scale)) return
        centerApi.request({key:"display", index:selected, screenName:current.name,
                           mode:modes.findIndex(v => v.id === m.id), modeId:m.id, value:scale,
                           previousMode:current.currentModeId, previousScale:current.scale})
    }
    function resolution(size) {
        // À définition différente, garder la fréquence la plus proche de celle utilisée.
        const candidates = modes.filter(m => dimensions(m) === size)
        const distance = m => Math.abs(m.refreshRate - mode.refreshRate)
        changeMode(candidates.sort((a,b) => distance(a)-distance(b))[0], current.scale)
    }
    function option(key, value, i) {
        if (locked || !outputs[i]) return
        centerApi.request({key:"screenOption", index:i, screenName:outputs[i].name, option:key, value:value})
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
    Item {
        width: parent.width; height: 32
        S.Label {
            width: parent.width - 126; height: parent.height; elide: Text.ElideRight
            text: view.state.busy ? "Actualisation en cours…" : view.state.message ||
                  (view.outputs.length ? "Retour automatique après 15 s sans confirmation." : "Aucun écran détecté")
        }
        S.Button { anchors.right: parent.right; text: "Actualiser"; enabled: !view.locked; onClicked: view.refresh() }
    }
    Rectangle {
        id: map
        width: parent.width; height: 161; radius: S.Theme.radiusCard; color: S.Theme.sidebar
        visible: view.outputs.length > 0
        readonly property var layout: view.outputs.map(o => ({
            x:o.pos.x, y:o.pos.y, w:o.size.width / o.scale, h:o.size.height / o.scale
        }))
        readonly property real leftEdge: layout.length ? Math.min(...layout.map(r => r.x)) : 0
        readonly property real topEdge: layout.length ? Math.min(...layout.map(r => r.y)) : 0
        readonly property real spanX: Math.max(1,...layout.map(r => r.x+r.w-leftEdge))
        readonly property real spanY: Math.max(1,...layout.map(r => r.y+r.h-topEdge))
        readonly property real ratio: Math.min((width-32)/spanX, (height-28)/spanY)
        Repeater {
            model: map.layout
            C.AbstractButton {
                id: monitor
                required property var modelData
                required property int index
                x: (map.width-map.spanX*map.ratio)/2 + (modelData.x-map.leftEdge)*map.ratio + 2
                y: (map.height-map.spanY*map.ratio)/2 + (modelData.y-map.topEdge)*map.ratio + 2
                width: Math.max(1, modelData.w*map.ratio-4)
                height: Math.max(1, modelData.h*map.ratio-4)
                clip: true
                Accessible.name: view.title(index)
                onClicked: view.preferred = view.outputs[index].name
                background: Rectangle {
                    color: monitor.index === view.selected ? S.Theme.selection : S.Theme.card
                    radius: 8; border.width: 2
                    border.color: monitor.index === view.selected || monitor.visualFocus ? S.Theme.accent : S.Theme.border
                }
                Column {
                    anchors.centerIn: parent; spacing: 2
                    S.PageTitle { anchors.horizontalCenter: parent.horizontalCenter; text: monitor.index + 1 }
                    S.Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: monitor.height > 55 && monitor.width > 118
                        text: (view.outputs[monitor.index]?.name || "") + (view.outputs[monitor.index]?.priority === 1 ? " · Principal" : "")
                    }
                }
            }
        }
    }
    component Select: S.SettingRow {
        id: row
        required property var choices
        required property int position
        signal pick(int index)
        C.ComboBox {
            width: Math.min(256, row.width * 0.53)
            enabled: !view.locked && row.choices.length > 1
            model: row.choices; currentIndex: row.position; Accessible.name: row.label
            onActivated: index => row.pick(index)
        }
    }
    S.Card {
        width: parent.width; visible: view.outputs.length > 1
        Select {
            first: true; label: "Écran principal"
            choices: view.outputs.map((o,i) => view.title(i))
            position: view.outputs.findIndex(o => o.priority === 1)
            onPick: i => view.option("priority","1",i)
        }
        Select {
            label: "Disposition"
            choices: view.outputs.reduce((list,o,i) => list.concat([view.title(i)+" à gauche", view.title(i)+" en haut"]), [])
            position: {
                const first = view.outputs.findIndex(o => o.pos.x === map.leftEdge && o.pos.y === map.topEdge)
                return first < 0 ? -1 : first*2 + (view.outputs.every(o => o.pos.x === map.leftEdge) ? 1 : 0)
            }
            onPick: i => view.option("arrange",i%2 ? "vertical" : "horizontal",Math.floor(i/2))
        }
        Select {
            label: "Autres écrans"; choices: ["Dock","Dock et îlots","Fond d’écran seul"]
            readonly property var keys: ["dock","all","none"]
            position: keys.indexOf(view.state.secondScreen)
            onPick: i => centerApi.request({key:"secondScreen", value:keys[i]})
        }
    }
    S.Title { text: view.outputs.length ? view.title(view.selected) : "" }
    S.Card {
        width: parent.width; visible: !!view.mode
        Select {
            first: true; label: "Résolution"; choices: view.sizes
            position: view.sizes.indexOf(view.dimensions(view.mode))
            onPick: i => view.resolution(view.sizes[i])
        }
        Select {
            label: "Fréquence"; choices: view.frequencies.map(m => Number(m.refreshRate.toFixed(2)).toString().replace(".",",")+" Hz")
            position: view.frequencies.findIndex(m => m.id === view.current.currentModeId)
            onPick: i => view.changeMode(view.frequencies[i],view.current.scale)
        }
        Select {
            label: "Échelle"; choices: view.scales.map(s => Math.round(s*100)+" %")
            position: view.scales.indexOf(view.current.scale)
            onPick: i => view.changeMode(view.mode,view.scales[i])
        }
        Select {
            label: "Orientation"; choices: ["Paysage","À gauche","À droite","À l’envers"]
            position: [1,2,8,4].indexOf(view.current.rotation)
            onPick: i => view.option("rotation",["none","left","right","inverted"][i],view.selected)
        }
    }
    S.Button {
        visible: !!view.mode && ["vrrpolicy","hdr","wcg"].some(k => !!view.current[k])
        text: view.advanced ? "Masquer les réglages avancés" : "Réglages avancés"
        onClicked: view.advanced = !view.advanced
    }
    S.Card {
        width: parent.width; visible: view.advanced && height > 0
        Select {
            first: true; visible: !!view.current.vrrpolicy; label: "Fréquence variable (VRR)"
            choices: ["Jamais","Automatique","Toujours"]
            readonly property var keys: ["never","automatic","always"]
            position: keys.indexOf(view.current.vrrpolicy)
            onPick: i => view.option("vrrpolicy",keys[i],view.selected)
        }
        Repeater {
            model: ["hdr","wcg"]
            S.SettingRow {
                id: setting
                required property string modelData
                visible: !!view.current[modelData]
                label: modelData === "hdr" ? "Plage dynamique étendue (HDR)" : "Gamme de couleurs étendue"
                C.Switch {
                    enabled: !view.locked; Accessible.name: setting.label
                    checked: view.current[setting.modelData] === "enable"
                    onToggled: view.option(setting.modelData,checked ? "enable" : "disable",view.selected)
                }
            }
        }
    }
}
