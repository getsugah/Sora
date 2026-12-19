import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    signal navigate(string page)
    spacing: 12
    property int tab: 0
    readonly property var items: maintenanceApi.items
    readonly property var pages: [["health"],["updates"],["upkeep","cleanup"],["memory"]]
    readonly property var warnings: ({
        clean_packages:"Supprimer les copies des paquets téléchargés ? Les logiciels installés seront conservés.",
        vacuum_journal:"Supprimer les anciens journaux archivés pour limiter leur taille à 200 Mo ? Ces entrées seront perdues.",
        clean_thumbnails:"Supprimer les miniatures en cache ? Elles seront recréées à la demande.",
        restart_unit:"Le redémarrage peut interrompre les applications qui utilisent ce service.",
        ramdisk_size:"Vérifiez que les fichiers importants du dossier temporaire ont été sauvegardés avant le redimensionnement."
    })
    Component.onCompleted: maintenanceApi.refresh()
    function ask(key,value,title,button,text) {
        dialog.key = key
        dialog.value = value
        dialog.heading = title
        dialog.button = button
        dialog.description = text
        dialog.open()
    }
    Flow {
        width: parent.width; spacing: 7
        PageTabs {
            model: ["Santé","Mises à jour","Entretien","Mémoire"]
            current: view.tab
            onSelected: position => view.tab = position
        }
        S.Button { text: maintenanceApi.busy ? "En cours…" : "Actualiser"; enabled: !maintenanceApi.busy; onClicked: maintenanceApi.refresh() }
    }
    S.Label {
        width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
        text: view.items.check_updates?.detail || ""; visible: !!text; color: S.Theme.warning
    }
    S.Label {
        id: result
        property bool expanded: false
        width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
        text: maintenanceApi.message; visible: !!text
        onTextChanged: expanded = false
        maximumLineCount: expanded ? 10000 : 5
        elide: Text.ElideRight
    }
    S.Button { visible: result.truncated || result.expanded; text: result.expanded ? "Réduire" : "Voir le détail"; onClicked: result.expanded = !result.expanded }
    Repeater {
        model: maintenanceApi.groups.filter(g => view.pages[view.tab].includes(g.id))
        Column {
            id: group
            required property var modelData
            width: parent.width; spacing: 8
            S.Title { text: group.modelData.title }
            S.Card {
                width: parent.width
                Repeater {
                    model: group.modelData.items.filter(i => i.level !== "hidden" && i.id !== "restart_unit")
                    Column {
                        id: entry
                        required property int index
                        required property var modelData
                        readonly property string key: modelData.id
                        readonly property var info: view.items[key] || ({})
                        readonly property bool toggle: modelData.type === "toggle"
                        readonly property bool action: modelData.type === "action"
                        readonly property bool choice: modelData.type === "choice"
                        readonly property bool number: modelData.type === "number"
                        readonly property bool available: info.available ?? (key === "report" || key === "install_updates")
                        width: parent.width
                        Item {
                            width: parent.width; height: Math.max(62,labels.height + 24)
                            Rectangle { visible: entry.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                            Column {
                                id: labels
                                x: 16; width: controls.x - 26; anchors.verticalCenter: parent.verticalCenter; spacing: 4
                                S.Label {
                                    width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                    font.weight: Font.Medium; text: entry.modelData.title
                                    color: ["error","warning"].includes(entry.info.health) ? S.Theme.warning : S.Theme.text
                                }
                                S.Caption {
                                    width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                    visible: !!text
                                    text: {
                                        const s = entry.info
                                        if (s.reason) return s.reason
                                        if (entry.modelData.type === "info") return s.detail || String(s.value ?? "")
                                        if (entry.modelData.type === "list") return s.rows?.length ? "" : entry.modelData.empty || ""
                                        return [entry.key === "check_updates" ? "" : s.detail,entry.modelData.subtitle].filter(Boolean).join(" · ")
                                    }
                                }
                            }
                            Row {
                                id: controls
                                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                                enabled: !maintenanceApi.busy && entry.available
                                S.Button {
                                    visible: entry.toggle || entry.action
                                    text: entry.toggle ? (entry.info.value ? "Désactiver" : "Activer") : entry.modelData.label || ""
                                    onClicked: {
                                        const k = entry.key
                                        if (k === "check_updates" || k === "report") { maintenanceApi.apply(k,""); return }
                                        const off = entry.toggle && entry.info.value
                                        const message = (off ? entry.modelData.confirm_off : entry.modelData.confirm) ||
                                            view.warnings[k] || entry.modelData.subtitle || ""
                                        view.ask(k,entry.toggle ? (off ? "off" : "on") : "",entry.modelData.title,text,message)
                                    }
                                }
                                C.ComboBox {
                                    id: selector
                                    visible: (entry.number || entry.choice) && entry.available
                                    width: 194; Accessible.name: entry.modelData.title
                                    readonly property var options: {
                                        const s = entry.modelData
                                        if (entry.choice) return s.options || []
                                        if (!entry.number || !s.step) return []
                                        const result = []
                                        for (let n=s.min; n<=s.max && result.length<256; n+=s.step)
                                            result.push({label:String(n)+" "+(s.unit || ""),value:n})
                                        return result
                                    }
                                    model: options.map(o => o.label)
                                    currentIndex: options.findIndex(o => o.value === entry.info.value)
                                    displayText: currentIndex < 0 ? String(entry.info.value ?? "") : currentText
                                    onActivated: i => {
                                        const opt = options[i]
                                        view.ask(entry.key,String(opt.value),entry.modelData.title,"Appliquer",
                                            "Nouvelle valeur · " + opt.label + "\n" + (view.warnings[entry.key] || entry.modelData.subtitle || ""))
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
                                width: parent.width; height: details.height + 20
                                Column {
                                    id: details
                                    x: 24; width: parent.width - 48 - (restart.visible ? restart.width + 10 : 0); spacing: 4
                                    S.Label {
                                        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                        text: [row.modelData.title,row.modelData.value].filter(Boolean).join(" · ")
                                    }
                                    Rectangle {
                                        visible: typeof row.modelData.meter === "number"
                                        width: parent.width; height: 5; radius: 2; color: S.Theme.line
                                        Rectangle { height: parent.height; width: parent.width * Math.min(1,Math.max(0,row.modelData.meter || 0)); color: S.Theme.accent; radius: 2 }
                                    }
                                    S.Caption {
                                        width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
                                        text: row.modelData.subtitle || ""; visible: !!text
                                    }
                                }
                                S.Button {
                                    id: restart
                                    anchors.right: parent.right; anchors.rightMargin: 16
                                    visible: row.modelData.action?.item === "restart_unit"; enabled: !maintenanceApi.busy
                                    text: "Redémarrer"
                                    onClicked: view.ask("restart_unit",row.modelData.action.value,row.modelData.title,text,view.warnings.restart_unit)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    Flow {
        width: parent.width; spacing: 8; visible: view.tab === 0
        Repeater {
            model: [["État des disques","kura"],["Services","services"],["Journal du démarrage","hajime"]]
            S.Button { required property var modelData; text: modelData[0]; onClicked: view.navigate(modelData[1]) }
        }
    }
    S.Button { visible: !maintenanceApi.groups.length && !maintenanceApi.busy; text: "Ouvrir Mamori"; onClicked: centerApi.open("--module","mamori") }
    C.Dialog {
        id: dialog
        property string key
        property string value
        property string heading
        property string button
        property string description
        parent: T.Overlay.overlay
        title: heading; modal: true; focus: true; width: 472
        onAccepted: maintenanceApi.apply(key,value)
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
