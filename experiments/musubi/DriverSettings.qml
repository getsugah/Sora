import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    spacing: 12
    property int tab: 0
    readonly property var items: driverApi.items
    readonly property var specs: driverApi.specs
    readonly property var pages: [
        ["proposals","devices"],
        ["opencl","opencl_check","rocm","hip","ai"],
        ["origins","repo_firmware","repo_nonfree","repo_rpmfusion_free","repo_rpmfusion_nonfree","other_repos"]
    ]
    Component.onCompleted: driverApi.refresh()
    function ask(key,value,title,description) {
        dialog.key = key
        dialog.value = value
        dialog.heading = title
        dialog.description = description
        dialog.open()
    }
    function tone(health) {
        return health === "good" ? S.Theme.success :
            ["warning","error"].includes(health) ? S.Theme.warning : S.Theme.text
    }
    Item {
        width: parent.width; height: Math.max(36,summary.height)
        S.Title {
            id: summary
            width: refresh.x - 12; anchors.verticalCenter: parent.verticalCenter
            textFormat: Text.PlainText; wrapMode: Text.Wrap
            text: view.items.summary?.value || (driverApi.busy ? "Détection du matériel…" : "État des pilotes")
            color: view.tone(view.items.summary?.health)
        }
        S.Button {
            id: refresh
            anchors.right: parent.right; text: driverApi.busy ? "En cours…" : "Actualiser"
            enabled: !driverApi.busy; onClicked: driverApi.refresh()
        }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: driverApi.message || view.items.summary?.detail || ""; visible: !!text
    }
    Flow {
        width: parent.width; spacing: 8
        PageTabs {
            model: ["Matériel","Calcul GPU","Sources"]
            current: view.tab
            onSelected: position => view.tab = position
        }
    }
    Repeater {
        model: view.pages[view.tab].filter(k => !!view.specs[k])
        Column {
            id: group
            required property string modelData
            readonly property string key: modelData
            readonly property var spec: view.specs[key] || ({})
            readonly property var info: view.items[key] || ({})
            readonly property bool list: spec.type === "list"
            readonly property bool toggle: spec.type === "toggle"
            width: parent.width; spacing: 6
            S.Title {
                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                text: group.spec.title || ""
            }
            S.Card {
                width: parent.width
                Repeater {
                    model: group.list ? group.info.rows || [] : []
                    Item {
                        id: entry
                        required property var modelData
                        required property int index
                        readonly property var action: modelData.action
                        width: parent.width; height: Math.max(62,lines.height + 24)
                        Rectangle { visible: entry.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                        Column {
                            id: lines
                            x: 16; width: parent.width - 32 - (install.visible ? install.width + 12 : 0)
                            anchors.verticalCenter: parent.verticalCenter; spacing: 5
                            S.Label {
                                width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap; font.weight: Font.Medium
                                text: entry.modelData.title
                                color: ["error","warning"].includes(entry.modelData.health) ? S.Theme.warning : S.Theme.text
                            }
                            S.Caption {
                                width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
                                text: [entry.modelData.value,entry.modelData.subtitle].filter(Boolean).join(" · ")
                                visible: !!text
                            }
                        }
                        S.Button {
                            id: install
                            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                            visible: group.key === "proposals" && !!entry.action
                            enabled: !driverApi.busy && !!group.info.available
                            primary: true; text: entry.action?.label || "Installer"
                            onClicked: view.ask(entry.action.item,String(entry.action.value),entry.modelData.title,
                                [entry.modelData.subtitle,view.specs[entry.action.item]?.confirm].filter(Boolean).join("\n\n"))
                        }
                    }
                }
                Item {
                    visible: !group.list
                    width: parent.width; height: Math.max(64,description.height + 26)
                    S.Label {
                        id: description
                        x: 16; width: button.x - 28; anchors.verticalCenter: parent.verticalCenter
                        wrapMode: Text.Wrap; textFormat: Text.PlainText
                        text: [group.info.reason || group.info.detail,group.spec.subtitle].filter(Boolean).join("\n")
                    }
                    S.Button {
                        id: button
                        anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                        enabled: !driverApi.busy && (group.info.available ?? (group.key === "opencl_check"))
                        text: group.toggle ? (group.info.value ? "Désactiver" : "Activer") :
                            group.key === "hip" && group.info.value ? "Installées" : group.spec.label || ""
                        onClicked: {
                            if (group.key === "opencl_check") { driverApi.apply(group.key,""); return }
                            const off = group.toggle && group.info.value
                            const explanation = off ? group.spec.confirm_off || "Le pilote de calcul OpenCL sera désinstallé." :
                                group.spec.confirm || description.text
                            view.ask(group.key,group.toggle ? (off ? "off" : "on") : "",group.spec.title,explanation)
                        }
                    }
                }
            }
            S.Caption {
                width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
                text: group.info.reason || group.info.detail || (group.info.rows?.length ? "" : group.spec.empty || "")
                visible: group.list && !!text
            }
        }
    }
    S.Button {
        visible: !view.items.summary && !driverApi.busy
        text: "Ouvrir Kudo"; onClicked: centerApi.open("--module","kudo")
    }
    C.Dialog {
        id: dialog
        property string key
        property string value
        property string heading
        property string description
        parent: T.Overlay.overlay
        title: value === "off" ? "Désactiver" : value === "on" ? "Activer" : "Installer"
        modal: true; focus: true; width: 460
        onAccepted: driverApi.apply(key,value)
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.heading; font.weight: Font.Medium; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            S.Label { width: parent.width; text: dialog.description; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: dialog.reject() }
                S.Button { text: dialog.title; onClicked: dialog.accept() }
            }
        }
    }
}
