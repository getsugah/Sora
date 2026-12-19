import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    signal showServices()
    spacing: 12
    property int tab: 0
    readonly property var dataSet: bootApi.items
    readonly property var sections: [
        [["boot_parts","Temps par étape"],["critical_chain","Étapes qui conditionnent le démarrage"],
         ["slowest","Services les plus longs"],["login_screen","Écran de connexion"],
         ["autologin","Connexion automatique"],["session_time","Ouverture de session"]],
        [["kernels","Noyaux installés"],["current_cmdline","Options du noyau en cours"],
         ["quiet","Démarrage silencieux"],["splash","Écran de démarrage animé"],["iommu","Virtualisation IOMMU"]],
        [["bootloader","Mode de démarrage"],["timeout","Durée du menu"],["default_entry","Sélection par défaut"],
         ["os_prober","Afficher les autres systèmes"],["entries","Entrées du menu"],["rules","Garanties de sécurité"]],
        [["boot_errors","Erreurs du démarrage actuel"],["previous_boot","Démarrage précédent"],
         ["previous_causes","Causes reconnues"],["previous_errors","Erreurs précédentes"],["keep_journal","Conserver le journal entre les démarrages"]]
    ]
    Component.onCompleted: bootApi.refresh()
    function ask(key,value,title,description) {
        dialog.key = key
        dialog.value = value
        dialog.title = title
        dialog.description = description
        dialog.open()
    }
    Item {
        width: parent.width; height: 36
        S.Title { anchors.verticalCenter: parent.verticalCenter; text: view.dataSet.boot_time?.value ? "Dernier démarrage · " + view.dataSet.boot_time.value : "Analyse du démarrage" }
        S.Button { anchors.right: parent.right; text: bootApi.busy ? "En cours…" : "Actualiser"; enabled: !bootApi.busy; onClicked: bootApi.refresh() }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: bootApi.message || (view.tab === 0 ? view.dataSet.boot_time?.detail || "" : "")
        visible: !!text
    }
    Flow {
        width: parent.width; spacing: 7
        PageTabs {
            model: ["Durée","Noyaux","Menu","Journal"]
            current: view.tab
            onSelected: position => view.tab = position
        }
    }
    Repeater {
        model: view.sections[view.tab]
        Column {
            id: section
            required property var modelData
            readonly property string key: modelData[0]
            readonly property var info: view.dataSet[key]
            readonly property bool toggle: ["os_prober","quiet","splash","iommu"].includes(key)
            readonly property bool choice: key === "timeout" || key === "default_entry"
            width: parent.width; visible: !!info; spacing: 6
            S.Title { text: section.modelData[1] }
            S.Card {
                width: parent.width
                Repeater {
                    model: section.info?.rows?.length ? section.info.rows : section.info ? [section.info] : []
                    Item {
                        id: entry
                        required property var modelData
                        required property int index
                        readonly property bool remove: modelData.action?.item === "remove_kernel"
                        readonly property bool meter: typeof modelData.meter === "number"
                        width: parent.width; height: Math.max(56, labels.height + 24)
                        Rectangle { visible: entry.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                        Column {
                            id: labels
                            x: 16; width: controls.x - 26; anchors.verticalCenter: parent.verticalCenter; spacing: 5
                            S.Label {
                                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText; font.weight: Font.Medium
                                color: ["error","warning"].includes(entry.modelData.health) ? S.Theme.warning : S.Theme.text
                                text: {
                                    const r = entry.modelData
                                    if (r.title) return [r.title,r.value].filter(Boolean).join("  ·  ")
                                    if (!r.available && r.reason) return r.reason
                                    if (section.choice) return section.key === "timeout" ? "Avant le lancement automatique" : "Système à démarrer"
                                    if (typeof r.value === "boolean") return r.value ? "Activé" : "Désactivé"
                                    return r.value || (r.rows ? "Aucune entrée" : "Indisponible")
                                }
                            }
                            Rectangle {
                                visible: entry.meter; width: parent.width; height: 5; radius: 2; color: S.Theme.line
                                Rectangle { width: parent.width * Math.min(1,Math.max(0,entry.modelData.meter || 0)); height: parent.height; radius: 2; color: S.Theme.accent }
                            }
                            S.Caption {
                                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                                text: entry.modelData.subtitle || (section.key === "current_cmdline" ? "" : entry.modelData.detail || "")
                                visible: !!text
                            }
                        }
                        Row {
                            id: controls
                            anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                            enabled: !bootApi.busy && !!section.info?.available
                            S.Button {
                                visible: entry.remove
                                text: "Supprimer"
                                onClicked: view.ask("remove_kernel",entry.modelData.action.value,"Supprimer cet ancien noyau ?",
                                    entry.modelData.title + "\nCette version ne sera plus disponible pour revenir en arrière.")
                            }
                            S.Button {
                                visible: section.toggle || (section.key === "keep_journal" && !!section.info?.available)
                                text: section.info?.value ? "Désactiver" : "Activer"
                                onClicked: view.ask(section.key,section.info.value ? "off" : "on",section.modelData[1],
                                    section.key === "os_prober" && !section.info.value
                                    ? "Musubi installera os-prober si nécessaire et examinera les autres disques en lecture seule. Certains systèmes peuvent échapper à la détection."
                                    : text + " ce réglage ?")
                            }
                            C.ComboBox {
                                id: selector
                                visible: section.choice && !!section.info?.available
                                width: 184; Accessible.name: section.modelData[1]
                                readonly property bool delay: section.key === "timeout"
                                model: !section.choice ? [] : delay ? Array.from({length:30},(_,i) => (i+1)+" s") : ["Premier du menu","Dernier utilisé"]
                                currentIndex: !section.choice ? -1 : delay ? Number(section.info?.value || 0)-1 : ["premier","dernier"].indexOf(section.info?.value)
                                onActivated: i => {
                                    const value = delay ? String(i+1) : ["premier","dernier"][i]
                                    view.ask(section.key,value,section.modelData[1],"Appliquer au prochain démarrage · " + model[i])
                                }
                                Connections {
                                    target: dialog
                                    function onClosed() {
                                        if (section.choice) selector.currentIndex = Qt.binding(() => selector.delay ? Number(section.info?.value || 0)-1 : ["premier","dernier"].indexOf(section.info?.value))
                                    }
                                }
                            }
                        }
                    }
                }
            }
            S.Caption {
                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                text: section.info?.rows?.length ? section.info.detail || "" : ""; visible: !!text
            }
            S.Button { visible: section.key === "slowest"; text: "Gérer les services"; onClicked: view.showServices() }
        }
    }
    S.Button { text: "Options avancées dans Hajime"; onClicked: centerApi.open("--module","hajime") }
    C.Dialog {
        id: dialog
        property string key
        property string value
        property string description
        parent: T.Overlay.overlay
        modal: true; focus: true; width: 448
        onAccepted: bootApi.apply(key,value)
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.description; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: dialog.reject() }
                S.Button { text: dialog.key === "remove_kernel" ? "Supprimer" : "Appliquer"; onClicked: dialog.accept() }
            }
        }
    }
}
