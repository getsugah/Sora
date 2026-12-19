import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    signal navigate(string page)
    spacing: 12
    property int tab: 0
    readonly property var items: gamingApi.items
    readonly property var pages: [["steam","proton"],["graphics"],["tuning","performance"]]
    readonly property bool installed: !!items.install_steam?.value
    Component.onCompleted: gamingApi.refresh()
    Connections {
        target: view.Window.window
        function onActiveChanged() {
            if (view.Window.active && !dialog.visible && !view.items.proton_ge?.available && view.installed)
                gamingApi.refresh()
        }
    }
    function ask(key,value,title,button,description) {
        dialog.key = key
        dialog.value = value
        dialog.heading = title
        dialog.button = button
        dialog.description = description
        dialog.open()
    }
    Flow {
        width: parent.width; spacing: 7
        PageTabs {
            model: ["Steam et Proton","Vulkan","Performances"]
            current: view.tab
            onSelected: position => view.tab = position
        }
        S.Button { text: gamingApi.busy ? "En cours…" : "Actualiser"; enabled: !gamingApi.busy; onClicked: gamingApi.refresh() }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: gamingApi.message; visible: !!text
    }
    Repeater {
        model: gamingApi.groups.filter(g => view.pages[view.tab].includes(g.id))
        Column {
            id: group
            required property var modelData
            width: parent.width; spacing: 8
            S.Title { text: group.modelData.title }
            S.Caption {
                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                text: group.modelData.description || ""; visible: !!text
            }
            S.Card {
                width: parent.width
                Repeater {
                    model: group.modelData.items.filter(i => i.level !== "hidden" && !(i.id === "install_steam" && view.installed))
                    Column {
                        id: entry
                        required property int index
                        required property var modelData
                        readonly property string key: modelData.id
                        readonly property var info: view.items[key] || ({})
                        readonly property bool toggle: modelData.type === "toggle"
                        readonly property bool action: modelData.type === "action"
                        readonly property bool choice: modelData.type === "choice"
                        readonly property bool launch: key === "steam" && view.installed
                        width: parent.width
                        Item {
                            width: parent.width; height: Math.max(60,labels.height + 24)
                            Rectangle { visible: entry.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                            Column {
                                id: labels
                                x: 16; width: controls.x - 26; anchors.verticalCenter: parent.verticalCenter; spacing: 4
                                S.Label {
                                    width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                    font.weight: Font.Medium
                                    text: entry.modelData.type === "info" ? entry.info.value || entry.modelData.title : entry.modelData.title
                                    color: ["error","warning"].includes(entry.info.health) ? S.Theme.warning : S.Theme.text
                                }
                                S.Caption {
                                    width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                    visible: !!text
                                    text: {
                                        const s = entry.info
                                        if (s.reason) return [s.reason,s.detail].filter(Boolean).join(" · ")
                                        if (entry.modelData.type === "list") return s.rows?.length ? "" : entry.modelData.empty || ""
                                        return [s.detail,entry.modelData.subtitle].filter(Boolean).join(" · ")
                                    }
                                }
                            }
                            Row {
                                id: controls
                                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                                enabled: !gamingApi.busy
                                S.Button {
                                    visible: entry.launch || ((entry.toggle || entry.action) && !!entry.info.available)
                                    text: entry.launch ? "Ouvrir Steam" : entry.toggle ? (entry.info.value ? "Désactiver" : "Activer") : entry.modelData.label || ""
                                    primary: entry.launch || entry.key === "install_steam"
                                    onClicked: {
                                        if (entry.launch) { gamingApi.launchSteam(); return }
                                        const off = entry.toggle && entry.info.value
                                        const note = off ? entry.modelData.confirm_off || "Désactiver ce réglage ?" :
                                            entry.modelData.confirm || entry.modelData.subtitle || ""
                                        view.ask(entry.key,entry.toggle ? (off ? "off" : "on") : "",entry.modelData.title,text,note)
                                    }
                                }
                                C.ComboBox {
                                    id: selector
                                    visible: entry.choice && !!entry.info.available
                                    width: Math.min(256,entry.width * 0.44); Accessible.name: entry.modelData.title
                                    readonly property var options: entry.info.options || entry.modelData.options || []
                                    model: options.map(o => o.label)
                                    currentIndex: options.findIndex(o => o.value === entry.info.value)
                                    onActivated: i => {
                                        const opt = options[i]
                                        view.ask(entry.key,opt.value,entry.modelData.title,"Appliquer",
                                            opt.label + "\n\n" + (entry.modelData.confirm || entry.modelData.subtitle || ""))
                                        currentIndex = Qt.binding(() => options.findIndex(o => o.value === entry.info.value))
                                    }
                                }
                            }
                        }
                        Repeater {
                            model: entry.info.rows || []
                            Item {
                                id: row
                                required property var modelData
                                readonly property var command: modelData.action
                                width: parent.width; height: Math.max(54,lines.height + 18)
                                Column {
                                    id: lines
                                    x: 24; width: parent.width - 48 - (act.visible ? act.width + 10 : 0); spacing: 4
                                    S.Label {
                                        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                        text: [row.modelData.title,row.modelData.value].filter(Boolean).join(" · ")
                                    }
                                    S.Caption {
                                        width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
                                        text: row.modelData.subtitle || ""; visible: !!text
                                    }
                                }
                                S.Button {
                                    id: act
                                    anchors.right: parent.right; anchors.rightMargin: 16
                                    visible: !!row.command; enabled: !gamingApi.busy
                                    text: row.command?.label || ""
                                    onClicked: {
                                        const a = row.command
                                        if (a.item === "precharge_set") gamingApi.apply(a.item,a.value)
                                        else view.ask(a.item,a.value,row.modelData.title,text,
                                            "Le dossier de cet outil sera supprimé. Les jeux qui l’utilisent devront choisir une autre version de Proton.\n\n" + row.modelData.subtitle)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    S.Button { visible: view.tab !== 2; text: view.tab === 0 ? "Manettes et périphériques" : "Pilotes et micrologiciels"; onClicked: view.navigate(view.tab === 0 ? "sobi" : "kudo") }
    S.Button { visible: !gamingApi.groups.length && !gamingApi.busy; text: "Ouvrir le module Jeux"; onClicked: centerApi.open("--module","gaming") }
    C.Dialog {
        id: dialog
        property string key
        property string value
        property string heading
        property string button
        property string description
        parent: T.Overlay.overlay
        title: button; modal: true; focus: true; width: 468
        onAccepted: gamingApi.apply(key,value)
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.heading; font.weight: Font.Medium; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            S.Label { width: parent.width; text: dialog.description; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: dialog.reject() }
                S.Button { text: dialog.button; onClicked: dialog.accept() }
            }
        }
    }
}
