import QtQuick
import Sora.Controls as C
import Sora.UI as S

// Centre de contrôle, ouvert depuis l'îlot de droite. Surface transparente sur tout l'écran :
// un clic hors du panneau le ferme. Pages : principale, Wi-Fi, Bluetooth, Son, Calendrier, Tomo,
// Notifications.
Item {
    id: root
    readonly property var hw: control.state.hardware || ({})
    readonly property var power: control.state.power || ({})
    readonly property bool quiet: !!(control.state.notifications && control.state.notifications.doNotDisturb)
    readonly property bool busy: !!control.state.busy
    readonly property string message: control.state.message || ""
    readonly property var networks: hw.networks || []
    readonly property var available: hw.available || []
    readonly property var paired: hw.paired || []
    property string joining: ""   // réseau dont on saisit le mot de passe
    // Tomo (assistant) : mode, arrêt d'urgence, suggestions qui attendent une réponse.
    readonly property var tomoMode: tomo.status.mode || ({})
    readonly property bool tomoStopped: String(tomo.status.bloque || "").indexOf("STOP") >= 0
    readonly property string tomoDetail: {
        if (root.tomoStopped) return "Arrêt d'urgence"
        if (root.tomoMode.mode === "pause") {
            return "En pause"   // l'heure de reprise est sur la page (place comptée dans la tuile)
        }
        if (root.tomoMode.mode === "observation") return "Observation"
        const n = tomo.suggestions.length
        return n === 0 ? "Aucune suggestion" : n === 1 ? "1 suggestion" : n + " suggestions"
    }
    readonly property string tomoUntil: root.tomoMode.until ? Qt.formatTime(new Date(root.tomoMode.until * 1000), "hh:mm") : ""
    // Phrase de la page Tomo (la tuile n'a la place que pour quelques mots).
    readonly property string tomoSentence: root.tomoStopped ? "Arrêt d'urgence : Tomo ne propose rien."
        : root.tomoMode.mode === "pause" ? "En pause" + (root.tomoUntil ? " jusqu'à " + root.tomoUntil : "") + ". Les suggestions attendent."
        : root.tomoMode.mode === "observation" ? "Observation seule : Tomo ne propose rien."
        : root.tomoDetail
    function openTomo() { control.close(); apps.start("org.sora.Tomo.desktop") }
    property bool wasOpen: false
    function focusPage() {
        if (control.page === "") (first.visible ? first.main : wired.main).forceActiveFocus()
        else if (control.page === "calendrier") calendar.forceActiveFocus()
        else ({wifi: wifiHead, bluetooth: btHead, son: soundHead, tomo: tomoHead, notifications: noticeHead, batterie: batteryHead})[control.page].focusBack()
    }

    function ask(object) { control.request(JSON.stringify(object)) }
    // Échap : retour à la page principale, sauf pour les pages ouvertes depuis l'îlot
    // (calendrier par la date, notifications par leur icône), fermées directement.
    property bool direct: false
    function back() {
        if (control.page !== "" && control.page !== "calendrier" && !root.direct) control.setPage("")
        else control.close()
    }

    Shortcut { sequence: "Escape"; enabled: control.open; onActivated: root.back() }
    MouseArea { anchors.fill: parent; onClicked: control.close() }
    Connections {
        target: control
        function onOpenChanged() {
            root.joining = ""
            if (!control.open) { wasOpen = false; return }
            if (!wasOpen) { appear.restart(); root.direct = control.page === "notifications" || control.page === "batterie" }
            else if (control.page === "") root.direct = false
            if (control.page === "calendrier") calendar.reset()
            wasOpen = true
            Qt.callLater(root.focusPage)
        }
    }

    component Label: Text {
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        color: S.Theme.text; elide: Text.ElideRight; textFormat: Text.PlainText
    }
    component Heading: Label {
        width: parent.width; topPadding: 8; bottomPadding: 2
        font.pixelSize: S.Theme.fontSmall; font.weight: Font.DemiBold
        color: S.Theme.textSecondary
    }
    component Button: C.Button {
        id: key
        height: 34
        palette.buttonText: S.Theme.text
        property string glyph: ""
        icon.source: glyph ? "symbols/" + glyph + "-symbolic.png" : ""
        icon.width: 16; icon.height: 16; icon.color: palette.buttonText
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        Accessible.name: text
        background: Rectangle {
            radius: 10
            color: key.down ? S.Theme.selection : key.hovered || key.visualFocus ? S.Theme.hover : S.Theme.control
            border.color: key.visualFocus ? S.Theme.accent : "transparent"
        }
    }
    // Interrupteur d'une page (Wi-Fi, Bluetooth).
    component Toggle: C.AbstractButton {
        id: toggle
        width: 44; height: 26
        checkable: false
        property bool on: false
        Accessible.role: Accessible.CheckBox
        Accessible.checked: on
        background: Rectangle {
            radius: 13
            color: toggle.on ? S.Theme.accent : S.Theme.control
            border.color: toggle.visualFocus ? S.Theme.text : S.Theme.border
            Rectangle {
                width: 20; height: 20; radius: 10; y: 3
                x: toggle.on ? parent.width - width - 3 : 3
                color: toggle.on ? S.Theme.knob : S.Theme.textSecondary
                Behavior on x { NumberAnimation { duration: S.Theme.durationFast } }
            }
        }
    }
    // Tuile : la partie gauche active ou coupe, la flèche ouvre la page détaillée.
    component Tile: Rectangle {
        id: tile
        property string glyph
        property string label
        property string detail
        property bool on: false
        property string more: ""   // page détaillée
        property alias main: body
        signal activated()
        width: (parent.width - 8) / 2; height: 60
        radius: 16
        color: on ? S.Theme.accent : S.Theme.control
        Behavior on color { ColorAnimation { duration: S.Theme.durationFast } }
        readonly property color ink: on ? S.Theme.accentText : S.Theme.text
        C.AbstractButton {
            id: body
            width: tile.more ? parent.width - 34 : parent.width; height: parent.height
            Accessible.name: tile.label + ", " + tile.detail
            Accessible.role: Accessible.CheckBox
            Accessible.checked: tile.on
            onClicked: tile.activated()
            background: Rectangle {
                radius: 16
                color: body.down ? "#22000000" : body.hovered ? "#14ffffff" : "transparent"  // fixe : voile neutre, tuile colorée ou non
                border.color: body.visualFocus ? (tile.on ? S.Theme.accentText : S.Theme.accent) : "transparent"
            }
            contentItem: Item {
                C.ToolButton {
                    enabled: false
                    x: 4; anchors.verticalCenter: parent.verticalCenter
                    icon.source: "symbols/" + tile.glyph + "-symbolic.png"
                    icon.width: 18; icon.height: 18; icon.color: tile.ink
                    background: null
                }
                Column {
                    x: 42; width: parent.width - 46; anchors.verticalCenter: parent.verticalCenter
                    Label { width: parent.width; text: tile.label; color: tile.ink; font.weight: Font.DemiBold }
                    Label { width: parent.width; text: tile.detail; color: tile.on ? Qt.alpha(S.Theme.accentText, 0.8) : S.Theme.textSecondary; font.pixelSize: S.Theme.fontSmall }
                }
            }
        }
        C.AbstractButton {
            id: arrow
            visible: !!tile.more
            x: parent.width - width; width: 34; height: parent.height
            Accessible.name: tile.label + " : détails"
            onClicked: control.setPage(tile.more)
            background: Rectangle {
                radius: 16
                color: arrow.down ? "#22000000" : arrow.hovered ? "#14ffffff" : "transparent"  // fixe : voile neutre, tuile colorée ou non
                border.color: arrow.visualFocus ? (tile.on ? S.Theme.accentText : S.Theme.accent) : "transparent"
                Rectangle { width: 1; height: 26; anchors.verticalCenter: parent.verticalCenter; color: tile.on ? Qt.alpha(S.Theme.accentText, 0.25) : S.Theme.border }
            }
            contentItem: Item {
                C.ToolButton {
                    enabled: false; anchors.centerIn: parent
                    icon.source: "symbols/pan-end-symbolic.png"
                    icon.width: 14; icon.height: 14; icon.color: tile.ink
                    background: null
                }
            }
        }
    }
    // Ligne d'une liste : réseau, appareil Bluetooth, sortie audio.
    component Line: C.AbstractButton {
        id: line
        property string label
        property string detail
        property bool active: false
        width: parent.width; height: detail ? 46 : 36
        Accessible.name: label
        background: Rectangle {
            radius: 10
            color: line.active ? S.Theme.selection : line.hovered || line.visualFocus ? S.Theme.hover : "transparent"
            border.color: line.visualFocus ? S.Theme.accent : "transparent"
        }
        contentItem: Item {
            Rectangle {
                x: 10; anchors.verticalCenter: parent.verticalCenter
                width: 8; height: 8; radius: 4
                color: line.active ? S.Theme.accent : "transparent"
                border.color: line.active ? S.Theme.accent : S.Theme.textDisabled
            }
            Column {
                x: 28; width: parent.width - 36; anchors.verticalCenter: parent.verticalCenter
                Label { width: parent.width; text: line.label; color: line.active ? S.Theme.selectionText : S.Theme.text }
                Label { visible: !!line.detail; width: parent.width; text: line.detail; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary }
            }
        }
    }
    // En-tête d'une page détaillée : retour, titre, interrupteur facultatif.
    component PageHead: Item {
        id: head
        property string title
        property bool switchable: false
        property bool on: false
        signal switched()
        width: parent.width; height: 36
        Button { id: backKey; width: 34; glyph: "go-previous"; Accessible.name: "Retour"; onClicked: control.setPage("") }
        Label {
            x: 44; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 100
            text: head.title; font.pixelSize: 17; font.weight: Font.DemiBold
        }
        Toggle {
            visible: head.switchable; on: head.on
            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
            Accessible.name: head.title
            enabled: !root.busy
            onClicked: head.switched()
        }
        function focusBack() { backKey.forceActiveFocus() }
    }
    component Note: Label {
        width: parent.width; leftPadding: 10; wrapMode: Text.WordWrap; elide: Text.ElideNone
        color: S.Theme.textSecondary
    }
    // Curseur avec un bouton d'icône à gauche et, au besoin, une flèche vers une page.
    component Level: Item {
        id: lev
        property string glyph
        property string name
        property int value: 0
        property string more: ""
        signal moved(int value)
        signal iconClicked()
        width: parent.width; height: 38
        C.ToolButton {
            id: iconKey
            width: 34; height: 34; anchors.verticalCenter: parent.verticalCenter
            icon.source: "symbols/" + lev.glyph + "-symbolic.png"
            icon.width: 17; icon.height: 17; icon.color: S.Theme.text
            Accessible.name: lev.name
            onClicked: lev.iconClicked()
            background: Rectangle { radius: 10; color: iconKey.hovered || iconKey.visualFocus ? S.Theme.hover : "transparent"; border.color: iconKey.visualFocus ? S.Theme.accent : "transparent" }
        }
        C.Slider {
            id: slider
            x: 40; width: parent.width - 40 - (lev.more ? 40 : 0); height: 34
            anchors.verticalCenter: parent.verticalCenter
            from: 0; to: 100; stepSize: 1
            Accessible.name: lev.name
            Binding on value { when: !slider.pressed; value: lev.value }
            onMoved: lev.moved(Math.round(value))
            background: Rectangle {
                x: slider.leftPadding; y: slider.topPadding + slider.availableHeight / 2 - height / 2
                width: slider.availableWidth; height: 6; radius: 3
                color: S.Theme.control
                Rectangle { width: slider.visualPosition * parent.width; height: parent.height; radius: 3; color: S.Theme.accent }
            }
            handle: Rectangle {
                x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
                y: slider.topPadding + slider.availableHeight / 2 - height / 2
                width: 18; height: 18; radius: 9
                color: S.Theme.knob
                border.color: slider.visualFocus ? S.Theme.accent : "#33000000"  // fixe : contour du bouton blanc du curseur
                border.width: slider.visualFocus ? 2 : 1
            }
        }
        Button {
            visible: !!lev.more
            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
            width: 34; glyph: "pan-end"; Accessible.name: lev.name + " : appareils"
            onClicked: control.setPage(lev.more)
        }
    }

    Rectangle {
        id: panel
        x: root.width - width - 16
        y: 54
        width: Math.min(364, root.width - 32)
        height: Math.min(flick.contentHeight + 28, root.height - y - 16)
        radius: 18; color: S.Theme.menu; border.color: S.Theme.menuBorder
        transform: Translate { id: shift }
        MouseArea { anchors.fill: parent }   // un clic dans le panneau ne le ferme pas
        ParallelAnimation {
            id: appear
            NumberAnimation { target: panel; property: "opacity"; from: 0; to: 1; duration: 160; easing.type: Easing.OutCubic }
            NumberAnimation { target: shift; property: "y"; from: -8; to: 0; duration: 200; easing.type: Easing.OutCubic }
        }
        Flickable {
            id: flick
            x: 14; y: 14; width: parent.width - 28; height: parent.height - 28
            contentHeight: pages.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: pages
                width: parent.width

                // Page principale.
                Column {
                    width: parent.width; spacing: 8
                    visible: control.page === ""
                    Flow {
                        width: parent.width; spacing: 8
                        Tile {
                            id: first
                            visible: !!root.hw.wifi
                            glyph: "network-wireless"; label: "Wi-Fi"; more: "wifi"
                            on: !!root.hw.wifiOn
                            detail: {
                                const net = root.networks.find(n => n.connected)
                                return net ? net.name : !root.hw.wifiOn ? "Désactivé" : root.hw.wired ? "Ethernet connecté" : "Non connecté"
                            }
                            onActivated: if (!root.busy) root.ask({key: "radio", wifi: true, value: !root.hw.wifiOn})
                        }
                        Tile {
                            id: wired
                            visible: !root.hw.wifi
                            glyph: quickStatus.networkIcon.replace("-symbolic", ""); label: "Réseau"
                            on: quickStatus.networkIcon !== "network-offline-symbolic"
                            detail: quickStatus.network
                            onActivated: { control.close(); sessionSettings.openMusubi("connections") }
                        }
                        Tile {
                            visible: !!root.hw.bt
                            glyph: "bluetooth"; label: "Bluetooth"; more: "bluetooth"
                            on: !!root.hw.btOn
                            detail: {
                                const dev = root.paired.find(d => d.connected)
                                return dev ? dev.name : root.hw.btOn ? "Activé" : "Désactivé"
                            }
                            onActivated: if (!root.busy) root.ask({key: "radio", wifi: false, value: !root.hw.btOn})
                        }
                        Tile {
                            glyph: "notifications-disabled"; label: "Ne pas déranger"; more: "notifications"
                            on: root.quiet
                            detail: root.quiet ? "Activé" : "Désactivé"
                            onActivated: root.ask({key: "doNotDisturb", value: !root.quiet})
                        }
                        Tile {
                            glyph: "weather-clear-night"; label: "Zen"; detail: "Super+Z"
                            onActivated: { control.close(); desktop.toggleZen() }
                        }
                        // Tomo, s'il tourne : la tuile met en pause une heure ou reprend ; la flèche
                        // montre les suggestions en attente.
                        Tile {
                            id: tomoTile
                            visible: tomo.present
                            glyph: "tomo"; label: "Tomo"; more: "tomo"
                            on: root.tomoMode.mode === "normal" && !root.tomoStopped
                            detail: root.tomoDetail
                            onActivated: {
                                if (root.tomoStopped) root.openTomo()
                                else if (root.tomoMode.mode === "normal") tomo.pause(60)
                                else if (root.tomoMode.mode === "observation") tomo.observeOnly(false)
                                else tomo.resume()
                            }
                            Rectangle {
                                visible: tomo.suggestions.length > 0 && tomoTile.on
                                x: 26; y: 16; width: 7; height: 7; radius: 4
                                color: S.Theme.warm; border.color: S.Theme.accent; border.width: 1
                            }
                        }
                    }
                    Item { width: 1; height: 2 }
                    Level {
                        visible: quickStatus.volume >= 0
                        glyph: quickStatus.muted || quickStatus.volume <= 0 ? "audio-volume-muted" : "audio-volume-high"
                        name: quickStatus.muted ? "Réactiver le son" : "Volume " + quickStatus.sound
                        value: quickStatus.muted ? 0 : quickStatus.volume
                        more: "son"
                        onMoved: v => quickStatus.setVolume(v)
                        onIconClicked: quickStatus.adjust(0)
                    }
                    Item {
                        visible: quickStatus.volume < 0
                        width: parent.width; height: 38
                        Label { x: 10; anchors.verticalCenter: parent.verticalCenter; text: "Son indisponible"; color: S.Theme.textSecondary }
                        Button {
                            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                            width: 34; glyph: "pan-end"; Accessible.name: "Son : appareils"
                            onClicked: control.setPage("son")
                        }
                    }
                    Level {
                        visible: control.brightness >= 0
                        glyph: "display-brightness"; name: "Luminosité " + control.brightness + " %"
                        value: control.brightness
                        onMoved: v => control.setBrightness(v)
                    }
                    // Profil d'énergie (power-profiles-daemon), seulement les profils proposés.
                    Row {
                        id: profiles
                        readonly property var names: root.power.profiles || []
                        visible: names.length > 1
                        width: parent.width; spacing: 6
                        Repeater {
                            model: [["power-saver", "Économie"], ["balanced", "Équilibré"], ["performance", "Performance"]]
                                .filter(p => profiles.names.indexOf(p[0]) >= 0)
                            Button {
                                required property var modelData
                                readonly property bool current: root.power.profile === modelData[0]
                                width: (profiles.width - 6 * (profiles.names.length - 1)) / profiles.names.length
                                text: modelData[1]
                                glyph: current ? "power-profile" : ""
                                palette.buttonText: current ? S.Theme.selectionText : S.Theme.text
                                Accessible.role: Accessible.RadioButton
                                Accessible.checked: current
                                background: Rectangle {
                                    radius: 10
                                    color: parent.current ? S.Theme.selection : parent.hovered || parent.visualFocus ? S.Theme.hover : S.Theme.control
                                    border.color: parent.visualFocus ? S.Theme.accent : "transparent"
                                }
                                onClicked: if (!current) root.ask({key: "profile", value: modelData[0]})
                            }
                        }
                    }
                    // Lecture en cours (MPRIS).
                    Rectangle {
                        visible: !!control.media.title
                        width: parent.width; height: 64; radius: 14
                        color: S.Theme.control
                        Rectangle {
                            id: cover
                            x: 10; anchors.verticalCenter: parent.verticalCenter
                            width: 44; height: 44; radius: 8; clip: true
                            color: S.Theme.hover
                            Image { anchors.fill: parent; source: control.media.art || ""; fillMode: Image.PreserveAspectCrop; asynchronous: true }
                        }
                        Column {
                            x: 64; width: parent.width - 64 - mediaKeys.width - 8
                            anchors.verticalCenter: parent.verticalCenter
                            Label { width: parent.width; text: control.media.title || ""; font.weight: Font.DemiBold }
                            Label { width: parent.width; text: control.media.artist || ""; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary; visible: text.length > 0 }
                        }
                        Row {
                            id: mediaKeys
                            anchors.right: parent.right; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter
                            Repeater {
                                model: [["media-skip-backward", "Previous", "Précédent"],
                                        [control.media.playing ? "media-playback-pause" : "media-playback-start", "PlayPause", control.media.playing ? "Pause" : "Lecture"],
                                        ["media-skip-forward", "Next", "Suivant"]]
                                C.ToolButton {
                                    required property var modelData
                                    width: 32; height: 32
                                    enabled: modelData[1] === "PlayPause" || (modelData[1] === "Next" ? !!control.media.canNext : !!control.media.canPrevious)
                                    opacity: enabled ? 1 : 0.4
                                    icon.source: "symbols/" + modelData[0] + "-symbolic.png"
                                    icon.width: 15; icon.height: 15; icon.color: S.Theme.text
                                    Accessible.name: modelData[2]
                                    onClicked: control.mediaCommand(modelData[1])
                                    background: Rectangle { radius: 9; color: parent.hovered || parent.visualFocus ? S.Theme.hover : "transparent"; border.color: parent.visualFocus ? S.Theme.accent : "transparent" }
                                }
                            }
                        }
                    }
                    Row {
                        width: parent.width; spacing: 6
                        Button {
                            width: parent.width - (battery.visible ? battery.width + 6 : 0)
                            text: "Réglages"; glyph: "preferences-system"
                            onClicked: { control.close(); sessionSettings.openMusubi("") }
                        }
                        Button {
                            id: battery
                            visible: quickStatus.battery.length > 0
                            width: 112; text: "Batterie " + quickStatus.battery
                            onClicked: control.setPage("batterie")
                        }
                    }
                }

                // Wi-Fi : réseaux enregistrés, réseaux à proximité, mot de passe en ligne.
                Column {
                    width: parent.width; spacing: 4
                    visible: control.page === "wifi"
                    PageHead {
                        id: wifiHead
                        title: "Wi-Fi"; switchable: true; on: !!root.hw.wifiOn
                        onSwitched: root.ask({key: "radio", wifi: true, value: !root.hw.wifiOn})
                    }
                    Note { visible: root.busy || root.message.length > 0; text: root.busy ? "Patientez…" : root.message }
                    Heading { visible: root.networks.length > 0; text: "Réseaux enregistrés" }
                    Repeater {
                        model: root.hw.wifiOn ? root.networks : []
                        Line {
                            required property var modelData
                            required property int index
                            label: modelData.name; active: modelData.connected
                            detail: modelData.connected ? "Connecté · cliquer pour déconnecter" : ""
                            enabled: !root.busy
                            onClicked: root.ask({key: "connect", wifi: true, index: index, value: !modelData.connected})
                        }
                    }
                    Heading { visible: !!root.hw.wifiOn && root.available.length > 0; text: "Autres réseaux" }
                    Repeater {
                        model: root.hw.wifiOn ? root.available : []
                        Column {
                            id: spot
                            required property var modelData
                            required property int index
                            width: parent.width; spacing: 4
                            Line {
                                label: spot.modelData.ssid
                                detail: !spot.modelData.supported ? "Sécurité non prise en charge"
                                      : (spot.modelData.secure ? "Protégé · " : "Ouvert · ") + spot.modelData.signal + " %"
                                enabled: !root.busy && spot.modelData.supported
                                onClicked: {
                                    if (spot.modelData.secure) { root.joining = spot.modelData.ssid; password.text = ""; password.forceActiveFocus() }
                                    else root.ask({key: "join", index: spot.index, value: ""})
                                }
                            }
                            Row {
                                visible: root.joining === spot.modelData.ssid
                                width: parent.width; spacing: 6
                                C.TextField {
                                    id: password
                                    width: parent.width - 110; height: 34
                                    echoMode: TextInput.Password
                                    placeholderText: "Mot de passe"
                                    color: S.Theme.text; placeholderTextColor: S.Theme.textSecondary
                                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                                    background: Rectangle { radius: 10; color: S.Theme.field; border.color: password.activeFocus ? S.Theme.accent : S.Theme.border }
                                    onAccepted: join.clicked()
                                }
                                Button {
                                    id: join
                                    width: 104; text: "Connecter"
                                    enabled: password.text.length >= 8
                                    onClicked: { root.ask({key: "join", index: spot.index, value: password.text}); password.text = ""; root.joining = "" }
                                }
                            }
                        }
                    }
                    Note { visible: !root.hw.wifiOn; text: "Le Wi-Fi est désactivé." }
                    Item { width: 1; height: 4 }
                    Button {
                        width: parent.width; text: "Réglages du réseau…"; glyph: "preferences-system"
                        onClicked: { control.close(); sessionSettings.openMusubi("connections") }
                    }
                }

                // Bluetooth : appareils associés ; l'association se fait dans Musubi.
                Column {
                    width: parent.width; spacing: 4
                    visible: control.page === "bluetooth"
                    PageHead {
                        id: btHead
                        title: "Bluetooth"; switchable: true; on: !!root.hw.btOn
                        onSwitched: root.ask({key: "radio", wifi: false, value: !root.hw.btOn})
                    }
                    Note { visible: root.busy || root.message.length > 0; text: root.busy ? "Patientez…" : root.message }
                    Heading { visible: !!root.hw.btOn && root.paired.length > 0; text: "Appareils" }
                    Repeater {
                        model: root.hw.btOn ? root.paired : []
                        Line {
                            required property var modelData
                            required property int index
                            label: modelData.name; active: modelData.connected
                            detail: modelData.connected ? "Connecté · cliquer pour déconnecter" : ""
                            enabled: !root.busy
                            onClicked: root.ask({key: "connect", wifi: false, index: index, value: !modelData.connected})
                        }
                    }
                    Note { visible: !!root.hw.btOn && root.paired.length === 0; text: "Aucun appareil associé." }
                    Note { visible: !root.hw.btOn; text: "Le Bluetooth est désactivé." }
                    Item { width: 1; height: 4 }
                    Button {
                        width: parent.width; text: "Associer un appareil…"; glyph: "preferences-system"
                        onClicked: { control.close(); sessionSettings.openMusubi("bluetooth") }
                    }
                }

                // Calendrier (clic sur la date de l'îlot).
                MonthCalendar {
                    id: calendar
                    visible: control.page === "calendrier"
                    width: parent.width
                }

                // Tomo : suggestions en attente, réponses, fenêtre complète.
                Column {
                    width: parent.width; spacing: 8
                    visible: control.page === "tomo"
                    PageHead { id: tomoHead; title: "Tomo" }
                    Note { text: root.tomoSentence }
                    Repeater {
                        model: tomo.suggestions
                        Rectangle {
                            id: card
                            required property var modelData
                            readonly property var s: modelData
                            width: parent.width
                            height: cardBody.implicitHeight + 24
                            radius: 14
                            color: S.Theme.control
                            border.color: s.urgent ? S.Theme.warm : "transparent"
                            Column {
                                id: cardBody
                                x: 12; y: 12; width: parent.width - 24; spacing: 6
                                Label { width: parent.width; text: card.s.title || ""; font.weight: Font.DemiBold; wrapMode: Text.WordWrap; maximumLineCount: 2 }
                                Label {
                                    width: parent.width; text: card.s.body || ""
                                    font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
                                    wrapMode: Text.WordWrap; maximumLineCount: 4
                                }
                                // Action proposée : faite depuis la fenêtre de Tomo (certaines passent par Musubi).
                                Label {
                                    visible: !!card.s.agir && !card.s.action_etat
                                    width: parent.width; text: "Proposé : " + (card.s.agir || "")
                                    font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
                                    wrapMode: Text.WordWrap
                                }
                                Item { width: 1; height: 2 }
                                Row {
                                    width: parent.width; spacing: 6
                                    readonly property bool waiting: card.s.state === "presentee"
                                    Button {
                                        visible: parent.waiting
                                        width: (parent.width - 12) / 3
                                        text: card.s.action || "Oui"
                                        palette.buttonText: S.Theme.accentText
                                        background: Rectangle {
                                            radius: 10
                                            color: parent.down ? Qt.darker(S.Theme.accent, 1.15) : parent.hovered ? Qt.lighter(S.Theme.accent, 1.08) : S.Theme.accent
                                            border.color: parent.visualFocus ? S.Theme.text : "transparent"
                                        }
                                        onClicked: tomo.respond(card.s.id, "oui")
                                    }
                                    Button { visible: parent.waiting; width: (parent.width - 12) / 3; text: "Plus tard"; onClicked: tomo.respond(card.s.id, "plus-tard") }
                                    Button { visible: parent.waiting; width: (parent.width - 12) / 3; text: "Non"; onClicked: tomo.respond(card.s.id, "non") }
                                    Label {
                                        visible: !parent.waiting
                                        height: 34; verticalAlignment: Text.AlignVCenter
                                        text: "Reportée"; color: S.Theme.textSecondary
                                    }
                                }
                            }
                        }
                    }
                    Note { visible: !tomo.suggestions.length; text: "Aucune suggestion en attente." }
                    Note { visible: !!tomo.error; text: tomo.error; color: S.Theme.warm }
                    Button {
                        width: parent.width; text: "Ouvrir Tomo"; glyph: "tomo"
                        onClicked: root.openTomo()
                    }
                }

                // Notifications : ne pas déranger et historique (icône de l'îlot).
                Column {
                    width: parent.width; spacing: 8
                    visible: control.page === "notifications"
                    PageHead { id: noticeHead; title: "Notifications" }
                    Item {
                        width: parent.width; height: 40
                        Label {
                            x: 10; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 70
                            text: "Ne pas déranger"
                        }
                        Toggle {
                            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                            on: root.quiet
                            Accessible.name: "Ne pas déranger"
                            onClicked: root.ask({key: "doNotDisturb", value: !root.quiet})
                        }
                    }
                    Note { visible: root.quiet; text: "Seules les notifications urgentes s'affichent." }
                    Repeater {
                        model: control.notifications
                        C.AbstractButton {
                            id: notice
                            required property var modelData
                            readonly property var n: modelData
                            width: parent.width
                            height: noticeBody.implicitHeight + 20
                            enabled: !!n.current
                            Accessible.name: n.summary
                            onClicked: control.activateNotification(n.id)
                            background: Rectangle {
                                radius: 14
                                color: notice.hovered && notice.enabled ? S.Theme.hover : S.Theme.control
                                border.color: notice.visualFocus ? S.Theme.accent : "transparent"
                            }
                            contentItem: Item {}
                            Row {
                                id: noticeBody
                                x: 12; y: 10; width: parent.width - 24; spacing: 10
                                Image {
                                    visible: !!notice.n.image
                                    source: notice.n.image || ""
                                    width: visible ? 40 : 0; height: 40
                                    sourceSize: Qt.size(80, 80)
                                    fillMode: Image.PreserveAspectCrop; asynchronous: true
                                }
                                Column {
                                    width: parent.width - (notice.n.image ? 50 : 0); spacing: 3
                                    Label {
                                        width: parent.width
                                        text: (notice.n.app || "") + (notice.n.time ? " · " + notice.n.time : "")
                                        font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
                                    }
                                    Label { width: parent.width; text: notice.n.summary || ""; font.weight: Font.DemiBold; wrapMode: Text.WordWrap; maximumLineCount: 2 }
                                    Label {
                                        visible: !!notice.n.body
                                        width: parent.width; text: notice.n.body || ""
                                        font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
                                        wrapMode: Text.WordWrap; maximumLineCount: 3
                                    }
                                }
                            }
                        }
                    }
                    Note { visible: !control.notifications.length; text: "Aucune notification." }
                    Item { width: 1; height: 2 }
                    Row {
                        width: parent.width; spacing: 8
                        Button {
                            visible: control.notifications.length > 0
                            width: (parent.width - 8) / 2; text: "Tout effacer"; glyph: "edit-delete"
                            onClicked: control.clearNotifications()
                        }
                        Button {
                            width: control.notifications.length > 0 ? (parent.width - 8) / 2 : parent.width
                            text: "Réglages…"; glyph: "preferences-system"
                            onClicked: { control.close(); sessionSettings.openMusubi("notifications") }
                        }
                    }
                }

                // Batterie (battery.h) : état, temps, consommation, santé ; relue toutes les 6 s.
                Column {
                    id: batteryPage
                    width: parent.width; spacing: 4
                    visible: control.page === "batterie"
                    readonly property var cell: control.battery
                    function duration(m) {
                        if (m < 0) return ""
                        const h = Math.floor(m / 60), r = m % 60
                        return h > 0 ? h + " h " + (r < 10 ? "0" : "") + r : r + " min"
                    }
                    PageHead { id: batteryHead; title: "Batterie" }
                    Item {
                        width: parent.width; height: 64
                        Label {
                            x: 10; y: 4; font.pixelSize: 28; font.weight: Font.DemiBold
                            text: (batteryPage.cell.percent ?? 0) + " %"
                        }
                        Label {
                            x: 10; y: 42; color: S.Theme.textSecondary
                            text: ({charging: "En charge", discharging: "Sur batterie", full: "Chargée, branchée",
                                    idle: "Branchée, sans charge"})[batteryPage.cell.state] || ""
                        }
                    }
                    Rectangle {
                        x: 10; width: parent.width - 20; height: 6; radius: 3; color: S.Theme.track
                        Rectangle {
                            width: parent.width * Math.min(100, batteryPage.cell.percent ?? 0) / 100; height: parent.height; radius: 3
                            color: (batteryPage.cell.percent ?? 100) <= 15 && batteryPage.cell.state === "discharging" ? S.Theme.warm : S.Theme.accent
                        }
                    }
                    Item { width: 1; height: 6 }
                    Repeater {
                        model: [
                            [batteryPage.cell.state === "charging" ? "Charge complète dans" : "Temps restant",
                             (batteryPage.cell.state === "charging" || batteryPage.cell.state === "discharging")
                                 ? batteryPage.duration(batteryPage.cell.minutes ?? -1) : ""],
                            [batteryPage.cell.state === "discharging" ? "Consommation" : "Puissance de charge",
                             (batteryPage.cell.watts ?? -1) > 0 ? String(batteryPage.cell.watts).replace(".", ",") + " W" : ""],
                            ["Capacité par rapport à l'origine", (batteryPage.cell.health ?? -1) >= 0 ? batteryPage.cell.health + " %" : ""],
                            ["Cycles de charge", (batteryPage.cell.cycles ?? -1) > 0 ? String(batteryPage.cell.cycles) : ""]
                        ].filter(r => r[1].length > 0)
                        Item {
                            required property var modelData
                            width: batteryPage.width; height: 30
                            Label { x: 10; anchors.verticalCenter: parent.verticalCenter; text: modelData[0]; color: S.Theme.textSecondary }
                            Label { anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; text: modelData[1] }
                        }
                    }
                    Note {
                        visible: (batteryPage.cell.minutes ?? -1) < 0 && batteryPage.cell.state === "discharging"
                        text: "Estimation du temps restant en cours."
                    }
                    Item { width: 1; height: 4 }
                    Button {
                        width: parent.width; text: "Réglages d'énergie…"; glyph: "preferences-system"
                        onClicked: { control.close(); sessionSettings.openMusubi("power") }
                    }
                }

                // Son : sortie et micro (pactl).
                Column {
                    width: parent.width; spacing: 4
                    visible: control.page === "son"
                    PageHead { id: soundHead; title: "Son" }
                    Heading { text: "Sortie" }
                    Repeater {
                        model: audio.outputs
                        Line {
                            required property var modelData
                            label: modelData.label; detail: modelData.detail || ""; active: modelData.active
                            Accessible.role: Accessible.RadioButton
                            onClicked: if (!modelData.active) audio.choose(true, modelData.name)
                        }
                    }
                    Note { visible: !audio.outputs.length; text: audio.available ? "Aucune sortie audio détectée." : "Son indisponible dans cette session." }
                    Heading { text: "Micro" }
                    Repeater {
                        model: audio.inputs
                        Line {
                            required property var modelData
                            label: modelData.label; detail: modelData.detail || ""; active: modelData.active
                            Accessible.role: Accessible.RadioButton
                            onClicked: if (!modelData.active) audio.choose(false, modelData.name)
                        }
                    }
                    Note { visible: !audio.inputs.length; text: "Aucun micro branché." }
                    Item { width: 1; height: 4 }
                    Button {
                        width: parent.width; text: "Réglages du son…"; glyph: "preferences-system"
                        onClicked: { control.close(); sessionSettings.openMusubi("sound") }
                    }
                }
            }
        }
    }
    S.NavButtons { onBack: root.back() }
}
