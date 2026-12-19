import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    spacing: 12
    property bool userScope: false
    property bool advanced: false
    readonly property var api: userScope ? sessionServices : systemServices
    readonly property var items: api.items
    readonly property var rows: (advanced ? items.all_services : items.services)?.rows || []
    readonly property var results: {
        const q = search.text.trim().toLowerCase().replace(/\.service$/, "")
        return rows.filter(r => (!q || (r.title + " " + r.subtitle).toLowerCase().includes(q))
            && (!filter.currentIndex || r.health === ["","good","error","neutral"][filter.currentIndex]))
    }
    function run(action, title) {
        if (["stop","restart","disable"].includes(action.item)) {
            dialog.action = action
            dialog.service = title
            dialog.open()
        } else api.apply(action.item,action.value)
    }
    Component.onCompleted: api.refresh()
    onUserScopeChanged: { search.text = ""; filter.currentIndex = 0; api.refresh() }
    Item {
        width: parent.width; height: 34
        Row {
            spacing: 8
            C.ComboBox {
                width: 144; Accessible.name: "Portée"
                model: ["Système","Ma session"]
                currentIndex: view.userScope ? 1 : 0
                onActivated: i => view.userScope = i === 1
            }
            C.ComboBox {
                width: 124; Accessible.name: "Vue"
                model: ["Simple","Avancé"]
                currentIndex: view.advanced ? 1 : 0
                onActivated: i => view.advanced = i === 1
            }
        }
        S.Button {
            anchors.right: parent.right; text: view.api.busy ? "En cours…" : "Actualiser"
            enabled: !view.api.busy; onClicked: view.api.refresh()
        }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: [view.items.summary?.value,view.items.summary?.detail].filter(Boolean).join("  ·  ")
        visible: !!text
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: view.api.message; visible: !!text
    }
    Row {
        width: parent.width; spacing: 10
        S.TextField { id: search; width: parent.width - filter.width - 10; placeholder: "Rechercher un service" }
        C.ComboBox {
            id: filter; width: 164; Accessible.name: "État"
            model: ["Tous les états","En marche","En échec","Inactifs"]
        }
    }
    S.Caption {
        width: parent.width; wrapMode: Text.Wrap
        text: view.results.length + " sur " + view.rows.length + (view.advanced
            ? "  ·  Les services protégés restent en lecture seule."
            : "  ·  La vue avancée donne accès au démarrage automatique.")
    }
    Rectangle {
        width: parent.width; radius: S.Theme.radiusCard; color: S.Theme.card
        height: Math.max(220, (view.Window.window?.height || 760) - 276 - (view.api.message ? 38 : 0))
        S.Label {
            anchors.centerIn: parent; visible: !list.count
            text: view.api.busy ? "Lecture des services…" : "Aucun service à afficher"
        }
        ListView {
            id: list
            anchors.fill: parent; anchors.margins: 5; clip: true
            boundsBehavior: Flickable.StopAtBounds
            C.ScrollBar.vertical: C.ScrollBar {}
            model: view.results
            onModelChanged: positionViewAtBeginning()
            delegate: Item {
                id: row
                required property var modelData
                required property int index
                property bool expanded: false
                readonly property var action: modelData.action
                readonly property var more: modelData.more || []
                width: list.width - 10
                height: Math.max(68, labels.height + 22) + (extra.visible ? 42 : 0)
                Rectangle { visible: row.index > 0; x: 10; width: parent.width - 20; height: 1; color: S.Theme.line }
                Rectangle {
                    x: 12; y: 22; width: 8; height: 8; radius: 4
                    color: row.modelData.health === "error" ? S.Theme.warning : row.modelData.health === "good" ? S.Theme.success : S.Theme.textDisabled
                }
                Column {
                    id: labels
                    x: 32; y: 12; spacing: 4; width: buttons.x - 44
                    S.Label {
                        width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap; font.weight: Font.Medium
                        text: row.modelData.title + (row.modelData.value ? "  ·  " + row.modelData.value : "")
                    }
                    S.Caption {
                        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                        text: row.modelData.subtitle || ""
                    }
                }
                Row {
                    id: buttons
                    anchors.right: parent.right; anchors.rightMargin: 8; y: 16; spacing: 6
                    S.Button {
                        visible: !!row.action; enabled: !view.api.busy
                        text: row.action?.label || ""
                        onClicked: view.run(row.action,row.modelData.title)
                    }
                    S.IconButton {
                        width: 32; height: 32; icon: "more"; name: "Options de " + row.modelData.title
                        visible: view.advanced && row.more.length > 0
                        onClicked: row.expanded = !row.expanded
                    }
                }
                Row {
                    id: extra
                    x: 32; y: parent.height - 42; spacing: 8
                    visible: row.expanded && view.advanced && row.more.length > 0
                    Repeater {
                        model: extra.visible ? row.more : []
                        S.Button {
                            required property var modelData
                            enabled: !view.api.busy; text: modelData.label
                            onClicked: view.run(modelData,row.modelData.title)
                        }
                    }
                }
            }
        }
    }
    C.Dialog {
        id: dialog
        property var action: ({})
        property string service
        parent: T.Overlay.overlay
        title: action.label || ""; modal: true; focus: true; width: 450
        onAccepted: view.api.apply(action.item,action.value)
        contentItem: Column {
            spacing: 16
            S.Label {
                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                text: dialog.service + "\n" + (dialog.action.value || "") + "\n\n" +
                    (dialog.action.item === "disable" ? "Le service ne sera plus lancé automatiquement. Son état actuel sera conservé."
                    : "Cette action peut interrompre les applications qui utilisent ce service.")
            }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: dialog.reject() }
                S.Button { text: "Confirmer"; onClicked: dialog.accept() }
            }
        }
    }
}
