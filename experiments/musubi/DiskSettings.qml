import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    spacing: 14
    readonly property var dataSet: diskApi.items
    readonly property var health: dataSet.health || ({})
    readonly property var smart: dataSet.smartd || ({})
    property bool details: false
    Component.onCompleted: diskApi.refresh()

    Item {
        width: parent.width; height: 36
        S.Title {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - 155; elide: Text.ElideRight
            text: view.health.value || "État des disques"
            color: ["warning","bad","error"].includes(view.health.health) ? S.Theme.warning : S.Theme.text
        }
        S.Button {
            anchors.right: parent.right; text: diskApi.busy ? "En cours…" : "Actualiser"
            enabled: !diskApi.busy; onClicked: diskApi.refresh()
        }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: view.health.detail || ""; visible: !!text
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: diskApi.message; visible: !!text
    }
    S.Button {
        visible: !diskApi.busy && !view.dataSet.disks
        text: "Ouvrir Kura"; onClicked: centerApi.open("--module","kura")
    }
    component Group: Column {
        id: group
        required property var section
        property string title: ""
        property string emptyText: ""
        width: parent.width; spacing: 8; visible: !!section
        S.Title { text: group.title; visible: !!text }
        S.Card {
            width: parent.width
            Repeater {
                model: group.section?.rows || []
                Item {
                    id: row
                    required property var modelData
                    required property int index
                    readonly property var action: modelData.action || (modelData.more || [])[0]
                    width: parent.width; height: Math.max(70, labels.height + 28)
                    Rectangle { x: 16; width: parent.width - 32; height: 1; color: S.Theme.line; visible: row.index > 0 }
                    Column {
                        id: labels
                        x: 16; width: parent.width - 32 - (act.visible ? act.width + 16 : 0)
                        anchors.verticalCenter: parent.verticalCenter; spacing: 5
                        S.Label {
                            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText; font.weight: Font.Medium
                            text: row.modelData.title + (row.modelData.value ? "  ·  " + row.modelData.value : "")
                        }
                        S.Caption {
                            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                            text: row.modelData.subtitle || ""; visible: !!text
                            color: ["warning","bad","error"].includes(row.modelData.health) ? S.Theme.warning : S.Theme.textSecondary
                        }
                    }
                    S.Button {
                        id: act
                        anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                        visible: !!row.action && group.section.available
                        text: row.action?.label || ""; enabled: !diskApi.busy
                        onClicked: confirm.ask(row.action, row.modelData.title + "\n" + row.modelData.subtitle)
                    }
                }
            }
        }
        S.Caption {
            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
            text: group.section?.detail || (group.section?.rows?.length ? "" : group.emptyText)
            visible: !!text
        }
    }
    Group { section: view.dataSet.disks }
    Group { section: view.dataSet.mounts; title: "Montage au démarrage"; emptyText: "Aucune partition de données disponible" }
    S.Title { visible: !!view.dataSet.smartd; text: "Entretien" }
    S.Card {
        width: parent.width; visible: !!view.dataSet.smartd
        S.SettingRow {
            first: true; label: "Surveillance SMART"
            S.Button {
                text: view.smart.value ? "Désactiver" : "Activer"
                enabled: !!view.smart.available && !diskApi.busy
                onClicked: confirm.ask({item:"smartd", value:view.smart.value ? "off" : "on", label:text},
                    view.smart.value ? "Arrêter la surveillance permanente des disques ?" : "Activer la surveillance permanente et installer smartmontools si nécessaire ?")
            }
        }
        S.SettingRow {
            label: "Entretien des SSD (TRIM)"
            S.Label { text: view.dataSet.trim?.value || "Indisponible" }
        }
    }
    S.Button {
        visible: !!view.dataSet.usage
        text: view.details ? "Masquer les détails" : "Écritures et arrêts brutaux"
        onClicked: view.details = !view.details
    }
    Group { section: view.details ? view.dataSet.usage : null }
    C.Dialog {
        id: confirm
        property var action: ({})
        property string description
        function ask(a, text) { action = a; description = text; open() }
        parent: T.Overlay.overlay
        title: action.label || ""; modal: true; focus: true; width: 460
        onAccepted: diskApi.apply(action.item, action.value)
        contentItem: Column {
            spacing: 16
            S.Label {
                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                text: confirm.description + (confirm.action.item === "mount_on" ? "\n\nLa partition sera montée maintenant et à chaque démarrage." :
                    confirm.action.item === "mount_off" ? "\n\nLa partition sera démontée et retirée du démarrage." : "")
            }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: confirm.reject() }
                S.Button { text: confirm.action.label || ""; onClicked: confirm.accept() }
            }
        }
    }
}
