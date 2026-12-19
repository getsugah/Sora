import QtQuick
import QtQuick.Dialogs as D
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    spacing: 12
    property int tab: 0
    readonly property var items: hashiApi.items
    readonly property bool active: !!items.active?.value
    readonly property var pending: hashiApi.pending
    property string recipient
    property string peer
    property string folderMode
    Component.onCompleted: hashiApi.refresh()
    Timer {
        interval: 3000; repeat: true
        running: view.active && view.Window.active && !hashiApi.busy && !dialog.visible && !picker.visible && !folder.visible
        onTriggered: hashiApi.refresh()
    }
    function ask(key,target,title,description,files) {
        dialog.key = key
        dialog.targetId = target
        dialog.title = title
        dialog.description = description
        dialog.files = files || []
        dialog.open()
    }
    function send(files) {
        if (!files.length) return
        ask("send",recipient,"Envoyer à " + peer + " ?", files.length + " élément(s)\n" + files.slice(0,5).join("\n") +
            (files.length > 5 ? "\n… et " + (files.length-5) + " autre(s)" : ""),files)
    }
    function choose(mode) { folderMode = mode; folder.open() }
    function run(action,row) {
        const key = action.item
        const target = String(action.value?.session ?? action.value)
        if (key === "send") {
            recipient = target
            peer = row.title
            if (pending.length) send(pending)
            else picker.open()
        } else if (key === "pair" || key === "pair_refuse") hashiApi.apply(key,target,[])
        else ask(key,target,action.label,row.title + "\n\n" + ({
            pair_accept:"Confirmez uniquement si les deux écrans affichent le même code.",
            revoke:"Cet ordinateur perdra l’accès à vos partages et ne pourra plus vous envoyer de fichiers.",
            share_remove:"Les fichiers resteront sur cet ordinateur.",
            cancel:"Interrompre ce transfert ?"
        })[key])
    }
    S.Card {
        width: parent.width
        Item {
            width: parent.width; height: Math.max(80,status.height+28)
            Column {
                id: status
                x: 16; width: toggle.x-30; spacing: 5; anchors.verticalCenter: parent.verticalCenter
                S.Title { text: view.active ? "Hashi · Activé" : "Hashi" }
                S.Caption {
                    width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                    text: view.active ? view.items.active.detail || "" : "Échangez des fichiers sur le réseau local. L’activation lance aussi Hashi à chaque ouverture de session."
                }
            }
            S.Button {
                id: toggle
                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                text: view.active ? "Désactiver" : "Activer"; primary: !view.active
                enabled: !hashiApi.busy && !!view.items.active?.available
                onClicked: {
                    if (view.active) view.ask("active","off","Désactiver Hashi ?","Les transferts seront interrompus. Vos partages et le menu Envoyer à de Hashi seront désactivés.")
                    else hashiApi.apply("active","on",[])
                }
            }
        }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: hashiApi.message; visible: !!text
    }
    Item {
        width: parent.width; height: Math.max(36,selection.height); visible: view.pending.length > 0
        S.Label {
            id: selection; width: clear.x - 12; wrapMode: Text.Wrap; textFormat: Text.PlainText
            text: view.pending.length + " élément(s) à envoyer · " + (view.pending[0] || "")
        }
        S.Button { id: clear; anchors.right: parent.right; text: "Retirer la sélection"; enabled: !hashiApi.busy; onClicked: hashiApi.clearFiles() }
    }
    Column {
        visible: !view.active; width: parent.width; spacing: 8
        S.Title { text: "Premier transfert" }
        S.Label {
            width: parent.width; wrapMode: Text.Wrap
            text: "Activez Hashi sur les deux ordinateurs. Choisissez l’autre appareil, puis comparez les codes affichés avant de confirmer l’association."
        }
        S.Button { text: "Actualiser"; enabled: !hashiApi.busy; onClicked: hashiApi.refresh() }
    }
    component Group: Column {
        id: group
        required property string key
        required property string title
        property string empty: ""
        readonly property var rows: view.items[key]?.rows || []
        width: parent.width; spacing: 8
        S.Title { text: group.title }
        S.Caption { visible: !group.rows.length; width: parent.width; wrapMode: Text.Wrap; text: view.items[group.key]?.reason || group.empty }
        S.Card {
            width: parent.width
            Repeater {
                model: group.rows
                Item {
                    id: entry
                    required property var modelData
                    required property int index
                    width: parent.width; height: content.height + 26
                    Rectangle { visible: entry.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                    Column {
                        id: content
                        x: 16; y: 12; width: parent.width - 32; spacing: 6
                        S.Label {
                            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText; font.weight: Font.Medium
                            text: [entry.modelData.title,entry.modelData.value].filter(Boolean).join(" · ")
                            color: ["error","warning"].includes(entry.modelData.health) ? S.Theme.warning : S.Theme.text
                        }
                        S.Caption {
                            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                            text: entry.modelData.subtitle || ""; visible: !!text
                        }
                        Flow {
                            width: parent.width; spacing: 8; enabled: !hashiApi.busy
                            Repeater {
                                model: [entry.modelData.action].concat(entry.modelData.more || []).filter(Boolean)
                                S.Button {
                                    required property var modelData
                                    text: modelData.item === "send" && view.pending.length ? "Envoyer la sélection" : modelData.label
                                    primary: ["send","pair"].includes(modelData.item)
                                    onClicked: view.run(modelData,entry.modelData)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    Group { visible: view.active && rows.length > 0; key: "requests"; title: "Demandes d’association" }
    Flow {
        width: parent.width; spacing: 6; visible: view.active
        PageTabs {
            model: ["Ordinateurs","Dossiers","Transferts"]
            current: view.tab
            onSelected: position => view.tab = position
        }
        S.Button { text: "Actualiser"; enabled: !hashiApi.busy; onClicked: hashiApi.refresh() }
    }
    Column {
        width: parent.width; visible: view.active && view.tab === 0; spacing: 12
        Group { key: "trusted"; title: "Ordinateurs de confiance"; empty: "Associez un ordinateur pour lui envoyer des fichiers." }
        Group { key: "nearby"; title: "À proximité"; empty: "Activez Hashi sur un autre ordinateur du même réseau." }
        S.Button { text: "Vérifier le réseau et le pare-feu"; enabled: !hashiApi.busy && !!view.items.diagnostic?.available; onClicked: hashiApi.apply("diagnostic","",[]) }
    }
    Column {
        width: parent.width; visible: view.active && view.tab === 1; spacing: 12
        S.Title { text: "Fichiers reçus" }
        S.Caption { width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText; text: view.items.inbox?.detail || "" }
        Row {
            spacing: 8; enabled: !hashiApi.busy && !!view.items.inbox?.available
            S.Button { text: "Ouvrir"; onClicked: hashiApi.apply("inbox","",[]) }
            S.Button { text: "Changer de dossier…"; onClicked: view.choose("set_inbox") }
        }
        Group { key: "shares"; title: "Mes dossiers partagés"; empty: "Aucun dossier partagé" }
        S.Button { text: "Partager un dossier…"; enabled: !hashiApi.busy && !!view.items.share_add?.available; onClicked: view.choose("share_add") }
    }
    Group { visible: view.active && view.tab === 2; key: "transfers"; title: "Envois et réceptions"; empty: "Aucun transfert récent" }
    D.FileDialog {
        id: picker
        title: "Fichiers à envoyer à " + view.peer
        fileMode: D.FileDialog.OpenFiles
        onAccepted: view.send(hashiApi.paths(selectedFiles))
    }
    D.FolderDialog {
        id: folder
        title: view.folderMode === "share_add" ? "Dossier à partager" : "Dossier de réception"
        onAccepted: {
            const paths = hashiApi.paths([selectedFolder])
            if (paths.length) view.ask(view.folderMode,paths[0],title,paths[0] + "\n\n" + (view.folderMode === "share_add"
                ? "Tous vos ordinateurs de confiance pourront lire ce dossier." : "Les prochains fichiers reçus seront enregistrés ici."))
        }
    }
    C.Dialog {
        id: dialog
        property string key
        property string targetId
        property string description
        property var files: []
        parent: T.Overlay.overlay
        modal: true; focus: true; width: 460
        onAccepted: {
            hashiApi.apply(key,targetId,files)
            if (key === "send" && hashiApi.busy) view.tab = 2
        }
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.description; wrapMode: Text.Wrap; textFormat: Text.PlainText; maximumLineCount: 12; elide: Text.ElideMiddle }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Retour"; onClicked: dialog.reject() }
                S.Button { text: dialog.key === "send" ? "Envoyer" : "Confirmer"; onClicked: dialog.accept() }
            }
        }
    }
}
