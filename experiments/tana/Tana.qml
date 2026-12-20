// Tana : logithèque de Sora (maquette design/maquettes/tana, variante A).
import QtQuick
import Sora.Controls as C
import Sora.UI as S

Rectangle {
    id: root
    color: S.Theme.window
    readonly property string windowTitle: "Tana"
    Window.onWindowChanged: if (Window.window) Window.window.title = windowTitle

    // Navigation : page courante et historique (bouton Retour, Alt+Gauche et Alt+Droite, boutons latéraux de la souris).
    property string page: typeof startPage === "string" ? startPage : "discover"
    property string categoryKey
    property string categoryFilter
    property string query
    property var history: []
    property var future: []
    property string installedFilter: ""
    readonly property color fallbackTint: "#5b6b84"  // fixe : fond de l'icône de repli
    readonly property color flathubTone: "#7aa7e0"  // fixe : couleur d'identité de la source
    readonly property color debianTone: "#d77a95"  // fixe : couleur d'identité de la source
    readonly property color appimageTone: "#9fb6c9"  // fixe : couleur d'identité de la source

    function go(p, keepHistory) {
        if (keepHistory !== false && (p !== page || p === "app")) { history = history.concat([place()]); future = [] }
        page = p
    }
    function place() { return { page: page, key: categoryKey, filter: categoryFilter, id: tana.current.id || "" } }
    function restore(h) {
        categoryKey = h.key; categoryFilter = h.filter
        if (h.page === "app" && h.id) tana.openApp(h.id)
        page = h.page
    }
    function back() {
        if (!history.length) return
        const h = history[history.length - 1]
        history = history.slice(0, -1)
        future = future.concat([place()])
        restore(h)
    }
    function forward() {
        if (!future.length) return
        const h = future[future.length - 1]
        future = future.slice(0, -1)
        history = history.concat([place()])
        restore(h)
    }
    // Depuis la liste d'une source, la fiche propose d'abord cette source.
    function openApp(id) {
        const from = page === "category" && categoryKey.startsWith("origin:") ? categoryKey.slice(7) : ""
        tana.openApp(id); appPage.chosen = from; go("app")
    }
    function openCategory(key) { categoryKey = key; categoryFilter = ""; go("category") }
    function originTitle(o) { return o === "flathub" ? "Flathub" : o === "debian" ? "Debian" : o === "sora" ? "Sora" : o === "appimage" ? "AppImage" : o }
    function originTone(o) { return o === "flathub" ? flathubTone : o === "debian" ? debianTone : o === "sora" ? S.Theme.accent : appimageTone }

    Keys.onPressed: e => {
        if ((e.modifiers & Qt.AltModifier) && e.key === Qt.Key_Left) { back(); e.accepted = true }
        else if ((e.modifiers & Qt.AltModifier) && e.key === Qt.Key_Right) { forward(); e.accepted = true }
        else if ((e.modifiers & Qt.ControlModifier) && e.key === Qt.Key_F) { searchInput.forceActiveFocus(); e.accepted = true }
    }
    Component.onCompleted: forceActiveFocus()

    // ---------- composants ----------
    // Textes du catalogue : toujours en texte brut (jamais interprétés comme du HTML).
    component Txt: S.Label { elide: Text.ElideRight; textFormat: Text.PlainText }
    component Dim: S.Caption { textFormat: Text.PlainText }
    component Heading: S.Title { textFormat: Text.PlainText }
    component PageTitle: S.PageTitle { textFormat: Text.PlainText }
    // Icône d'application : image du catalogue, sinon tuile et initiale (Sora.UI).
    component AppIcon: S.AppIcon { tint: root.fallbackTint }
    component Badge: Rectangle {
        property string text
        property color tone: S.Theme.textSecondary
        width: badgeLabel.implicitWidth + 14; height: 19; radius: 9.5
        color: Qt.rgba(tone.r, tone.g, tone.b, 0.16)
        Text {
            id: badgeLabel; anchors.centerIn: parent; text: parent.text; color: Qt.lighter(parent.tone, 1.15)
            font.family: S.Theme.font; font.pixelSize: 11; font.weight: Font.Medium
        }
    }
    // Carte d'application (listes, catégories, recherche).
    component AppCard: Rectangle {
        id: card
        property var app
        radius: S.Theme.radiusCard
        color: cardHover.hovered ? S.Theme.cardHover : S.Theme.card
        border.color: S.Theme.line
        Behavior on color { ColorAnimation { duration: S.Theme.durationFast } }
        Accessible.role: Accessible.Button
        Accessible.name: app ? app.name : ""
        AppIcon { x: 14; anchors.verticalCenter: parent.verticalCenter; source: card.app ? card.app.icon : ""; name: card.app ? card.app.name : "" }
        Txt { x: 70; y: 14; width: parent.width - 84; text: card.app ? card.app.name : ""; font.weight: Font.Medium }
        Dim { x: 70; y: 33; width: parent.width - 84; text: card.app ? card.app.summary : "" }
        Row {
            x: 70; y: 52; spacing: 6
            Repeater {
                model: card.app ? card.app.origins : []
                Badge { required property string modelData; text: root.originTitle(modelData); tone: root.originTone(modelData) }
            }
            Dim { visible: card.app && card.app.installed; text: "✓ Installée"; color: S.Theme.success; anchors.verticalCenter: parent.verticalCenter }
        }
        HoverHandler { id: cardHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: root.openApp(card.app.id) }
    }
    component Chip: Rectangle {
        property string text
        property bool active
        property color tone: S.Theme.accent
        signal clicked()
        width: chipLabel.implicitWidth + 26; height: 30; radius: 15
        color: active ? tone : chipHover.hovered ? S.Theme.hover : S.Theme.control
        Text {
            id: chipLabel; anchors.centerIn: parent; text: parent.text; color: parent.active ? (Qt.colorEqual(parent.tone, S.Theme.accent) ? S.Theme.accentText : S.Theme.tintText) : S.Theme.text
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; font.weight: parent.active ? Font.DemiBold : Font.Normal
        }
        HoverHandler { id: chipHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: parent.clicked() }
    }
    component Row2: Item {   // rangée de carte : titre, détail, contenu à droite
        property alias title: rowTitle.text
        property alias detail: rowDetail.text
        property bool first: false
        default property alias trailing: trailingRow.data
        width: parent ? parent.width : 0; height: 56
        Rectangle { visible: !parent.first; width: parent.width - 32; x: 16; height: 1; color: S.Theme.line }
        Txt { id: rowTitle; x: 16; y: rowDetail.text ? 10 : 19; width: parent.width - trailingRow.width - 48 }
        Dim { id: rowDetail; x: 16; y: 30; width: parent.width - trailingRow.width - 48; visible: text.length > 0 }
        Row { id: trailingRow; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; spacing: 10 }
    }
    // Interrupteur relié à une valeur extérieure (rétabli après chaque bascule).
    component BoundSwitch: S.Switch {
        id: bound
        property bool value
        property bool busy: false
        signal changed(bool on)
        checked: value
        opacity: busy ? 0.5 : 1
        onToggled: on => { if (busy) { checked = Qt.binding(() => bound.value); return } bound.changed(on); checked = Qt.binding(() => bound.value) }
    }

    // ---------- barre latérale ----------
    Rectangle {
        id: side
        width: 216; height: parent.height; color: S.Theme.sidebar
        Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: S.Theme.sideEdge }
        Flickable {
            anchors.fill: parent; anchors.topMargin: 12; contentHeight: sideColumn.height + 20; clip: true
            Column {
                id: sideColumn
                x: 10; width: side.width - 20; spacing: 2
                S.SidebarItem { icon: "star"; label: "Découvrir"; selected: root.page === "discover" || root.page === "search"; onClicked: { root.history = []; root.future = []; root.page = "discover" } }
                Item {
                    width: parent.width; height: updItem.height
                    S.SidebarItem { id: updItem; icon: "refresh"; label: "Mises à jour"; selected: root.page === "updates"; onClicked: root.go("updates") }
                    Rectangle {
                        visible: tana.updateCount > 0
                        anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(20, countLabel.implicitWidth + 10); height: 18; radius: 9
                        color: tana.securityCount > 0 ? S.Theme.danger : S.Theme.accent
                        Text { id: countLabel; anchors.centerIn: parent; text: tana.updateCount; color: tana.securityCount > 0 ? S.Theme.dangerText : S.Theme.accentText; font.family: S.Theme.font; font.pixelSize: 11; font.weight: Font.DemiBold }
                    }
                }
                S.SidebarItem { icon: "list"; label: "Installées"; selected: root.page === "installed"; onClicked: root.go("installed") }
                S.SidebarItem { icon: "sliders"; label: "Sources"; selected: root.page === "sources"; onClicked: root.go("sources") }
                S.SidebarHeading { text: "Catégories"; topPadding: 12 }
                Repeater {
                    model: tana.categories
                    S.SidebarItem {
                        required property var modelData
                        icon: modelData.glyph; label: modelData.title; tint: modelData.tint
                        selected: root.page === "category" && root.categoryKey === modelData.key
                        onClicked: root.openCategory(modelData.key)
                    }
                }
                S.SidebarHeading { text: "Par source"; topPadding: 12; visible: tana.origins.length > 0 }
                Repeater {
                    model: tana.origins
                    S.SidebarItem {
                        required property var modelData
                        icon: modelData.glyph; label: modelData.title; tint: modelData.tint
                        selected: root.page === "category" && root.categoryKey === modelData.key
                        onClicked: root.openCategory(modelData.key)
                    }
                }
            }
        }
    }

    // ---------- en-tête : retour et recherche ----------
    Item {
        id: head
        x: side.width; width: parent.width - side.width; height: S.Theme.headerHeight
        S.IconButton {
            x: 16; anchors.verticalCenter: parent.verticalCenter
            icon: "back"; name: "Retour (Alt+Gauche)"; enabled: root.history.length > 0; visible: enabled
            onClicked: root.back()
        }
        Rectangle {
            anchors.centerIn: parent; width: Math.min(420, parent.width - 140); height: 32; radius: S.Theme.radiusControl
            color: S.Theme.field; border.color: searchInput.activeFocus ? S.Theme.accent : S.Theme.border
            S.Glyph { x: 10; anchors.verticalCenter: parent.verticalCenter; kind: "search" }
            TextInput {
                id: searchInput
                x: 34; width: parent.width - 66; anchors.verticalCenter: parent.verticalCenter; clip: true
                color: S.Theme.text; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; selectByMouse: true
                selectionColor: S.Theme.selection
                Accessible.name: "Rechercher une application"
                onTextEdited: searchDelay.restart()
                Keys.onEscapePressed: { text = ""; root.query = ""; if (root.page === "search") root.back(); root.forceActiveFocus() }
                Keys.onReturnPressed: searchDelay.triggered()
            }
            Txt { x: 34; anchors.verticalCenter: parent.verticalCenter; visible: !searchInput.text; text: "Rechercher une application"; color: S.Theme.textDisabled }
            S.IconButton {
                visible: searchInput.text.length > 0
                anchors.right: parent.right; anchors.rightMargin: 3; anchors.verticalCenter: parent.verticalCenter
                width: 26; height: 26; icon: "close"; name: "Effacer"
                onClicked: { searchInput.text = ""; root.query = ""; if (root.page === "search") root.back() }
            }
            Timer {
                id: searchDelay; interval: 250
                onTriggered: {
                    root.query = searchInput.text.trim()
                    if (root.query.length && root.page !== "search") root.go("search")
                    else if (!root.query.length && root.page === "search") root.back()
                }
            }
        }
    }

    // ---------- contenu ----------
    Item {
        id: body
        x: side.width; y: head.height; width: parent.width - side.width; height: parent.height - head.height - jobsPanel.height
        clip: true

        // Chargement initial
        Column {
            visible: tana.loading
            anchors.centerIn: parent; spacing: 12
            Txt { anchors.horizontalCenter: parent.horizontalCenter; text: "Chargement du catalogue…"; color: S.Theme.textSecondary }
            Rectangle {
                width: 180; height: 5; radius: 2.5; color: S.Theme.control
                Rectangle {
                    width: 50; height: parent.height; radius: parent.radius; color: S.Theme.accent
                    SequentialAnimation on x { loops: Animation.Infinite; running: tana.loading
                        NumberAnimation { from: 0; to: 130; duration: 800; easing.type: Easing.InOutQuad }
                        NumberAnimation { from: 130; to: 0; duration: 800; easing.type: Easing.InOutQuad } }
                }
            }
        }

        // ===== Découvrir =====
        Flickable {
            id: discover
            visible: !tana.loading && root.page === "discover"
            anchors.fill: parent; contentHeight: discoverColumn.height + 32; clip: true
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            Column {
                id: discoverColumn
                x: 28; y: 6; width: discover.width - 56; spacing: 20
                Txt { visible: tana.loadError.length > 0; width: parent.width; wrapMode: Text.Wrap; text: tana.loadError; color: S.Theme.danger }
                Rectangle {
                    visible: tana.updateCount > 0
                    width: parent.width; height: 54; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                    S.Glyph { x: 18; anchors.verticalCenter: parent.verticalCenter; kind: "refresh"; ink: tana.securityCount ? S.Theme.danger : S.Theme.accent }
                    Txt { x: 46; y: 10; text: tana.updateCount > 1 ? tana.updateCount + " mises à jour disponibles" : "Une mise à jour disponible"; font.weight: Font.Medium }
                    Dim { x: 46; y: 29; width: parent.width - 160; text: tana.securityCount ? (tana.securityCount > 1 ? "Dont " + tana.securityCount + " correctifs de sécurité" : "Dont un correctif de sécurité") : "Applications et système" }
                    S.Button { anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; text: "Voir"; onClicked: root.go("updates") }
                }
                Heading { text: "Applications appréciées"; visible: tana.featured.length > 0 }
                Grid {
                    columns: width > 900 ? 3 : 2; columnSpacing: 12; rowSpacing: 12; width: parent.width
                    Repeater {
                        model: tana.featured
                        AppCard { required property var modelData; app: modelData; width: (parent.width - (parent.columns - 1) * 12) / parent.columns; height: 78 }
                    }
                }
                Heading { text: "Nouvelles versions"; visible: tana.recent.length > 0 }
                Grid {
                    columns: width > 900 ? 4 : 3; columnSpacing: 12; rowSpacing: 12; width: parent.width
                    Repeater {
                        model: tana.recent
                        Rectangle {
                            id: tile
                            required property var modelData
                            width: (parent.width - (parent.columns - 1) * 12) / parent.columns; height: 116; radius: S.Theme.radiusCard
                            color: tileHover.hovered ? S.Theme.cardHover : S.Theme.card; border.color: S.Theme.line
                            AppIcon { x: 14; y: 14; size: 40; source: tile.modelData.icon; name: tile.modelData.name }
                            Txt { x: 14; y: 64; width: parent.width - 28; text: tile.modelData.name; font.weight: Font.Medium }
                            Dim { x: 14; y: 84; width: parent.width - 28; text: tile.modelData.version ? "Version " + tile.modelData.version : tile.modelData.summary }
                            HoverHandler { id: tileHover; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: root.openApp(tile.modelData.id) }
                        }
                    }
                }
            }
        }

        // ===== Catégorie et recherche : grille de cartes =====
        GridView {
            id: listing
            visible: !tana.loading && (root.page === "category" || root.page === "search")
            anchors.fill: parent; anchors.leftMargin: 28; anchors.rightMargin: 16
            clip: true
            readonly property int columns: width > 900 ? 3 : 2
            cellWidth: (width - 12) / columns; cellHeight: 90
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            readonly property var cat: { for (const list of [tana.categories, tana.origins]) for (const c of list) if (c.key === root.categoryKey) return c; return null }
            model: root.page === "search" ? tana.search(root.query)
                 : root.page === "category" && cat ? (tana.loading, tana.installed, tana.category(root.categoryKey, root.categoryFilter)) : []
            header: Item {
                width: listing.width - 12
                height: root.page === "search" ? 52 : 232
                Column {
                    visible: root.page === "search"
                    y: 6; spacing: 4
                    PageTitle { text: "Résultats pour « " + root.query + " »" }
                    Dim { text: listing.count ? (listing.count > 1 ? listing.count + " applications" : "Une application") : "Aucune application trouvée"; font.pixelSize: S.Theme.fontBody }
                }
                Rectangle {
                    id: banner
                    visible: root.page === "category" && !!listing.cat
                    y: 6; width: parent.width; height: 150; radius: S.Theme.radiusCard; clip: true
                    readonly property color tint: listing.cat ? listing.cat.tint : S.Theme.accent
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0; color: Qt.darker(banner.tint, 1.35) }
                        GradientStop { position: 0.6; color: banner.tint }
                        GradientStop { position: 1; color: Qt.lighter(banner.tint, 1.3) }
                    }
                    S.Glyph { x: parent.width - 230; y: -30; width: 220; height: 220; kind: listing.cat ? listing.cat.glyph : ""; ink: Qt.alpha(S.Theme.tintText, 0.15); rotation: -14 }
                    S.Glyph { x: parent.width - 350; y: 70; width: 110; height: 110; kind: listing.cat ? listing.cat.glyph : ""; ink: Qt.alpha(S.Theme.tintText, 0.08); rotation: 10 }
                    Rectangle {
                        x: 24; y: 24; width: 44; height: 44; radius: 12; color: Qt.alpha(S.Theme.tintText, 0.17)
                        S.Glyph { anchors.centerIn: parent; width: 26; height: 26; kind: listing.cat ? listing.cat.glyph : ""; ink: S.Theme.tintText }
                    }
                    Text { x: 24; y: 82; text: listing.cat ? listing.cat.title : ""; color: S.Theme.tintText; font.family: S.Theme.font; font.pixelSize: 26; font.weight: Font.Bold }
                    Text {
                        x: 24; y: 116; color: Qt.alpha(S.Theme.tintText, 0.9); font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                        text: listing.cat ? listing.cat.subtitle + " · " + (listing.count > 1 ? listing.count + " applications" : listing.count + " application") : ""
                    }
                }
                Flow {
                    visible: root.page === "category"
                    y: 172; width: parent.width; spacing: 8
                    Chip { text: "Tout"; active: root.categoryFilter === ""; tone: banner.tint; onClicked: root.categoryFilter = "" }
                    Repeater {
                        model: listing.cat ? listing.cat.filters : []
                        Chip { required property string modelData; text: modelData; active: root.categoryFilter === modelData; tone: banner.tint; onClicked: root.categoryFilter = modelData }
                    }
                }
            }
            delegate: Item {
                required property var modelData
                width: listing.cellWidth; height: listing.cellHeight
                AppCard { app: parent.modelData; width: parent.width - 12; height: 78 }
            }
            onModelChanged: positionViewAtBeginning()
        }

        // ===== Fiche =====
        Flickable {
            id: appPage
            visible: !tana.loading && root.page === "app"
            anchors.fill: parent; contentHeight: appColumn.height + 40; clip: true
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            readonly property var app: tana.current
            readonly property var offers: app.offers || []
            property string chosen: ""
            readonly property string origin: chosen && offers.some(o => o.origin === chosen) ? chosen : (app.recommended || (offers.length ? offers[0].origin : app.origin || ""))
            readonly property var offer: { for (const o of offers) if (o.origin === origin) return o; return null }
            readonly property var installedOffer: { for (const o of offers) if (o.installed) return o; return null }
            readonly property bool external: (app.id || "").indexOf(":") >= 0
            readonly property var job: { for (const j of tana.jobs) if (j.appId === app.id) return j; return null }
            onAppChanged: if (!app.id || chosen && !offers.some(o => o.origin === chosen)) chosen = ""
            Column {
                id: appColumn
                x: 28; y: 10; width: appPage.width - 56; spacing: 22
                Item {
                    width: parent.width; height: Math.max(96, action.height)
                    AppIcon { size: 80; source: appPage.app.icon || ""; name: appPage.app.name || "" }
                    Column {
                        x: 100; width: parent.width - 100 - action.width - 20; spacing: 6
                        Txt { width: parent.width; text: appPage.app.name || ""; font.pixelSize: 22; font.weight: Font.DemiBold }
                        Dim { width: parent.width; text: [appPage.app.developer, appPage.app.summary].filter(x => x).join(" · "); font.pixelSize: S.Theme.fontBody }
                        Row {
                            spacing: 6
                            Badge { visible: !!appPage.offer || appPage.external; text: root.originTitle(appPage.origin) + (appPage.origin === "flathub" && appPage.app.verified ? " · éditeur vérifié" : ""); tone: root.originTone(appPage.origin) }
                            Badge { visible: !!appPage.app.license; text: appPage.app.free ? "Logiciel libre" : appPage.app.license === "Propriétaire" ? "Propriétaire" : "Licence " + appPage.app.license; tone: appPage.app.free ? S.Theme.success : S.Theme.warning }
                        }
                    }
                    Column {
                        id: action
                        anchors.right: parent.right; width: 290; spacing: 8
                        // Opération en cours
                        Rectangle {
                            visible: !!appPage.job
                            width: parent.width; height: 58; radius: S.Theme.radiusControl; color: S.Theme.control
                            Dim { x: 12; y: 9; width: parent.width - 50; text: appPage.job ? appPage.job.detail : "" }
                            Rectangle {
                                x: 12; y: 34; width: parent.width - 54; height: 5; radius: 2.5; color: S.Theme.control
                                Rectangle {
                                    height: parent.height; radius: parent.radius; color: S.Theme.accent
                                    width: appPage.job && appPage.job.progress >= 0 ? Math.max(height, parent.width * appPage.job.progress) : parent.width * 0.3
                                    Behavior on width { NumberAnimation { duration: 200 } }
                                }
                            }
                            S.IconButton { anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter; width: 26; height: 26; icon: "close"; name: "Annuler"; onClicked: tana.cancel(appPage.job.id) }
                        }
                        Row {
                            visible: !appPage.job
                            anchors.right: parent.right; spacing: 8
                            S.Button {
                                visible: !!appPage.installedOffer || appPage.external
                                text: "Désinstaller"
                                onClicked: confirm.ask("Désinstaller « " + appPage.app.name + " » ?",
                                                       appPage.external ? "Le programme sera retiré." : "Ses réglages personnels sont conservés.",
                                                       "Désinstaller", () => tana.remove(appPage.app.id, appPage.installedOffer ? appPage.installedOffer.origin : ""))
                            }
                            S.Button {
                                visible: (!!appPage.installedOffer || appPage.external) && !appPage.app.windowless
                                primary: true; text: "Ouvrir"; implicitWidth: 110
                                onClicked: tana.launch(appPage.app.id)
                            }
                            S.Button {
                                visible: !appPage.installedOffer && !appPage.external
                                primary: true; text: "Installer"; implicitWidth: 150; enabled: !!appPage.offer
                                onClicked: tana.install(appPage.app.id, appPage.origin)
                            }
                        }
                        // Choix de la source (quand l'application existe à deux endroits)
                        Repeater {
                            model: !appPage.installedOffer && !appPage.external && !appPage.job && appPage.offers.length > 1 ? appPage.offers : []
                            Rectangle {
                                id: offerRow
                                required property var modelData
                                readonly property bool active: appPage.origin === modelData.origin
                                width: action.width; height: 46; radius: S.Theme.radiusControl
                                color: active ? S.Theme.selection : offerHover.hovered ? S.Theme.control : "transparent"
                                border.color: active ? S.Theme.accent : S.Theme.border
                                Rectangle {
                                    x: 12; anchors.verticalCenter: parent.verticalCenter; width: 14; height: 14; radius: 7
                                    color: "transparent"; border.color: offerRow.active ? S.Theme.accent : S.Theme.textSecondary; border.width: 1.5
                                    Rectangle { anchors.centerIn: parent; width: 6; height: 6; radius: 3; color: S.Theme.accent; visible: offerRow.active }
                                }
                                Txt { x: 36; y: 6; width: parent.width - 46; text: root.originTitle(offerRow.modelData.origin) + (appPage.app.recommended === offerRow.modelData.origin ? " · recommandée" : ""); font.weight: Font.Medium }
                                Dim { x: 36; y: 25; width: parent.width - 46
                                      text: (offerRow.modelData.version ? "Version " + offerRow.modelData.version + " · " : "")
                                            + (offerRow.modelData.origin === "flathub" ? "isolée du système" : "intégrée au système") }
                                HoverHandler { id: offerHover; cursorShape: Qt.PointingHandCursor }
                                TapHandler { onTapped: appPage.chosen = offerRow.modelData.origin }
                            }
                        }
                        Dim {
                            visible: !!appPage.installedOffer
                            anchors.right: parent.right
                            text: appPage.installedOffer ? "Installée depuis " + root.originTitle(appPage.installedOffer.origin) + (appPage.installedOffer.version ? " · version " + appPage.installedOffer.version : "") : ""
                        }
                        Dim {
                            visible: !appPage.installedOffer && !appPage.external && appPage.offers.length === 1
                            anchors.right: parent.right
                            text: appPage.offer ? root.originTitle(appPage.offer.origin) + (appPage.offer.version ? " · version " + appPage.offer.version : "") : ""
                        }
                    }
                }
                // Captures d'écran
                ListView {
                    id: shots
                    // Captures introuvables (adresses Debian périmées) : zone masquée.
                    // (hauteur nulle plutôt qu'invisible : une liste invisible ne crée pas ses éléments)
                    visible: count > 0
                    width: parent.width; height: contentWidth > 40 ? 250 : 0; orientation: ListView.Horizontal; clip: true
                    model: appPage.app.screenshots || []
                    C.ScrollBar.horizontal: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
                    // Écart porté par chaque élément : une capture introuvable prend une largeur nulle.
                    delegate: Item {
                        id: shotSlot
                        required property string modelData
                        readonly property bool failed: shotImage.status === Image.Error
                        height: 236; width: failed ? 0 : shot.width + 12
                        Rectangle {
                            id: shot
                            visible: !shotSlot.failed
                            height: 236; width: Math.max(160, shotImage.status === Image.Ready ? shotImage.paintedWidth : 380)
                            radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line; clip: true
                            Image {
                                id: shotImage
                                anchors.centerIn: parent; height: parent.height; source: shotSlot.modelData; asynchronous: true
                                fillMode: Image.PreserveAspectFit; sourceSize.height: 472; smooth: true
                            }
                            Dim { anchors.centerIn: parent; visible: shotImage.status === Image.Loading; text: "Chargement…" }
                            TapHandler { onTapped: { viewer.source = shotSlot.modelData; viewer.visible = true } }
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                        }
                    }
                }
                Row {
                    width: parent.width; spacing: 24
                    Column {
                        width: permissionsCard.visible ? parent.width - permissionsCard.width - 24 : parent.width; spacing: 10
                        Heading { text: "Description"; visible: !!appPage.app.description }
                        Text {
                            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.RichText; lineHeight: 1.2
                            color: S.Theme.text; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                            text: appPage.app.description || ""
                            onLinkActivated: link => Qt.openUrlExternally(link)
                        }
                        Item { width: 1; height: 4 }
                        Heading { text: "Informations"; visible: !appPage.external }
                        Grid {
                            visible: !appPage.external
                            columns: 2; columnSpacing: 30; rowSpacing: 6
                            Dim { text: "Licence" } Txt { text: appPage.app.license || "Non précisée" }
                            Dim { text: "Dernière version"; visible: !!appPage.app.released } Txt { text: appPage.app.released || ""; visible: !!appPage.app.released }
                            Dim { text: "Éditeur"; visible: !!appPage.app.developer } Txt { text: appPage.app.developer || ""; visible: !!appPage.app.developer }
                            Dim { text: "Site web"; visible: !!appPage.app.homepage }
                            Text {
                                visible: !!appPage.app.homepage; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                                color: S.Theme.accent; text: appPage.app.homepage || ""; font.underline: linkHover.hovered
                                HoverHandler { id: linkHover; cursorShape: Qt.PointingHandCursor }
                                TapHandler { onTapped: Qt.openUrlExternally(appPage.app.homepage) }
                            }
                        }
                    }
                    // Autorisations Flatpak
                    Rectangle {
                        id: permissionsCard
                        visible: appPage.origin === "flathub" && !appPage.external && (tana.permissions.length > 0 || tana.permissionsLoading)
                        width: Math.min(380, parent.width * 0.42); height: permColumn.height + 28; radius: S.Theme.radiusCard
                        color: S.Theme.card; border.color: S.Theme.line
                        Column {
                            id: permColumn
                            x: 16; y: 14; width: parent.width - 32; spacing: 2
                            Heading { text: "Autorisations" }
                            Dim { width: parent.width; wrapMode: Text.Wrap; bottomPadding: 8
                                  text: tana.permissionsLoading ? "Lecture…" : appPage.installedOffer ? "Modifiables à tout moment, pour votre compte" : "Demandées par l'application ; modifiables après installation" }
                            Repeater {
                                model: tana.permissions
                                Item {
                                    id: perm
                                    required property var modelData
                                    width: permColumn.width; height: 40
                                    S.Glyph { y: 11; kind: perm.modelData.glyph; ink: perm.modelData.sensitive ? S.Theme.warning : perm.modelData.granted ? S.Theme.accent : S.Theme.textDisabled }
                                    Txt { x: 28; y: 3; width: parent.width - 80; text: perm.modelData.title; color: perm.modelData.granted ? S.Theme.text : S.Theme.textDisabled }
                                    Dim { x: 28; y: 21; width: parent.width - 80; text: perm.modelData.detail; font.pixelSize: 11 }
                                    BoundSwitch {
                                        visible: perm.modelData.adjustable && !!appPage.installedOffer
                                        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                        name: perm.modelData.title; value: perm.modelData.granted
                                        onChanged: on => tana.setPermission(perm.modelData.key, on)
                                    }
                                    Dim {
                                        visible: !perm.modelData.adjustable || !appPage.installedOffer
                                        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                        text: perm.modelData.granted ? (perm.modelData.adjustable ? "Demandé" : "") : "Retiré"
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // ===== Mises à jour =====
        Flickable {
            id: updatesPage
            visible: !tana.loading && root.page === "updates"
            anchors.fill: parent; contentHeight: updColumn.height + 40; clip: true
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            readonly property var job: { for (const j of tana.jobs) if (j.appId === "updates") return j; return null }
            Column {
                id: updColumn
                x: 28; y: 6; width: updatesPage.width - 56; spacing: 18
                Item {
                    width: parent.width; height: 52
                    PageTitle { text: "Mises à jour" }
                    Dim { y: 30; width: parent.width - 260; text: tana.checking ? "Recherche des mises à jour…" : tana.updateSummary; font.pixelSize: S.Theme.fontBody }
                    Row {
                        anchors.right: parent.right; y: 2; spacing: 8
                        S.IconButton { width: 32; height: 32; icon: "refresh"; name: "Rechercher des mises à jour"; enabled: !tana.checking && !updatesPage.job; onClicked: tana.checkUpdates(true) }
                        S.Button { text: "Tout mettre à jour"; primary: true; enabled: tana.updateCount > 0 && !updatesPage.job && !tana.checking; onClicked: tana.updateAll() }
                    }
                }
                Rectangle {
                    visible: tana.restartNeeded
                    width: parent.width; height: 48; radius: S.Theme.radiusCard; color: Qt.rgba(0.89, 0.70, 0.39, 0.12); border.color: Qt.rgba(0.89, 0.70, 0.39, 0.35)
                    Txt { x: 16; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 32; color: S.Theme.warning
                          text: "Le noyau ou une bibliothèque du système a été mis à jour : redémarrez quand vous le souhaitez." }
                }
                Rectangle {
                    visible: !!updatesPage.job
                    width: parent.width; height: 58; radius: S.Theme.radiusCard; color: S.Theme.card; border.color: S.Theme.line
                    Txt { x: 16; y: 10; width: parent.width - 80; text: updatesPage.job ? updatesPage.job.detail : "" }
                    Rectangle {
                        x: 16; y: 34; width: parent.width - 80; height: 5; radius: 2.5; color: S.Theme.control
                        Rectangle { height: parent.height; radius: parent.radius; color: S.Theme.accent
                                    width: updatesPage.job && updatesPage.job.progress >= 0 ? Math.max(height, parent.width * updatesPage.job.progress) : parent.width * 0.25 }
                    }
                    S.IconButton { anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; icon: "close"; name: "Annuler"; onClicked: tana.cancel(updatesPage.job.id) }
                }
                S.Card {
                    visible: tana.updates.length > 0
                    width: parent.width
                    Repeater {
                        model: tana.updates
                        Item {
                            id: upd
                            required property var modelData
                            required property int index
                            width: parent.width; height: 62
                            Rectangle { visible: upd.index > 0; width: parent.width - 32; x: 16; height: 1; color: S.Theme.line }
                            AppIcon { x: 16; anchors.verticalCenter: parent.verticalCenter; size: 36; source: upd.modelData.icon; name: upd.modelData.letter || upd.modelData.name; tint: upd.modelData.tint || root.fallbackTint }
                            Txt { x: 66; y: 12; width: parent.width - 300; text: upd.modelData.name; font.weight: Font.Medium }
                            Dim { x: 66; y: 32; width: parent.width - 300; text: upd.modelData.detail }
                            Row {
                                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; spacing: 14
                                Badge { anchors.verticalCenter: parent.verticalCenter; text: upd.modelData.security ? "Sécurité" : root.originTitle(upd.modelData.origin); tone: upd.modelData.security ? S.Theme.danger : root.originTone(upd.modelData.origin) }
                                Dim { anchors.verticalCenter: parent.verticalCenter; width: 64; horizontalAlignment: Text.AlignRight; text: upd.modelData.size }
                            }
                        }
                    }
                }
                Column {
                    visible: !tana.updates.length && !tana.checking
                    width: parent.width; spacing: 6; topPadding: 30
                    S.Glyph { anchors.horizontalCenter: parent.horizontalCenter; width: 40; height: 40; kind: "refresh"; ink: S.Theme.success }
                    Txt { anchors.horizontalCenter: parent.horizontalCenter; text: "Tout est à jour"; font.weight: Font.Medium }
                }
                Heading { text: "Réglages"; topPadding: 8 }
                S.Card {
                    width: parent.width
                    Row2 {
                        first: true; title: "Installer les correctifs de sécurité automatiquement"
                        detail: "Debian uniquement, en arrière-plan, jamais de redémarrage imposé"
                        BoundSwitch { name: "Correctifs automatiques"; value: !!tana.sources.securityAuto; busy: tana.sourcesBusy; onChanged: on => tana.setSecurityAuto(on) }
                    }
                    Row2 {
                        title: "Prévenir des mises à jour disponibles"; detail: "Notification discrète, une fois par jour au plus"
                        BoundSwitch { name: "Notification"; value: tana.sources.notify !== false; onChanged: on => tana.setSetting("notify", on) }
                    }
                    Row2 {
                        title: "Mettre à jour les applications Flathub automatiquement"; detail: "Une fois par jour, en arrière-plan"
                        BoundSwitch { name: "Flathub automatique"; value: !!tana.sources.flathubAuto; onChanged: on => tana.setSetting("flathubAuto", on) }
                    }
                }
            }
        }

        // ===== Installées =====
        Flickable {
            id: installedPage
            visible: !tana.loading && root.page === "installed"
            anchors.fill: parent; contentHeight: instColumn.height + 40; clip: true
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            readonly property var rows: tana.installed.filter(a => !root.installedFilter || a.origin === root.installedFilter)
            Column {
                id: instColumn
                x: 28; y: 6; width: installedPage.width - 56; spacing: 18
                Item {
                    width: parent.width; height: 52
                    PageTitle { text: "Installées" }
                    Dim { y: 30; text: tana.installedSummary; font.pixelSize: S.Theme.fontBody }
                    S.Segmented {
                        anchors.right: parent.right; y: 4; segmentWidth: 78; name: "Origine"
                        options: ["Toutes", "Flathub", "Debian", "Sora", "AppImage"]
                        onActivated: i => root.installedFilter = ["", "flathub", "debian", "sora", "appimage"][i]
                    }
                }
                S.Card {
                    visible: installedPage.rows.length > 0
                    width: parent.width
                    Repeater {
                        model: installedPage.rows
                        Item {
                            id: inst
                            required property var modelData
                            required property int index
                            readonly property bool busy: tana.jobs.some(j => j.appId === modelData.id)
                            width: parent.width; height: 60
                            Rectangle { visible: inst.index > 0; width: parent.width - 32; x: 16; height: 1; color: S.Theme.line }
                            Rectangle { visible: instHover.hovered; anchors.fill: parent; anchors.margins: 1; radius: 8; color: S.Theme.control }
                            AppIcon { x: 16; anchors.verticalCenter: parent.verticalCenter; size: 36; source: inst.modelData.icon; name: inst.modelData.name }
                            Txt { x: 66; y: 11; width: parent.width - 420; text: inst.modelData.name; font.weight: Font.Medium }
                            Dim { x: 66; y: 31; width: parent.width - 420; text: inst.busy ? "Opération en cours…" : inst.modelData.summary }
                            Row {
                                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; spacing: 14
                                Row {
                                    id: instActions
                                    visible: instHover.hovered && !inst.busy; spacing: 8; anchors.verticalCenter: parent.verticalCenter
                                    S.Button { text: "Ouvrir"; onClicked: tana.launch(inst.modelData.id) }
                                    S.Button {
                                        text: "Désinstaller"
                                        onClicked: confirm.ask("Désinstaller « " + inst.modelData.name + " » ?", "Ses réglages personnels sont conservés.", "Désinstaller",
                                                               () => tana.remove(inst.modelData.id, inst.modelData.origin))
                                    }
                                }
                                Badge { anchors.verticalCenter: parent.verticalCenter; text: root.originTitle(inst.modelData.origin); tone: root.originTone(inst.modelData.origin) }
                                Dim { anchors.verticalCenter: parent.verticalCenter; width: 64; horizontalAlignment: Text.AlignRight; text: inst.modelData.size }
                            }
                            HoverHandler { id: instHover }
                            // Un clic sur Ouvrir / Désinstaller n'ouvre pas aussi la fiche.
                            TapHandler {
                                onTapped: point => {
                                    const p = inst.mapToItem(instActions, point.position.x, point.position.y)
                                    if (instActions.visible && instActions.contains(p)) return
                                    root.openApp(inst.modelData.id)
                                }
                            }
                        }
                    }
                }
            }
        }

        // ===== Sources =====
        Flickable {
            id: sourcesPage
            visible: !tana.loading && root.page === "sources"
            anchors.fill: parent; contentHeight: srcColumn.height + 40; clip: true
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            readonly property var src: tana.sources
            Column {
                id: srcColumn
                x: 28; y: 6; width: sourcesPage.width - 56; spacing: 14
                Item {
                    width: parent.width; height: 34
                    PageTitle { text: "Sources" }
                    Dim { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; visible: tana.sourcesBusy; text: "Modification en cours…"; font.pixelSize: S.Theme.fontBody }
                }
                S.Card {
                    width: parent.width
                    Row2 { first: true; title: "Debian " + (sourcesPage.src.codename === "trixie" ? "13 « Trixie »" : sourcesPage.src.codename || "")
                           detail: "Système et applications de base, mises à jour de sécurité"
                           Dim { text: "Toujours active" } }
                    Row2 { title: "Debian Backports"; detail: "Versions plus récentes de quelques logiciels (noyau, Mesa…), installées seulement à la demande"
                           BoundSwitch { name: "Backports"; value: !!sourcesPage.src.backports; busy: tana.sourcesBusy; onChanged: on => tana.setBackports(on) } }
                    Row2 { title: "Flathub"; detail: "Applications grand public récentes, isolées du système"
                           BoundSwitch { name: "Flathub"; value: tana.flathub; busy: tana.sourcesBusy; onChanged: on => tana.setFlathub(on) } }
                }
                Heading { text: "Dépôts d'éditeurs"; topPadding: 8 }
                Dim { width: parent.width; wrapMode: Text.Wrap; font.pixelSize: S.Theme.fontBody
                      text: "Liste tenue par Debian (extrepo) : adresses et clés de signature vérifiées. Les logiciels qui en viennent ne sont pas contrôlés par Debian." }
                S.Card {
                    width: parent.width
                    Repeater {
                        model: sourcesPage.src.repos || []
                        Row2 {
                            id: repoRow
                            required property var modelData
                            required property int index
                            first: index === 0
                            title: modelData.title; detail: modelData.detail
                            readonly property bool busy: tana.jobs.some(j => j.appId === "repo:" + modelData.name)
                            S.Button {
                                visible: repoRow.modelData.enabled && repoRow.modelData.software && !repoRow.modelData.installed
                                text: repoRow.busy ? "Installation…" : "Installer"; enabled: !repoRow.busy
                                onClicked: tana.installRepoSoftware(repoRow.modelData.name)
                            }
                            Dim { visible: repoRow.modelData.enabled && repoRow.modelData.installed; text: "✓ Installé"; color: S.Theme.success; anchors.verticalCenter: parent.verticalCenter }
                            BoundSwitch { visible: !repoRow.modelData.managed; anchors.verticalCenter: parent.verticalCenter; name: repoRow.modelData.title; value: repoRow.modelData.enabled; busy: tana.sourcesBusy
                                          onChanged: on => tana.setRepo(repoRow.modelData.name, on) }
                        }
                    }
                }
                Row {
                    spacing: 8
                    S.Button { text: "Autres dépôts d'éditeurs…"; onClicked: { tana.loadAllRepos(); reposDialog.open() } }
                    S.Button { text: "Ajouter une source manuellement…"; onClicked: sourceDialog.open() }
                }
                Heading { text: "Autres sources"; topPadding: 8; visible: (sourcesPage.src.custom || []).length > 0 }
                S.Card {
                    visible: (sourcesPage.src.custom || []).length > 0
                    width: parent.width
                    Repeater {
                        model: sourcesPage.src.custom || []
                        Row2 {
                            id: customRow
                            required property var modelData
                            required property int index
                            first: index === 0
                            title: modelData.uri; detail: modelData.suite + " · " + modelData.file
                            S.Button {
                                visible: customRow.modelData.removable; text: "Retirer"
                                onClicked: confirm.ask("Retirer cette source ?", customRow.modelData.uri, "Retirer", () => tana.removeSource(customRow.modelData.file))
                            }
                        }
                    }
                }
            }
        }
    }

    // ---------- opérations en cours (bas de la fenêtre) ----------
    Column {
        id: jobsPanel
        x: side.width; anchors.bottom: parent.bottom; width: parent.width - side.width
        Repeater {
            // L'opération déjà affichée dans la page (fiche, mises à jour) n'est pas répétée en bas.
            model: tana.jobs.filter(j => !(root.page === "app" && j.appId === tana.current.id) && !(root.page === "updates" && j.appId === "updates"))
            Item {
                id: job
                required property var modelData
                width: jobsPanel.width; height: 48
                Rectangle { width: parent.width; height: 1; color: S.Theme.line }
                Rectangle { anchors.fill: parent; anchors.topMargin: 1; color: S.Theme.sidebar; opacity: 0.4 }
                Txt { x: 16; y: 8; width: parent.width - jobDetail.implicitWidth - 84; text: job.modelData.title; font.pixelSize: S.Theme.fontSmall; font.weight: Font.Medium
                      color: job.modelData.waiting ? S.Theme.textSecondary : S.Theme.text }
                Dim { id: jobDetail; anchors.right: jobCancel.left; anchors.rightMargin: 12; y: 8; text: job.modelData.detail }
                Rectangle {
                    id: jobBar
                    x: 16; y: 30; width: parent.width - 68; height: 5; radius: 2.5; color: S.Theme.control
                    Rectangle {
                        id: jobFill
                        readonly property bool known: job.modelData.progress >= 0
                        height: parent.height; radius: parent.radius; visible: !job.modelData.waiting
                        color: S.Theme.accent
                        width: known ? Math.max(height, jobBar.width * job.modelData.progress) : jobBar.width * 0.25
                        Behavior on width { enabled: jobFill.known; NumberAnimation { duration: 200 } }
                        SequentialAnimation on x {
                            running: !jobFill.known && jobFill.visible; loops: Animation.Infinite
                            NumberAnimation { from: 0; to: jobBar.width * 0.75; duration: 900; easing.type: Easing.InOutQuad }
                            NumberAnimation { from: jobBar.width * 0.75; to: 0; duration: 900; easing.type: Easing.InOutQuad }
                        }
                        onKnownChanged: if (known) x = 0
                    }
                }
                S.IconButton { id: jobCancel; anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
                               width: 26; height: 26; icon: "close"; name: "Annuler"; onClicked: tana.cancel(job.modelData.id) }
            }
        }
    }

    // ---------- fenêtres ----------
    Rectangle {
        id: scrim
        anchors.fill: parent; color: S.Theme.scrim
        visible: viewer.visible
        TapHandler { onTapped: { if (viewer.visible) viewer.visible = false } }
    }
    // Fenêtre de dialogue de Tana : Dialog de Sora.Controls (carte, voile, Échap), contenu en colonne, boutons à droite.
    component Dialog: C.Dialog {
        id: dialog
        default property alias content: dialogBody.data
        property alias buttons: dialogButtons.data
        modal: true; focus: true; bottomPadding: 6
        width: Math.min(480, root.width - 40)
        closePolicy: C.Popup.CloseOnEscape
        onClosed: root.forceActiveFocus()
        contentItem: Column { id: dialogBody; spacing: 10 }
        footer: Item {
            implicitHeight: dialogButtons.height + 36
            Row { id: dialogButtons; anchors.right: parent.right; anchors.rightMargin: 20; anchors.verticalCenter: parent.verticalCenter; spacing: 8 }
        }
    }
    Dialog {
        id: confirm
        property string detail
        property string verb
        property var action
        function ask(t, d, v, a) { confirm.title = t; confirm.detail = d; confirm.verb = v; confirm.action = a; confirm.open() }
        Dim { width: parent.width; wrapMode: Text.Wrap; text: confirm.detail; font.pixelSize: S.Theme.fontBody }
        buttons: [
            S.Button { text: "Annuler"; onClicked: confirm.close() },
            S.Button { text: confirm.verb; primary: true; onClicked: { confirm.close(); confirm.action() } }
        ]
    }
    Dialog {
        id: sourceDialog
        title: "Ajouter une source"
        Dim { width: parent.width; wrapMode: Text.Wrap; font.pixelSize: S.Theme.fontBody
              text: "Collez la ligne deb de l’éditeur. Pour installer sa clé, indiquez aussi son adresse HTTPS et son empreinte complète." }
        S.TextField { id: sourceField; width: parent.width; placeholder: "deb [signed-by=…] https://…"; onAccepted: if (addSourceButton.enabled) addSourceButton.clicked() }
        S.TextField { id: keyUrl; width: parent.width; placeholder: "https://…/cle.asc (facultatif)" }
        S.TextField { id: keyFingerprint; width: parent.width; visible: keyUrl.text.length > 0; placeholder: "Empreinte de la clé (40 caractères hexadécimaux)" }
        Dim { visible: sourceField.text.length > 0 && !tana.validSource(sourceField.text); text: "Ligne non reconnue."; color: S.Theme.danger }
        buttons: [
            S.Button { text: "Annuler"; onClicked: sourceDialog.close() },
            S.Button { id: addSourceButton; text: "Ajouter"; primary: true; enabled: tana.validSource(sourceField.text)
                       onClicked: { tana.addSource(sourceField.text, keyUrl.text, keyUrl.text ? keyFingerprint.text : ""); keyUrl.text = ""; keyFingerprint.text = ""; sourceField.text = ""; sourceDialog.close() } }
        ]
    }
    Dialog {
        id: reposDialog
        title: "Dépôts d'éditeurs"
        height: Math.min(root.height - 60, 560)
        Dim { width: parent.width; wrapMode: Text.Wrap; font.pixelSize: S.Theme.fontBody
              text: tana.allRepos.length ? tana.allRepos.length + " dépôts connus de Debian. Activez seulement ceux dont vous avez besoin." : "Lecture de la liste…" }
        ListView {
            width: parent.width; height: reposDialog.height - 170; clip: true; model: tana.allRepos
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            delegate: Item {
                id: repo
                required property var modelData
                width: ListView.view.width - 12; height: 46
                Txt { y: 5; width: parent.width - 60; text: repo.modelData.name + (repo.modelData.free ? "" : " · non libre"); font.weight: Font.Medium }
                Dim { y: 24; width: parent.width - 60; text: repo.modelData.detail }
                BoundSwitch { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; name: repo.modelData.name
                              value: repo.modelData.enabled; busy: tana.sourcesBusy; onChanged: on => tana.setRepo(repo.modelData.name, on) }
            }
        }
        buttons: [ S.Button { text: "Fermer"; primary: true; onClicked: reposDialog.close() } ]
    }
    // Paquet .deb téléchargé (ouvert depuis Hako)
    Dialog {
        id: debDialog
        readonly property var deb: tana.debFile
        readonly property string alternative: deb.name ? (tana.loading, tana.flathubAlternative()) : ""
        // Ouvert par Tana quand Hako lui confie un .deb ; le fermer abandonne le fichier.
        onDebChanged: deb.path ? open() : close()
        Component.onCompleted: if (deb.path) open()
        onClosed: if (deb.path) tana.debFile = ({})
        title: deb.loading ? "Lecture du paquet…" : deb.error ? "Paquet illisible" : "Installer « " + (deb.name || deb.file) + " » ?"
        Dim { width: parent.width; text: [debDialog.deb.file, debDialog.deb.folder, debDialog.deb.fileSize].filter(x => x).join(" · ") }
        Txt { visible: !!debDialog.deb.error; width: parent.width; wrapMode: Text.Wrap; text: debDialog.deb.error || ""; color: S.Theme.danger }
        Rectangle {
            visible: !debDialog.deb.loading && !debDialog.deb.error
            width: parent.width; height: warnColumn.height + 20; radius: S.Theme.radiusControl
            color: Qt.rgba(0.89, 0.70, 0.39, 0.12); border.color: Qt.rgba(0.89, 0.70, 0.39, 0.35)
            Column {
                id: warnColumn
                x: 12; y: 10; width: parent.width - 24; spacing: 4
                Txt { text: "Fichier téléchargé, non vérifié par Debian"; color: S.Theme.warning; font.weight: Font.Medium }
                Dim { width: parent.width; wrapMode: Text.Wrap
                      text: "Il aura accès à tout le système." + (debDialog.alternative ? " Cette application existe aussi sur Flathub, isolée et mise à jour automatiquement." : "") }
            }
        }
        Grid {
            visible: !debDialog.deb.loading && !debDialog.deb.error
            columns: 2; columnSpacing: 24; rowSpacing: 5
            Dim { text: "Logiciel" } Txt { text: debDialog.deb.summary || debDialog.deb.name || ""; width: 300 }
            Dim { text: "Version" } Txt { text: debDialog.deb.version || "" }
            Dim { text: "À ajouter" }
            Txt { width: 300; wrapMode: Text.Wrap; text: debDialog.deb.simulation ? debDialog.deb.simulation
                       : (debDialog.deb.extra || []).length ? (debDialog.deb.extra.length > 1 ? debDialog.deb.extra.length + " paquets Debian (" : "1 paquet Debian (") + debDialog.deb.extra.slice(0, 3).join(", ") + ((debDialog.deb.extra.length > 3) ? ", …)" : ")")
                       : "Rien d'autre" }
        }
        buttons: [
            S.Button { text: "Annuler"; onClicked: { tana.debFile = ({}); root.forceActiveFocus() } },
            S.Button { visible: !!debDialog.alternative; text: "Voir sur Flathub"; onClicked: { const id = debDialog.alternative; tana.debFile = ({}); root.openApp(id) } },
            S.Button { text: "Installer"; primary: true; enabled: !debDialog.deb.loading && !debDialog.deb.error && !debDialog.deb.simulation
                       onClicked: tana.installDeb() }
        ]
    }
    // Capture agrandie
    Image {
        id: viewer
        visible: false
        anchors.centerIn: parent; width: parent.width - 80; height: parent.height - 80
        fillMode: Image.PreserveAspectFit; asynchronous: true
        TapHandler { onTapped: viewer.visible = false }
    }

    // ---------- avis ----------
    Rectangle {
        id: toast
        property bool error
        anchors.horizontalCenter: body.horizontalCenter; y: root.height - jobsPanel.height - height - 18
        width: Math.min(toastText.implicitWidth + 32, root.width - side.width - 40); height: 40; radius: 10
        color: S.Theme.menu; border.color: error ? S.Theme.danger : S.Theme.menuBorder
        opacity: 0; visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: S.Theme.durationNormal } }
        Txt { id: toastText; anchors.centerIn: parent; width: Math.min(implicitWidth, parent.width - 32); color: toast.error ? S.Theme.danger : S.Theme.text }
        Timer { id: toastTimer; interval: 5000; onTriggered: toast.opacity = 0 }
        function show(text, error) { toastText.text = text; toast.error = error; opacity = 1; toastTimer.restart() }
    }
    Connections {
        target: tana
        function onNotice(text, error) { toast.show(text, error) }
    }

    // Contrôles hors écran : TANA_TEST=page:…;app:…;search:…;category:…
    Connections {
        target: tana
        function onReady() {
            if (typeof testFlags !== "string" || !testFlags) return
            for (const part of testFlags.split(";")) {
                const [k, v] = [part.split(":")[0], part.split(":").slice(1).join(":")]
                if (k === "page") root.page = v
                else if (k === "app") root.openApp(v)
                else if (k === "category") root.openCategory(v)
                else if (k === "filter") root.categoryFilter = v
                else if (k === "search") { searchInput.text = v; root.query = v; root.go("search") }
                else if (k === "installedFilter") root.installedFilter = v
            }
        }
    }
    S.NavButtons {
        onBack: if (viewer.visible) viewer.visible = false; else root.back()
        onForward: if (!viewer.visible) root.forward()
    }
}
