import QtQuick
import QtQuick.Dialogs as D
import "Navigation.js" as Navigation
import QtQuick.Templates as T
import Sora.UI as S
import Sora.Controls as C

Rectangle {
    id: root
    width: 1120; height: 760; color: S.Theme.window
    property string page: initialPage
    readonly property var state: centerApi.state
    readonly property var power: state.power || ({})
    readonly property var mado: state.mado || ({})
    readonly property var notices: state.notifications || ({})
    readonly property var groups: [
        ["home","Accueil","home"], ["desk","Bureau","desktop"], ["devices","Appareils","screen"],
        ["net","Réseau et partage","network"], ["applications","Applications","grid"],
        ["system","Système","sliders"], ["care","Entretien","tool"], ["tools","Outils","more"]
    ]
    // Rubrique, identifiant, titre, icône et description.
    readonly property var allLinks: [
        ["home","machine","Cet ordinateur","info","Processeur, mémoire, stockage"],
        ["desk","desktop","Bureau et dock","palette","Thème, fond d’écran et barre du haut"],
        ["desk","hako","Hako · Fichiers","folder","Simple clic ou double clic"],
        ["desk","notifications","Notifications","bell","Ne pas déranger et durée"],
        ["devices","screens","Écrans","screen","Résolution, fréquence, échelle et HDR"],
        ["devices","sound","Son","sound","Sorties, microphone et volume"],
        ["devices","input","Clavier et souris","keyboard","Disposition, pointeur et clic dans Hako"],
        ["devices","bluetooth","Bluetooth","phone","Associer un appareil"],
        ["devices","inku","Imprimantes et scanners","doc","Impression, numérisation et pilotes"],
        ["devices","sobi","Manettes et périphériques","game","Volants, joysticks, Xbox et écrans DDC/CI"],
        ["net","connections","Réseau et Wi-Fi","wifi","Ethernet, sans-fil et VPN"],
        ["net","hashi","Transfert entre ordinateurs","network","Hashi, envoyer et recevoir des fichiers"],
        ["net","tsunagu","Partage et accès à distance","folder","Dossiers réseau, Samba, NFS et SSH"],
        ["applications","apps","Applications par défaut","grid","Navigateur, fichiers, terminal et médias"],
        ["applications","autostart","Ouverture de session","play","Démarrage automatique"],
        ["applications","gaming","Jeux","game","Steam, Proton, Vulkan et GameMode"],
        ["system","power","Énergie et veille","battery","Profil et verrouillage"],
        ["system","datetime","Date et heure","sliders","Horloge, fuseau horaire et synchronisation NTP"],
        ["system","kura","Disques","drive","Santé SMART, espace libre et montage"],
        ["system","gameshift","Matériel et performances","sliders","GameShift, CPU, GPU et ventilation"],
        ["system","hajime","Démarrage du système","power","Durée, GRUB, erreurs et noyaux"],
        ["system","services","Services","tool","Système, session et démarrage automatique"],
        ["care","mamori","Santé et mises à jour","refresh","Diagnostic, mémoire, TRIM et nettoyage"],
        ["care","kudo","Pilotes et micrologiciels","tool","Matériel, microcode, OpenCL, ROCm et sources"],
        ["care","kaeru","Sauvegarde","drive","Copies, instantanés et restauration"],
        ["tools","profiles","Profils d’utilisation","star","Plusieurs réglages appliqués en une fois"],
        ["tools","history","Historique des modifications","list","Consulter et annuler"],
        ["tools","modules","Modules","grid","Installer, masquer ou désinstaller"],
        ["tools","about","À propos de Musubi","info","Versions"]
    ]
    // Le son reste accessible : seules ses options avancées dépendent du module Hibiki.
    readonly property var links: allLinks.filter(x => !toolsApi.hidden.includes(x[1]))
    readonly property var detail: allLinks.find(x => x[1] === page)
    readonly property string group: detail ? detail[0] : page
    readonly property bool searching: search.text.trim().length > 0
    readonly property var results: searching ? Navigation.search(links,search.text) : links.filter(x => x[0] === page)
    property var history: []
    property var future: []
    property int requestedTab: 0
    function go(id,tab = 0,remember = true) {
        if (page !== id) future = []
        if (!remember) history = []
        else if (page !== id) history = history.concat([place()]).slice(-24)
        requestedTab = tab
        page = id
        search.text = ""
        scroll.contentY = 0
    }
    function place() { return {page:page,tab:content.item?.tab || 0} }
    function back() {
        if (searching) { search.text = ""; return }
        const previous = history.length ? history[history.length-1] : null
        if (!previous && page === "home") return
        history = history.slice(0,-1)
        future = future.concat([place()])
        requestedTab = previous ? previous.tab : 0
        page = previous ? previous.page : detail ? group : "home"
        scroll.contentY = 0
    }
    function forward() {
        if (searching || !future.length) return
        const next = future[future.length-1]
        future = future.slice(0,-1)
        history = history.concat([place()]).slice(-24)
        requestedTab = next.tab
        page = next.page
        scroll.contentY = 0
    }
    function send(key, value) { centerApi.request({key:key, value:value}) }
    function openLink(link) { go(link[1],link[5] || 0) }
    function read() { centerApi.request({key:"read"}) }
    Component.onCompleted: { read(); if (group !== "tools") toolsApi.refresh() }
    Connections {
        target: root.Window.window
        function onActiveChanged() { if (root.Window.active) root.read() }
    }
    Shortcut { sequence: "Ctrl+F"; onActivated: search.focusAndSelect() }
    Shortcut { sequence: "Alt+Left"; onActivated: root.back() }
    Shortcut { sequence: "Alt+Right"; onActivated: root.forward() }
    Rectangle {
        id: side
        width: 226; height: parent.height; color: S.Theme.sidebar
        Column {
            x: 14; y: 25; width: parent.width - 28; spacing: 9
            S.PageTitle { text: "Musubi"; leftPadding: 8; height: 38 }
            S.TextField { id: search; width: parent.width; placeholder: "Rechercher"; onTextChanged: scroll.contentY = 0
                Keys.onEscapePressed: root.back()
                onAccepted: if (root.searching && root.results.length) root.openLink(root.results[0]) }
            Item { width: 1; height: 4 }
            Repeater {
                model: root.groups
                S.SidebarItem {
                    required property var modelData
                    height: 36; label: modelData[1]; icon: modelData[2]
                    selected: !root.searching && root.group === modelData[0]
                    onClicked: root.go(modelData[0],0,false)
                }
            }
        }
        S.SidebarItem {
            anchors.bottom: parent.bottom; anchors.margins: 16; anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - 28; height: 36; icon: "more"; label: "Musubi GTK"
            onClicked: centerApi.open("", "")
        }
    }
    Flickable {
        id: scroll
        x: side.width; width: parent.width - x; height: parent.height; clip: true
        contentHeight: body.height + 60; boundsBehavior: Flickable.StopAtBounds
        C.ScrollBar.vertical: C.ScrollBar {}
        Column {
            id: body
            anchors.horizontalCenter: parent.horizontalCenter
            y: 28; width: Math.min(780, scroll.width - 64); spacing: 15
            Row {
                spacing: 10
                S.IconButton { visible: !!root.detail || root.searching; icon: "back"; name: "Retour"
                    onClicked: root.back() }
                S.PageTitle { height: 30; font.pixelSize: 24
                    text: root.searching ? "Recherche" : root.detail ? root.detail[2] : root.groups.find(x => x[0] === root.page)[1] }
            }
            S.Label { width: parent.width; visible: text.length > 0; text: centerApi.error; color: S.Theme.warning; wrapMode: Text.Wrap }
            Loader {
                id: content
                onLoaded: if (!root.searching && item && item.tab !== undefined) item.tab = root.requestedTab
                width: parent.width
                sourceComponent: root.searching ? listing : root.page === "home" ? home :
                    root.detail && root.group === "tools" ? toolsPage :
                    root.page === "gameshift" ? gameShiftPage :
                    root.page === "gaming" ? gamingPage :
                    root.page === "kaeru" ? backupPage :
                    root.page === "mamori" ? maintenancePage :
                    root.page === "kudo" ? driversPage :
                    root.page === "hashi" ? hashiPage :
                    root.page === "tsunagu" ? sharingPage :
                    root.page === "sobi" ? peripheralPage :
                    root.page === "hajime" ? bootPage :
                    root.page === "services" ? servicesPage :
                    root.page === "inku" ? printPage :
                    root.page === "kura" ? diskPage :
                    root.page === "apps" || root.page === "autostart" ? applicationPage :
                    root.page === "datetime" ? datePage : root.page === "input" ? inputPage : root.page === "screens" ? screensPage : root.page === "sound" ? soundPage : root.page === "machine" ? info : root.page === "hako" ? hako :
                    root.page === "connections" || root.page === "bluetooth" ? radios : root.detail ? settings : listing
            }
        }
    }
    // Rester accessible si la navigation change pendant l’application du mode.
    C.Dialog {
        parent: T.Overlay.overlay
        visible: root.state.remaining > 0
        modal: true; focus: true; closePolicy: T.Popup.NoAutoClose
        title: "Conserver cet affichage ?"; width: 440
        contentItem: Column {
            spacing: 16
            S.Label { text: "Retour à l’affichage précédent dans " + (root.state.remaining || 0) + " s." }
            Row {
                spacing: 10
                S.Button {
                    text: "Revenir en arrière"; enabled: !centerApi.pending
                    onClicked: centerApi.request({key:"confirm",value:false})
                }
                S.Button {
                    text: "Conserver"; primary: true; enabled: !centerApi.pending
                    onClicked: centerApi.request({key:"confirm",value:true})
                }
            }
        }
    }
    D.FileDialog {
        id: wallpaperPicker
        title: "Ajouter un fond d’écran"
        nameFilters: ["Images (*.jpg *.jpeg *.png *.webp *.avif *.jxl *.bmp *.gif *.tif *.tiff)", "Tous les fichiers (*)"]
        onAccepted: {
            const path = centerApi.localImage(selectedFile)
            if (path) root.send("addWallpaper",path)
        }
    }
    Component { id: screensPage; Screens {} }
    Component { id: soundPage; Sound {} }
    Component {
        id: radios
        Radios { wifi: root.page === "connections"; onSwitchPage: id => root.go(id) }
    }
    Timer {
        interval: 800
        running: (!!root.state.busy || root.state.remaining > 0) && !centerApi.pending
        onTriggered: root.read()
    }
    component Link: Rectangle {
        required property var entry
        width: parent.width; height: 58; radius: S.Theme.radiusCard
        color: hover.hovered ? S.Theme.cardHover : S.Theme.card
        S.Glyph { x: 16; anchors.verticalCenter: parent.verticalCenter; kind: entry[3]; ink: S.Theme.accent }
        Column {
            x: 49; width: parent.width - 92; anchors.verticalCenter: parent.verticalCenter; spacing: 4
            S.Label { text: entry[2]; font.weight: Font.Medium }
            S.Caption { width: parent.width; text: entry[4] }
        }
        S.Glyph { anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
            kind: "fwd"; ink: S.Theme.textSecondary }
        Accessible.name: entry[2]; Accessible.role: Accessible.Button
        activeFocusOnTab: true
        S.FocusRing {}
        HoverHandler { id: hover }
        TapHandler { onTapped: root.openLink(entry) }
        Keys.onReturnPressed: root.openLink(entry)
        Keys.onSpacePressed: root.openLink(entry)
    }
    Component {
        id: listing
        Column {
            spacing: 7
            S.Label { visible: !root.results.length; text: "Aucun résultat" }
            Repeater { model: root.results; Link { required property var modelData; entry: modelData } }
        }
    }
    Component {
        id: home
        Column {
            spacing: 11
            Rectangle {
                width: parent.width; height: 142; radius: S.Theme.radiusCard; color: "#203751" // fixe : bandeau sur photo
                Image { anchors.fill: parent; source: landscape; fillMode: Image.PreserveAspectCrop }
                Rectangle { anchors.fill: parent; gradient: Gradient { orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#e6101c2e" } // fixe : bandeau sur photo
                    GradientStop { position: 1; color: "#00101c2e" } } } // fixe : bandeau sur photo
                Column {
                    x: 24; anchors.verticalCenter: parent.verticalCenter; spacing: 9
                    S.PageTitle { text: machine.host; color: "white"; font.pixelSize: 25 } // fixe : bandeau sur photo
                    S.Label { text: machine.os + "  ·  " + machine.kernel; color: "white" } // fixe : bandeau sur photo
                    S.Button { text: "Cet ordinateur"; onClicked: root.go("machine") }
                }
            }
            S.Title { text: "Matériel" }
            Grid {
                width: parent.width; columns: 2; spacing: 10
                Repeater {
                    model: [["Processeur",machine.cpu,"sliders"],["Carte graphique",machine.gpu,"screen"],
                            ["Mémoire",machine.memory,"grid"],["Stockage système",machine.disk,"drive"]]
                    Rectangle {
                        required property var modelData
                        width: (parent.width - 10)/2; height: 68; radius: S.Theme.radiusCard; color: S.Theme.card
                        S.Glyph { x: 14; anchors.verticalCenter: parent.verticalCenter; kind: modelData[2]; ink: S.Theme.accent }
                        Column {
                            x: 46; width: parent.width - 56; spacing: 5; anchors.verticalCenter: parent.verticalCenter
                            S.Caption { text: modelData[0] }
                            S.Label { width: parent.width; elide: Text.ElideRight; text: modelData[1] || "Non détectée" }
                        }
                    }
                }
            }
            S.Title { text: "Accès rapides" }
            Repeater {
                model: ["hako","bluetooth","inku","mamori","sound"].filter(id => root.links.some(x => x[1] === id))
                Link { required property string modelData; entry: root.allLinks.find(x => x[1] === modelData) }
            }
        }
    }
    Component {
        id: info
        S.Card {
            Repeater {
                model: [["Nom",machine.host],["Système",machine.os],["Noyau",machine.kernel],["Carte mère",machine.board],
                        ["Processeur",machine.cpu],["Carte graphique",machine.gpu],["Mémoire",machine.memory],["Stockage système",machine.disk]]
                S.SettingRow { required property var modelData; label: modelData[0]; description: modelData[1] || "Non détecté" }
            }
        }
    }
    Component { id: hako; HakoClicks {} }
    Component { id: toolsPage; ToolSettings { section: root.page } }
    Component { id: gameShiftPage; GameShiftSettings { onNavigate: page => root.go(page) } }
    Component { id: gamingPage; GamingSettings { onNavigate: page => root.go(page) } }
    Component { id: backupPage; BackupSettings {} }
    Component { id: maintenancePage; MaintenanceSettings { onNavigate: page => root.go(page) } }
    Component { id: driversPage; DriverSettings {} }
    Component { id: hashiPage; HashiSettings {} }
    Component { id: sharingPage; SharingSettings { onNetwork: root.go("connections") } }
    Component { id: peripheralPage; PeripheralSettings { onNavigate: page => root.go(page) } }
    Component { id: bootPage; BootSettings { onShowServices: root.go("services") } }
    Component { id: servicesPage; ServiceSettings {} }
    Component { id: printPage; PrintSettings {} }
    Component { id: diskPage; DiskSettings {} }
    Component { id: applicationPage; ApplicationSettings { startup: root.page === "autostart" } }
    Component { id: datePage; DateSettings {} }
    Component { id: inputPage; InputSettings { onOpenHako: root.go("hako") } }
    component Toggle: S.SettingRow {
        id: toggleRow
        required property string key
        property var source: root.state
        C.Switch {
            Accessible.name: toggleRow.label
            checked: !!toggleRow.source[toggleRow.key]
            onToggled: root.send(toggleRow.key, checked)
        }
    }
    component Choice: S.SettingRow {
        id: choice
        required property string key
        required property var options
        required property var values
        property var source: root.state
        C.ComboBox {
            width: 175; model: choice.options
            currentIndex: choice.values.indexOf(choice.source[choice.key])
            onActivated: index => root.send(choice.key, choice.values[index])
        }
    }
    Component {
        id: settings
        Column {
            spacing: 12
            enabled: !centerApi.pending && root.state.dark !== undefined
            S.Card {
                width: parent.width; visible: root.page === "desktop"
                Item {
                    width: parent.width; height: 126
                    Image {
                        anchors.fill: parent; anchors.margins: 10; asynchronous: true; clip: true
                        sourceSize.width: 900; fillMode: Image.PreserveAspectCrop
                        readonly property string file: root.state.scenes?.[root.state.wallpaper] || root.state.wallpaper || ""
                        source: file.startsWith("/") ? centerApi.imageUrl(file) : landscape
                    }
                }
                Choice { label: "Thème"; key: "dark"; options: ["Sombre","Clair"]; values: [true,false] }
                Choice {
                    label: "Fond d’écran"; key: "wallpaper"
                    values: {
                        const files = ["night","dawn","slate"].concat(root.state.wallpapers || [])
                        const current = root.state.wallpaper
                        if (current && !files.includes(current)) files.push(current)
                        return files
                    }
                    options: ["Nuit","Aube","Ardoise"].concat(values.slice(3).map(path => path.split("/").pop()))
                }
                S.SettingRow {
                    label: "Image personnelle"
                    S.Button { text: "Ajouter une image…"; onClicked: wallpaperPicker.open() }
                }
                Toggle { label: "Numéro du bureau"; key: "numbered" }
                S.SettingRow {
                    label: "Horloge de la barre du haut"
                    S.Button { text: "Date et heure"; onClicked: root.go("datetime") }
                }
                S.SettingRow { label: "Fond et horloge"; S.Button { text: "Rétablir"; onClicked: root.send("defaults",true) } }
            }
            S.Title { text: "Dock"; visible: root.page === "desktop" }
            S.Card {
                width: parent.width; visible: root.page === "desktop"
                Choice { label: "Taille des icônes"; key: "size"; options: ["Petite","Normale","Grande"]; values: [0,1,2] }
                Toggle { label: "Masquer automatiquement"; key: "autoHide" }
                Toggle { label: "Fond opaque"; key: "solid" }
                Toggle { label: "Repère des applications ouvertes"; key: "indicators" }
                S.SettingRow { label: "Réglages du dock"; S.Button { text: "Réinitialiser"; onClicked: root.send("resetDock",true) } }
            }
            S.Title { text: "Mado"; visible: root.page === "desktop" && root.mado.madoInterval !== undefined }
            S.Card {
                width: parent.width
                visible: root.page === "desktop" && root.mado.madoInterval !== undefined
                Toggle { label: "Charge du processeur"; key: "madoCpu"; source: root.mado }
                Toggle { label: "Température du processeur"; key: "madoCpuTemperature"; source: root.mado }
                Toggle { label: "Charge de la carte graphique"; key: "madoGpu"; source: root.mado }
                Toggle { label: "Température de la carte graphique"; key: "madoGpuTemperature"; source: root.mado }
                Toggle { label: "Occupation de la mémoire vive"; key: "madoRam"; source: root.mado }
                Toggle { label: "Consommation et fréquences, au survol"; key: "madoPower"; source: root.mado }
                Toggle { label: "Lecture en cours"; key: "madoMedia"; source: root.mado }
                Toggle { label: "Progression des applications"; key: "madoProgress"; source: root.mado }
                Choice {
                    label: "Intervalle de relevé"
                    description: "Sans capteur sélectionné, seules les activités des applications apparaissent."
                    key: "madoInterval"; source: root.mado
                    options: ["1 seconde", "2 secondes", "5 secondes", "10 secondes"]; values: [1,2,5,10]
                }
            }
            S.Card {
                width: parent.width; visible: root.page === "notifications"
                Toggle { label: "Ne pas déranger"; description: "Les alertes urgentes restent visibles."; first: true; key: "doNotDisturb"; source: root.notices }
                Choice { label: "Durée d’affichage"; enabled: root.notices.managed !== false; key: "noticeTimeout"; source: ({noticeTimeout:root.notices.timeout})
                    options: ["5 secondes","10 secondes","30 secondes","Jusqu’au clic"]; values: [5,10,30,0] }
            }
            S.Caption {
                width: parent.width; wrapMode: Text.Wrap
                visible: root.page === "notifications" && root.notices.managed === false
                text: "Votre configuration personnalisée de mako détermine la durée des notifications."
            }
            S.Caption {
                width: parent.width; wrapMode: Text.Wrap; visible: root.page === "power" && !!text
                text: [root.power.profiles?.length === 0 ? "Profils indisponibles. Vérifiez power-profiles-daemon." : "",
                       root.power.degraded ? "Performances limitées par la température ou l’alimentation." : "",
                       root.power.canSuspend === false ? "Mise en veille indisponible sur cet ordinateur." : ""].filter(Boolean).join("\n")
            }
            S.Card {
                width: parent.width; visible: root.page === "power"
                Choice { label: "Profil"; key: "profile"; source: root.power
                    visible: values.length > 0; values: root.power.profiles || []
                    options: values.map(v => v === "balanced" ? "Équilibré" : v === "performance" ? "Performance" : "Économie") }
                Choice { label: "Éteindre l’écran après"; key: "screenOff"; source: root.power
                    options: ["2 min","5 min","10 min","15 min","30 min","Jamais"]; values: [2,5,10,15,30,0] }
                Choice { label: "Mise en veille après"; key: "suspend"; source: root.power; visible: !!root.power.canSuspend
                    options: ["15 min","30 min","1 h","2 h","Jamais"]; values: [15,30,60,120,0] }
                Toggle { label: "Verrouiller à l’extinction de l’écran"; description: root.power.screenOff === 0 ? "L’écran ne s’éteint jamais." : ""; key: "autolock"; source: root.power }
                Toggle { label: "Verrouiller au réveil"; key: "lockOnResume"; source: root.power }
            }
            S.Title { visible: root.page === "power" && !!root.power.battery?.state; text: "Batterie" }
            S.Card {
                id: batteryCard
                width: parent.width; visible: root.page === "power" && !!root.power.battery?.state
                readonly property var cell: root.power.battery || ({})
                S.SettingRow {
                    first: true; label: "Charge"
                    S.Label {
                        color: S.Theme.textSecondary
                        text: batteryCard.cell.percent + " %" + ({charging: " · en charge", discharging: " · sur batterie",
                              full: " · chargée", idle: " · branchée"}[batteryCard.cell.state] || "")
                    }
                }
                S.SettingRow {
                    label: "Capacité par rapport à l’origine"; visible: batteryCard.cell.health > 0
                    S.Label { color: S.Theme.textSecondary; text: batteryCard.cell.health + " %" }
                }
                Toggle { label: "Économie d’énergie sur batterie"; key: "batterySaver"; source: root.power
                         description: "Profil Économie au débranchement, profil précédent au rebranchement." }
                Toggle { label: "Limiter la charge"; key: "chargeLimit"; source: root.power; visible: root.power.chargeLimit !== undefined
                         description: "Préserve la batterie : la charge s’arrête vers " + root.power.chargeLevel + " %." }
            }
        }
    }
    S.NavButtons { onBack: root.back(); onForward: root.forward() }
}
