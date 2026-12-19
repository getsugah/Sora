import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

// Outils : profils, historique, modules et versions de Musubi.
Column {
    id: view
    property string section
    spacing: 12
    readonly property bool ready: !toolsApi.busy
    Component.onCompleted: toolsApi.refresh()
    function moduleName(id) {
        const found = toolsApi.modules.find(m => m.manifest.id === id)
        return found ? found.manifest.title : id
    }
    function shown(value) {
        if (value === true) return "activé"
        if (value === false) return "désactivé"
        if (value === null || value === undefined) return "—"
        return typeof value === "object" ? JSON.stringify(value) : String(value).replace(/^(\d+)\.(\d+)$/,"$1,$2")
    }
    function ago(seconds) {
        const date = new Date(seconds * 1000), min = Math.floor((Date.now() - date) / 60000)
        if (min < 1) return "à l’instant"
        if (min < 60) return "il y a " + min + " min"
        if (min < 1440) return "il y a " + Math.floor(min / 60) + " h"
        return date.toLocaleString(Qt.locale("fr_FR"),"d MMMM yyyy 'à' HH:mm")
    }
    function ask(title,text,button,danger,action) {
        dialog.title = title
        dialog.description = text
        dialog.button = button
        dialog.danger = danger
        dialog.action = action
        dialog.open()
    }
    component Entry: Item {
        id: entry
        property bool first: false
        property string label
        property string detail
        property string badge
        property color badgeInk: S.Theme.textSecondary
        default property alias controls: buttons.data
        width: parent.width; height: Math.max(58,labels.height + 22)
        Rectangle { visible: !entry.first; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
        Column {
            id: labels
            x: 16; width: side.x - 26; anchors.verticalCenter: parent.verticalCenter; spacing: 4
            S.Label { width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText; font.weight: Font.Medium; text: entry.label }
            S.Caption { width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText; text: entry.detail; visible: !!text }
        }
        Row {
            id: side
            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; spacing: 10
            S.Caption { anchors.verticalCenter: parent.verticalCenter; text: entry.badge; color: entry.badgeInk; visible: !!text }
            Row { id: buttons; spacing: 8; enabled: view.ready }
        }
    }
    S.Label {
        width: parent.width; textFormat: Text.PlainText; wrapMode: Text.Wrap
        text: toolsApi.message; visible: !!text
    }
    S.Label { visible: !toolsApi.loaded && !toolsApi.message; text: "Lecture…"; color: S.Theme.textSecondary }

    // Profils
    Repeater {
        model: view.section === "profiles" ? toolsApi.profiles : []
        Column {
            id: profile
            required property var modelData
            width: parent.width; spacing: 8
            Item {
                width: parent.width; height: Math.max(heading.height,apply.height)
                Column {
                    id: heading
                    width: apply.x - 12; spacing: 4
                    S.Title { width: parent.width; text: profile.modelData.name }
                    S.Caption { width: parent.width; wrapMode: Text.Wrap; text: profile.modelData.summary || "" }
                }
                S.Button {
                    id: apply
                    anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                    text: "Appliquer"; enabled: view.ready
                    Accessible.name: "Appliquer le profil " + profile.modelData.name
                    onClicked: view.ask("Appliquer le profil « " + profile.modelData.name + " » ?",
                        profile.modelData.settings.map(s => "• " + (s.why || s.item) + " (" + s.value + ")").join("\n")
                            + "\n\nChaque réglage pourra être annulé dans l’historique.","Appliquer",false,
                        () => toolsApi.applyProfile(profile.modelData.id))
                }
            }
            S.Card {
                width: parent.width
                Repeater {
                    model: profile.modelData.settings
                    Entry {
                        required property int index
                        required property var modelData
                        first: index === 0
                        label: modelData.why || modelData.item
                        detail: view.moduleName(modelData.module)
                            + (toolsApi.hidden.includes(modelData.module) ? " · module masqué ou absent" : "")
                        badge: modelData.value
                    }
                }
            }
        }
    }

    // Historique
    S.Label {
        visible: view.section === "history" && toolsApi.loaded && !toolsApi.history.length
        text: "Aucune modification"
    }
    S.Card {
        width: parent.width; visible: view.section === "history" && toolsApi.history.length > 0
        Repeater {
            model: view.section === "history" ? toolsApi.history : []
            Entry {
                required property int index
                required property var modelData
                readonly property bool reversal: modelData.operation === "undo"
                first: index === 0
                label: (reversal ? "Annulation · " : "") + modelData.title
                    + (modelData.operation === "run" ? "" : " : " + view.shown(modelData.value))
                detail: [view.ago(modelData.time),view.moduleName(modelData.module),
                         modelData.scope === "user" ? "réglage personnel" : "",reversal ? "" : modelData.group || "",
                         modelData.ok ? "" : modelData.message].filter(Boolean).join(" · ")
                badge: !modelData.ok ? "Échec" : modelData.undone ? "Annulé" : modelData.operation === "run" ? "Lancé" : "Appliqué"
                badgeInk: modelData.ok ? S.Theme.textSecondary : S.Theme.warning
                S.Button {
                    visible: toolsApi.undoable(modelData)
                    text: "Annuler"
                    Accessible.name: "Annuler " + modelData.title
                    onClicked: view.ask("Annuler cette modification ?",
                        "« " + modelData.title + " » reviendra à : " + view.shown(modelData.previous) + ".",
                        "Annuler la modification",false,() => toolsApi.undo(modelData.id))
                }
            }
        }
    }

    // Modules
    S.Card {
        width: parent.width; visible: view.section === "modules" && toolsApi.modules.length > 0
        Repeater {
            model: view.section === "modules" ? toolsApi.modules : []
            Entry {
                id: module
                required property int index
                required property var modelData
                readonly property var info: modelData.manifest
                readonly property bool installed: modelData.status === "installed"
                first: index === 0
                label: info.title
                detail: [info.name,info.summary,modelData.broken || ""].filter(Boolean).join(" · ")
                badge: modelData.status === "available" ? "Non installé" : modelData.status === "disabled" ? "Masqué"
                    : modelData.broken ? "En panne" : info.app && !modelData.app_path ? "Application absente" : ""
                badgeInk: installed && badge ? S.Theme.warning : S.Theme.textSecondary
                S.Button {
                    text: module.installed ? "Masquer" : module.modelData.status === "disabled" ? "Afficher" : "Installer"
                    Accessible.name: text + " " + module.info.title
                    onClicked: toolsApi.module(module.installed ? "disable" : module.modelData.status === "disabled" ? "enable" : "install",module.info.id)
                }
                S.Button {
                    visible: module.installed && !!module.modelData.reinstallable
                    text: "Désinstaller"
                    Accessible.name: text + " " + module.info.title
                    onClicked: view.ask("Désinstaller « " + module.info.title + " » ?",
                        "Le module disparaît de Musubi. Les réglages déjà appliqués restent en place. Il pourra être réinstallé depuis cette page.",
                        "Désinstaller",true,() => toolsApi.module("remove",module.info.id))
                }
            }
        }
    }

    // À propos
    S.Card {
        width: parent.width; visible: view.section === "about"
        Repeater {
            model: {
                const lines = toolsApi.version.split("\n").map(l => l.trim())
                const read = name => (lines.find(l => l.startsWith(name + " ")) || "").slice(name.length + 1)
                return [["Musubi",read("musubictl") || "—"],["Moteur système",read("musubid") || "—"],
                        ["Système",machine.os],["Licence","GPL 3.0"]]
            }
            Entry {
                required property int index
                required property var modelData
                first: index === 0; label: modelData[0]; badge: modelData[1]
            }
        }
    }
    S.Button { text: toolsApi.busy ? "En cours…" : "Actualiser"; enabled: view.ready; onClicked: toolsApi.refresh() }

    C.Dialog {
        id: dialog
        property string description
        property string button
        property bool danger
        property var action
        parent: T.Overlay.overlay
        modal: true; focus: true; width: 472
        onAccepted: action()
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.description; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Fermer"; onClicked: dialog.reject() }
                S.Button { text: dialog.button; primary: !dialog.danger; onClicked: dialog.accept() }
            }
        }
    }
}
