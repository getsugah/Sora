import QtQuick
import QtQuick.Dialogs as D
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    spacing: 12
    property int tab: 0
    readonly property var items: backupApi.items
    readonly property var destination: items.destination || ({})
    readonly property var options: destination.options || []
    readonly property string current: destination.value || ""
    readonly property string location: options.find(o => o.value === current)?.label || current
    readonly property var restore: items.restore_all || ({})
    readonly property var copies: items.snapshots || ({})
    Component.onCompleted: backupApi.refresh()
    function ask(key,value,title,description,button) {
        dialog.key = key
        dialog.value = value
        dialog.title = title
        dialog.description = description
        dialog.button = button
        dialog.open()
    }
    Item {
        width: parent.width; height: Math.max(36,last.height)
        S.Title {
            id: last
            width: refresh.x - 12; anchors.verticalCenter: parent.verticalCenter; wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: "Dernière sauvegarde · " + (view.items.last?.value || "…")
            color: ["error","warning"].includes(view.items.last?.health) ? S.Theme.warning : S.Theme.text
        }
        S.Button {
            id: refresh
            anchors.right: parent.right; text: backupApi.busy ? "En cours…" : "Actualiser"
            enabled: !backupApi.busy; onClicked: backupApi.refresh()
        }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: [backupApi.message,backupApi.progress || view.items.last?.detail].filter(Boolean).join("\n")
        visible: !!text
    }
    Flow {
        width: parent.width; spacing: 8
        PageTabs {
            model: ["Sauvegarder","Restaurer","Options"]
            current: view.tab
            onSelected: position => view.tab = position
        }
    }
    component Toggle: Item {
        id: option
        required property string key
        required property string title
        required property string note
        readonly property var info: view.items[key] || ({})
        width: parent.width; height: Math.max(72,labels.height+24)
        Column {
            id: labels
            x: 16; width: action.x - 28; anchors.verticalCenter: parent.verticalCenter; spacing: 4
            S.Label { width: parent.width; wrapMode: Text.Wrap; text: option.title; font.weight: Font.Medium }
            S.Caption { width: parent.width; wrapMode: Text.Wrap; text: option.info.reason || option.note }
        }
        S.Button {
            id: action
            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
            enabled: !!option.info.available && !backupApi.busy
            text: option.info.value ? "Désactiver" : "Activer"
            onClicked: view.ask(option.key,option.info.value ? "off" : "on",option.title,
                option.info.value ? "Désactiver cette option pour les prochaines sauvegardes ?" : option.note,text)
        }
    }
    Column {
        visible: view.tab === 0; width: parent.width; spacing: 12
        S.Title { text: "Destination" }
        S.Card {
            width: parent.width
            Item {
                width: parent.width; height: target.height + 30
                Column {
                    id: target
                    x: 16; y: 15; width: parent.width - 32; spacing: 10
                    S.Label {
                        width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
                        text: view.destination.reason || view.destination.detail || "Recherche des disques…"
                        color: view.destination.health === "warning" ? S.Theme.warning : S.Theme.text
                    }
                    C.ComboBox {
                        id: disks
                        width: parent.width; visible: count > 0
                        Accessible.name: "Disque de sauvegarde"
                        enabled: !backupApi.busy && !!view.destination.available
                        model: view.options.map(o => o.label)
                        currentIndex: view.options.findIndex(o => o.value === view.current)
                        displayText: currentIndex < 0 ? "Choisir un disque…" : currentText
                        onActivated: i => {
                            const opt = view.options[i]
                            if (opt.value !== view.current)
                                view.ask("destination",opt.value,"Changer de destination ?",opt.label + "\nLes prochaines sauvegardes utiliseront ce disque.","Choisir")
                            currentIndex = Qt.binding(() => view.options.findIndex(o => o.value === view.current))
                        }
                    }
                    S.Button {
                        text: "Choisir un dossier…"; enabled: !backupApi.busy && !!view.items.destination
                        onClicked: picker.open()
                    }
                    S.Caption {
                        width: parent.width; wrapMode: Text.Wrap
                        text: "Choisissez un disque distinct ou un dossier réseau monté hors du dossier personnel."
                    }
                }
            }
        }
        S.Card {
            width: parent.width
            Toggle { key: "auto"; title: "Sauvegarde automatique"; note: "Une fois par jour lorsque la destination est disponible." }
        }
        S.Button {
            primary: true; text: "Sauvegarder maintenant"
            enabled: !!view.items.backup_now?.available && !backupApi.busy
            onClicked: view.ask("backup_now",view.current,"Sauvegarder le dossier personnel ?",
                view.location + "\n\n" + (view.destination.detail || "") +
                "\nLes copies au-delà de la limite de conservation seront supprimées. Sur un disque à copie unique, celle-ci sera synchronisée avec les fichiers actuels.","Sauvegarder")
        }
    }
    Column {
        visible: view.tab === 1; width: parent.width; spacing: 12
        S.Title { text: "Retrouver des fichiers" }
        S.Label {
            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
            text: view.copies.reason || (view.copies.rows?.length ? "Ouvrez une copie pour récupérer les fichiers de votre choix." : "Aucune sauvegarde disponible.")
        }
        S.Caption { width: parent.width; wrapMode: Text.Wrap; text: view.copies.detail || ""; visible: !!text }
        S.Card {
            width: parent.width
            Repeater {
                model: view.copies.rows || []
                Item {
                    id: copy
                    required property var modelData
                    required property int index
                    width: parent.width; height: Math.max(68,lines.height+24)
                    Rectangle { visible: copy.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                    Column {
                        id: lines
                        x: 16; width: openCopy.x - 28; anchors.verticalCenter: parent.verticalCenter; spacing: 4
                        S.Label { text: copy.modelData.title; textFormat: Text.PlainText }
                        S.Caption { width: parent.width; text: copy.modelData.subtitle || ""; textFormat: Text.PlainText; wrapMode: Text.Wrap }
                    }
                    S.Button {
                        id: openCopy
                        anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                        text: "Ouvrir"; enabled: !backupApi.busy && copy.modelData.action?.item === "open_folder"
                        onClicked: backupApi.apply("open_folder",copy.modelData.action.value)
                    }
                }
            }
        }
        S.Button {
            text: "Restaurer la dernière sauvegarde…"; enabled: !!view.restore.available && !backupApi.busy
            onClicked: view.ask("restore_all",view.current,"Restaurer le dossier personnel ?",
                view.location + "\n" + (view.restore.detail || "") +
                "\n\nLes fichiers manquants seront rétablis. Les fichiers locaux plus récents seront conservés. Les autres fichiers peuvent être remplacés par la copie.","Restaurer")
        }
    }
    Column {
        visible: view.tab === 2; width: parent.width; spacing: 12
        S.Title { text: "Conservation" }
        S.Card {
            width: parent.width
            S.SettingRow {
                first: true; label: "Sauvegardes conservées"
                C.ComboBox {
                    width: 108; Accessible.name: "Sauvegardes conservées"
                    model: Array.from({length:58},(_,i) => String(i+3))
                    enabled: !!view.items.keep?.available && !backupApi.busy
                    currentIndex: (view.items.keep?.value ?? 2)-3
                    onActivated: i => {
                        view.ask("keep",String(i+3),"Conserver " + (i+3) + " sauvegardes ?",
                            "À la prochaine sauvegarde, les copies datées les plus anciennes au-delà de cette limite seront supprimées.","Appliquer")
                        currentIndex = Qt.binding(() => (view.items.keep?.value ?? 2)-3)
                    }
                }
            }
        }
        S.Caption { width: parent.width; wrapMode: Text.Wrap; text: "Cette limite concerne les disques qui prennent en charge les copies datées." }
        S.Card {
            width: parent.width
            Toggle { key: "skip_cache"; title: "Ignorer les fichiers temporaires"; note: "Exclure les caches, la corbeille et les fichiers de compilation." }
        }
    }
    D.FolderDialog {
        id: picker
        title: "Dossier de sauvegarde"
        onAccepted: {
            const path = backupApi.localFolder(selectedFolder)
            if (path) view.ask("choose_folder",path,"Utiliser ce dossier ?",path + "\n\nLes prochaines sauvegardes seront enregistrées dans ce dossier.","Choisir")
            else backupApi.apply("choose_folder","")
        }
    }
    C.Dialog {
        id: dialog
        property string key
        property string value
        property string description
        property string button
        parent: T.Overlay.overlay
        modal: true; focus: true; width: 468
        onAccepted: backupApi.apply(key,value)
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.description; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: dialog.reject() }
                S.Button { text: dialog.button; onClicked: dialog.accept() }
            }
        }
    }
}
