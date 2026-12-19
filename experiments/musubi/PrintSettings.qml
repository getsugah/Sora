import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    spacing: 12
    readonly property var items: printApi.items
    readonly property bool cups: !!items.cups?.value
    Component.onCompleted: printApi.refresh()
    function ask(key, value, label, detail) {
        dialog.key = key
        dialog.value = value
        dialog.title = label
        dialog.detail = detail
        dialog.open()
    }
    Item {
        width: parent.width; height: 34
        S.Title { anchors.verticalCenter: parent.verticalCenter; text: "Impression" }
        S.Button {
            anchors.right: parent.right; text: printApi.busy ? "En cours…" : "Actualiser"
            enabled: !printApi.busy; onClicked: printApi.refresh()
        }
    }
    S.Label {
        width: parent.width; text: printApi.message; visible: !!text
        wrapMode: Text.Wrap; textFormat: Text.PlainText
    }
    S.Button {
        visible: !view.items.cups && !printApi.busy
        text: "Ouvrir Inku"; onClicked: centerApi.open("--module","inku")
    }
    component Option: Item {
        id: option
        required property string key
        required property string title
        property string description: ""
        property string button: ""
        property bool first: false
        readonly property var stateInfo: view.items[key] || ({})
        width: parent.width; height: Math.max(66, labels.height + 24)
        Rectangle { visible: !option.first; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
        Column {
            id: labels
            x: 16; width: action.x - 30; spacing: 4; anchors.verticalCenter: parent.verticalCenter
            S.Label { width: parent.width; wrapMode: Text.Wrap; text: option.title; font.weight: Font.Medium }
            S.Caption {
                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                text: option.description || option.stateInfo.detail || option.stateInfo.reason || ""
                visible: !!text
            }
        }
        S.Button {
            id: action
            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
            enabled: !printApi.busy && !!option.stateInfo.available && !option.stateInfo.locked
            text: option.button || (option.stateInfo.value ? "Désactiver" : "Activer")
            onClicked: {
                if (option.key === "share_printers" && !option.stateInfo.value)
                    view.ask(option.key,"","Partager les imprimantes","Les autres ordinateurs du réseau local pourront imprimer ici.")
                else if (option.key === "cups" && option.stateInfo.value)
                    view.ask(option.key,"","Désactiver l’impression","L’impression sera indisponible sur cet ordinateur.")
                else printApi.apply(option.key,"")
            }
        }
    }
    component Device: Item {
        id: device
        required property var entry
        property bool installed: false
        readonly property var command: entry.action
        width: parent.width; height: Math.max(66, info.height + 24)
        Rectangle { x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
        Column {
            id: info
            x: 16; width: buttons.x - 30; spacing: 4; anchors.verticalCenter: parent.verticalCenter
            S.Label { width: parent.width; text: device.entry.title; textFormat: Text.PlainText; wrapMode: Text.Wrap; font.weight: Font.Medium }
            S.Caption {
                width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
                text: [device.entry.subtitle,device.entry.value].filter(Boolean).join(" · ")
            }
        }
        Row {
            id: buttons
            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
            spacing: 8; enabled: !printApi.busy
            S.Button {
                visible: device.installed && !!view.items.default_printer?.available && view.items.default_printer.value !== device.entry.title
                text: "Par défaut"; onClicked: printApi.apply("default_printer",device.entry.title)
            }
            S.Button {
                visible: !!device.command; text: device.command?.label || ""
                onClicked: {
                    if (device.installed) view.ask("test_page",device.command.value,"Imprimer une page de test",device.entry.title)
                    else printApi.apply("add_printer",device.command.value)
                }
            }
        }
    }
    S.Card {
        width: parent.width; visible: !!view.items.cups
        Option { first: true; key: "cups"; title: "Service d’impression"; description: stateInfo.detail || "Imprimantes USB et réseau avec CUPS" }
        Option { visible: view.cups; key: "discover"; title: "Imprimantes USB et réseau"; button: "Rechercher"
            description: view.items.printers?.rows?.length ? "Ajout sans pilote" : "Aucune imprimante installée" }
        Repeater {
            model: view.cups ? printApi.found : []
            Device { required property var modelData; entry: modelData }
        }
        Repeater {
            model: view.items.printers?.rows || []
            Device { required property var modelData; entry: modelData; installed: true }
        }
        Option { visible: view.cups; key: "browsed"; title: "Ajout automatique des imprimantes réseau" }
        Option { visible: view.cups; key: "share_printers"; title: "Partager mes imprimantes sur le réseau local" }
    }
    S.Title { visible: !!view.items.scan_support; text: "Numérisation" }
    S.Card {
        width: parent.width; visible: !!view.items.scan_support
        Option { first: true; visible: !stateInfo.value; key: "scan_support"; title: "Prise en charge des scanners"; button: "Installer" }
        Option { first: !!view.items.scan_support?.value; visible: !!stateInfo.available; key: "find_scanners"; title: "Scanners USB et réseau"; button: "Rechercher" }
    }
    S.Title { visible: !!view.items.hardware; text: "Pilotes" }
    S.Card {
        width: parent.width; visible: !!view.items.hardware
        Repeater {
            model: view.items.hardware?.rows || []
            Device { required property var modelData; entry: modelData }
        }
        Option { first: !view.items.hardware?.rows?.length; key: "drivers_brand"; title: "Pilotes du fabricant"; button: stateInfo.value ? "Installés" : "Installer" }
        Option { key: "drivers_generic"; title: "Pilotes génériques pour les anciens modèles"; button: stateInfo.value ? "Installés" : "Installer" }
    }
    C.Dialog {
        id: dialog
        property string key
        property string value
        property string detail
        parent: T.Overlay.overlay
        modal: true; focus: true; width: 440
        onAccepted: printApi.apply(key,value)
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.detail; textFormat: Text.PlainText; wrapMode: Text.Wrap }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: dialog.reject() }
                S.Button { text: "Confirmer"; onClicked: dialog.accept() }
            }
        }
    }
}
