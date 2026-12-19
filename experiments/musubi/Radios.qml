import QtQuick
import QtQuick.Templates as T
import Sora.UI as S
import Sora.Controls as C

Column {
    id: view
    required property bool wifi
    signal switchPage(string id)
    spacing: 14
    readonly property var state: centerApi.state
    readonly property var hw: state.hardware || ({})
    readonly property bool present: !!(wifi ? hw.wifi : hw.bt)
    readonly property bool powered: present && !!(wifi ? hw.wifiOn : hw.btOn)
    readonly property bool locked: !!state.busy || !!state.remaining || centerApi.pending
    readonly property var saved: (wifi ? hw.networks : hw.paired) || []
    readonly property var found: (wifi ? hw.available : hw.nearby) || []
    readonly property string radio: wifi ? "Wi-Fi" : "Bluetooth"
    property bool refreshed: false
    property string progress: ""
    function run(command, status) {
        if (locked) return
        progress = status
        centerApi.request(command)
    }
    function refresh() {
        refreshed = true
        run({key:"refresh"}, "Actualisation…")
    }
    // À la première ouverture le shell peut ne pas avoir encore interrogé le matériel.
    Timer {
        interval: 50
        running: !view.refreshed && !view.locked && view.state.hardware !== undefined
        onTriggered: view.refresh()
    }
    Row {
        width: parent.width; spacing: 10
        S.Segmented {
            name: "Connexions"; options: ["Réseau", "Bluetooth"]; segmentWidth: 105
            currentIndex: view.wifi ? 0 : 1
            onActivated: index => view.switchPage(index === 0 ? "connections" : "bluetooth")
        }
        S.Button { text: "Actualiser"; enabled: !view.locked; onClicked: view.refresh() }
    }
    S.Card {
        width: parent.width
        S.SettingRow {
            first: true; visible: view.wifi
            label: "Ethernet"
            description: !view.hw.nm ? "NetworkManager indisponible" : view.hw.wired ? "Connecté" : "Déconnecté"
        }
        S.SettingRow {
            first: !view.wifi; label: view.radio
            description: !view.present ? "Aucun adaptateur détecté" : view.powered ? "Activé" : "Désactivé"
            C.Switch {
                visible: view.present; enabled: !view.locked
                Accessible.name: view.radio
                checked: view.powered
                onToggled: view.run({key:"radio", wifi:view.wifi, value:checked}, "Modification en cours…")
            }
        }
    }
    S.Label {
        width: parent.width; visible: !!text; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: view.state.remaining ? "Confirmation d’affichage en attente." :
              view.state.busy ? view.progress || "Opération en cours…" : view.state.message || ""
    }
    component DeviceRow: Rectangle {
        id: item
        required property int index
        required property var modelData
        required property bool known
        readonly property string title: known || !view.wifi ? modelData.name : modelData.ssid
        readonly property bool supported: known || !view.wifi || !!modelData.supported
        width: parent.width; height: 66; color: S.Theme.card; radius: S.Theme.radiusCard
        function apply() {
            if (known)
                view.run({key:"connect", wifi:view.wifi, index:index, target:modelData.id,
                          value:!modelData.connected}, modelData.connected ? "Déconnexion…" : "Connexion…")
            else if (!view.wifi)
                view.run({key:"pair", index:index, target:modelData.id}, "Association en cours…")
            else if (modelData.secure)
                confirm.ask(false, index, modelData)
            else
                view.run({key:"join", index:index, target:title, security:modelData.kind, value:""}, "Connexion…")
        }
        Column {
            x: 16; width: buttons.x - 26; anchors.verticalCenter: parent.verticalCenter; spacing: 4
            S.Label {
                width: parent.width; text: item.title; font.weight: Font.Medium
                textFormat: Text.PlainText; elide: Text.ElideRight
            }
            S.Caption {
                width: parent.width; elide: Text.ElideRight; textFormat: Text.PlainText
                text: item.known ? (item.modelData.connected ? "Connecté" : view.wifi ? "Enregistré" : "Associé") :
                      !view.wifi ? item.modelData.id : "Signal " + item.modelData.signal + " % · " +
                      (!item.supported ? "Réglages avancés requis" : item.modelData.secure ? "Protégé" : "Sans mot de passe")
            }
        }
        Row {
            id: buttons
            anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; spacing: 8
            S.Button {
                visible: item.known; text: "Oublier"; enabled: !view.locked
                onClicked: confirm.ask(true, item.index, item.modelData)
            }
            S.Button {
                visible: item.supported; enabled: !view.locked
                text: item.known ? (item.modelData.connected ? "Déconnecter" : "Connecter") : view.wifi ? "Se connecter" : "Associer"
                primary: !item.known
                onClicked: item.apply()
            }
        }
    }
    Column {
        visible: view.powered; width: parent.width; spacing: 8
        S.Title { text: view.wifi ? "Réseaux enregistrés" : "Appareils associés" }
        S.Caption { visible: !view.saved.length; text: view.wifi ? "Aucun réseau enregistré" : "Aucun appareil associé" }
        Repeater { model: view.saved; DeviceRow { known: true } }
    }
    Column {
        visible: view.powered; width: parent.width; spacing: 8
        Item {
            width: parent.width; height: 36
            S.Title { anchors.verticalCenter: parent.verticalCenter; text: view.wifi ? "Réseaux à proximité" : "Appareils à proximité" }
            S.Button {
                anchors.right: parent.right; enabled: !view.locked; text: "Rechercher"
                onClicked: view.run({key:"scan", wifi:view.wifi}, "Recherche en cours…")
            }
        }
        S.Caption { visible: !view.found.length; text: view.wifi ? "Aucun nouveau réseau détecté" : "Aucun appareil en mode association" }
        Repeater { model: view.found; DeviceRow { known: false } }
    }
    S.Button {
        visible: !!(view.wifi ? view.hw.wifiEditor : view.hw.btEditor); enabled: !view.locked
        text: view.wifi ? "Réglages avancés · VPN et adresse IP" : "Réglages avancés · Bluetooth"
        onClicked: view.run({key:"editor", value:view.wifi}, "")
    }
    C.Dialog {
        id: confirm
        parent: T.Overlay.overlay
        width: 420; modal: true; focus: true
        property bool forget: false
        property int rowIndex: -1
        property var device: ({})
        title: forget ? (view.wifi ? "Oublier ce réseau ?" : "Oublier cet appareil ?") : "Connexion Wi-Fi"
        function ask(remove, idx, row) {
            forget = remove
            rowIndex = idx
            device = row
            password.text = ""
            open()
        }
        onOpened: if (!forget) password.input.forceActiveFocus()
        onClosed: password.text = ""
        onAccepted: {
            if (forget)
                view.run({key:"forget", wifi:view.wifi, index:rowIndex, target:device.id}, "Suppression…")
            else
                view.run({key:"join", index:rowIndex, target:device.ssid, security:device.kind, value:password.text}, "Connexion…")
            password.text = ""
        }
        contentItem: Column {
            spacing: 14
            S.Label {
                width: parent.width; textFormat: Text.PlainText; wrapMode: Text.WrapAnywhere
                text: (confirm.forget ? confirm.device.name : confirm.device.ssid) || ""
            }
            S.TextField {
                id: password
                visible: !confirm.forget; width: parent.width
                placeholder: "Mot de passe"; echoMode: TextInput.Password
                onAccepted: if (password.text.length && !view.locked) confirm.accept()
            }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: confirm.reject() }
                S.Button {
                    text: confirm.forget ? "Oublier" : "Se connecter"
                    primary: !confirm.forget; enabled: !view.locked && (confirm.forget || password.text.length > 0)
                    onClicked: confirm.accept()
                }
            }
        }
    }
}
