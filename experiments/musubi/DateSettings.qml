import QtQuick
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    spacing: 15
    readonly property var state: centerApi.state
    readonly property var clock: state.clock || ({})
    readonly property var zones: clock.zones || []
    readonly property bool locked: !!state.busy || centerApi.pending || state.remaining > 0
    property int tick: 0
    property string operation: ""
    readonly property var now: format(clock.timezone, tick)
    function format(zone, timeTick) {
        return zone ? centerApi.localClock(zone, !!state.twelve, !!state.seconds) : ({})
    }
    function label(zone) { return zone ? zone.replace(/_/g," ").replace(/\//g," · ") : "Indisponible" }
    function searchKey(text) { return text.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f _./·-]/g,"") }
    function apply(key, value) {
        if (locked) return
        operation = key
        centerApi.request({key:key, value:value})
    }
    Timer { interval: 1000; repeat: true; running: view.visible; onTriggered: view.tick++ }
    // Ne relire le service que tant que la première synchronisation est attendue.
    Timer {
        interval: 15000; repeat: true
        running: view.visible && !!view.clock.ntp && !view.clock.synchronized && !view.locked && !picker.visible
        onTriggered: centerApi.request({key:"read"})
    }
    Rectangle {
        width: parent.width; height: 128; radius: S.Theme.radiusCard; color: S.Theme.sidebar
        Column {
            x: 24; anchors.verticalCenter: parent.verticalCenter; spacing: 6
            S.PageTitle { font.pixelSize: 36; text: view.now.time || "—" }
            S.Label { text: view.now.date || "" }
        }
        Column {
            anchors.right: parent.right; anchors.rightMargin: 24; anchors.verticalCenter: parent.verticalCenter; spacing: 6
            S.Title { anchors.right: parent.right; text: view.now.offset || "" }
            S.Label {
                anchors.right: parent.right
                text: !view.clock.timezone ? "Heure indisponible" : view.clock.synchronized ? "Heure synchronisée" : "Heure non synchronisée"
                color: view.clock.synchronized ? S.Theme.success : S.Theme.textSecondary
            }
        }
    }
    S.Title { text: "Heure du système" }
    S.Card {
        width: parent.width
        S.SettingRow {
            first: true; label: "Fuseau horaire"
            description: view.label(view.clock.timezone)
            S.Button {
                text: "Modifier"; enabled: !view.locked && view.zones.length > 0
                onClicked: picker.open()
            }
        }
        S.SettingRow {
            label: "Mise à l’heure automatique"
            description: view.clock.canNtp ? "Synchronisation par Internet" : "Service de synchronisation indisponible"
            C.Switch {
                Accessible.name: "Mise à l’heure automatique"
                checked: !!view.clock.ntp; enabled: !!view.clock.canNtp && !view.locked
                onToggled: view.apply("ntp", checked)
            }
        }
    }
    S.Label {
        width: parent.width; visible: !!text; wrapMode: Text.Wrap; textFormat: Text.PlainText
        color: S.Theme.textSecondary
        text: !view.operation ? "" : view.state.busy ? "Modification en cours…" : view.state.message || ""
    }
    S.Title { text: "Horloge de la barre du haut" }
    S.Card {
        width: parent.width
        S.SettingRow {
            first: true; label: "Format de l’heure"
            C.ComboBox {
                width: 172; model: ["24 heures","12 heures · AM/PM"]
                Accessible.name: "Format de l’heure"
                enabled: !view.locked && view.state.twelve !== undefined
                currentIndex: view.state.twelve ? 1 : 0
                onActivated: i => view.apply("twelve", i === 1)
            }
        }
        S.SettingRow {
            label: "Afficher les secondes"
            C.Switch {
                Accessible.name: "Afficher les secondes"; checked: !!view.state.seconds
                enabled: !view.locked && view.state.seconds !== undefined
                onToggled: view.apply("seconds", checked)
            }
        }
    }
    C.Dialog {
        id: picker
        parent: T.Overlay.overlay
        title: "Fuseau horaire"; modal: true; focus: true; width: 485
        readonly property string query: view.searchKey(filterField.text)
        readonly property var results: query ? view.zones.filter(z => view.searchKey(z).includes(query)) : view.zones
        readonly property string selection: results[list.currentIndex] || ""
        readonly property var preview: visible ? view.format(selection, view.tick) : ({})
        onOpened: {
            filterField.text = ""
            list.currentIndex = Math.max(0, results.indexOf(view.clock.timezone))
            list.positionViewAtIndex(list.currentIndex, ListView.Center)
            filterField.focusAndSelect()
        }
        contentItem: Column {
            spacing: 12
            S.TextField {
                id: filterField
                width: parent.width; placeholder: "Ville ou fuseau horaire"
                onTextChanged: Qt.callLater(() => {
                    list.currentIndex = !picker.query ? picker.results.indexOf(view.clock.timezone) : list.count ? 0 : -1
                })
                input.Keys.onDownPressed: list.incrementCurrentIndex()
                input.Keys.onUpPressed: list.decrementCurrentIndex()
            }
            ListView {
                id: list
                width: parent.width; height: Math.min(252, (picker.parent?.height || 540) - 300, Math.max(72, count * 36))
                model: picker.results; clip: true; boundsBehavior: Flickable.StopAtBounds
                C.ScrollBar.vertical: C.ScrollBar {}
                delegate: C.ItemDelegate {
                    required property string modelData
                    required property int index
                    width: list.width - 12; text: view.label(modelData)
                    highlighted: ListView.isCurrentItem
                    onClicked: list.currentIndex = index
                }
                S.Label { anchors.centerIn: parent; visible: list.count === 0; text: "Aucun fuseau trouvé" }
            }
            S.Label {
                width: parent.width; elide: Text.ElideRight
                text: picker.preview.time ? picker.preview.date + " · " + picker.preview.time + " · " + picker.preview.offset : ""
            }
            S.Caption { text: "Une authentification peut être demandée." }
            Row {
                anchors.right: parent.right; spacing: 8
                S.Button { text: "Annuler"; onClicked: picker.reject() }
                S.Button {
                    text: "Appliquer"; primary: true
                    enabled: !view.locked && !!picker.preview.time && picker.selection !== view.clock.timezone
                    onClicked: { view.apply("timezone", picker.selection); picker.accept() }
                }
            }
        }
    }
}
