import QtQuick
import QtQuick.Dialogs
import Sora.Controls as C
import Sora.UI as S

// Action automatique d'un dossier (Karakuri, exécuté par le shell Sora). Actions groupées par
// catégories repliables ; l'action choisie déploie ses réglages essentiels, puis ses conditions
// facultatives (repliées). Toute la complexité reste dans le moteur (karakuricore.h) : ici, des
// choix simples, sans syntaxe ni paramètre interne.
C.Dialog {
    id: dialog
    property var browser: null   // panneau de Hako (objet Hako)
    property var places: (path) => path   // chemin → « Accueil › Documents »
    property string folder: ""
    property string folderLabel: ""
    property var categories: []
    property var actions: []
    property var hq: ({})
    property string action: ""
    property var params: ({})
    property var conditions: []
    property bool any: false
    property bool same: false
    property bool keep: true
    property bool notify: true
    property string destination: ""
    property bool existing: false
    property bool showConditions: false
    property var expanded: ({})        // catégories dépliées
    property string error: ""
    property var status: ({})
    readonly property var current: actions.find(a => a.id === action) || null
    readonly property bool produces: !!current && current.output
    readonly property int labelWidth: 112

    function p(key) { return params[key] !== undefined ? params[key] : (current && current.defaults ? current.defaults[key] : undefined) }
    function set(key, value) { const n = Object.assign({}, params); n[key] = value; params = n; error = "" }
    function pick(id) {
        if (action === id) return
        action = id
        const a = actions.find(x => x.id === id)
        params = a ? Object.assign({}, a.defaults) : ({})
        conditions = []
        any = false
        showConditions = false
        error = ""
    }
    function toggle(category) { const n = Object.assign({}, expanded); n[category] = !n[category]; expanded = n }
    function rule() {
        const r = {folder: folder, action: action, same: same, keep: keep, notify: notify, params: params, conditions: conditions, any: any}
        if (action === "move") r.destination = destination
        return r
    }
    function openFor(path, label) {
        folder = path
        folderLabel = label
        const info = browser.automationActions()
        categories = info.categories || []
        actions = info.actions || []
        hq = info.hq || ({})
        const r = browser.automationFor(path)
        existing = !!r.action
        action = r.action || ""
        const a = actions.find(x => x.id === action)
        params = Object.assign({}, a ? a.defaults : ({}), r.params || ({}))
        conditions = r.conditions || []
        any = !!r.any
        same = !!r.same
        keep = r.keep === undefined ? true : r.keep
        notify = r.notify === undefined ? true : r.notify
        destination = r.destination || ""
        showConditions = conditions.length > 0
        const o = {}
        if (a) o[a.category] = true
        expanded = o
        error = actions.length ? "" : "Le bureau Sora ne répond pas."
        status = browser.automationStatus()
        open()
    }
    // Champs proposés selon l'action (jamais une mesure qui n'a pas de sens pour elle).
    readonly property var fields: {
        const base = ["extension", "name", "size", "modified"]
        if (action === "video") return base.concat(["resolution", "duration", "codec"])
        if (action === "audio") return base.concat(["duration", "codec"])
        if (action.startsWith("image-")) return base.concat(["resolution"])
        return base
    }
    readonly property var fieldLabels: ({extension: "Extension", name: "Nom", size: "Taille", modified: "Modifié il y a",
                                         resolution: "Résolution", duration: "Durée", codec: "Codec"})
    function addCondition(field) {
        const c = {field: field, op: "", text: "", number: 0, unit: ""}
        if (field === "extension" || field === "codec") c.op = "is"
        if (field === "name") c.op = "contains"
        if (field === "size") { c.op = "more"; c.number = 10; c.unit = "Mio" }
        if (field === "modified") { c.op = "newer"; c.number = 7; c.unit = "jours" }
        if (field === "resolution") { c.op = "more"; c.number = 1920 }
        if (field === "duration") { c.op = "more"; c.number = 1; c.unit = "min" }
        if (field === "codec") c.text = action === "audio" ? "aac" : "h264"
        conditions = conditions.concat([c])
    }
    function setCondition(index, key, value) {
        const list = conditions.slice()
        list[index] = Object.assign({}, list[index])
        list[index][key] = value
        conditions = list
    }
    function removeCondition(index) { const list = conditions.slice(); list.splice(index, 1); conditions = list }

    readonly property string blocker: {
        if (!current) return ""
        if (!current.available) return current.reason
        if (action === "image-resize" && p("method") === "hq" && !hq.available) return hq.reason || ""
        if (action === "move" && !destination) return "Choisissez le dossier de destination."
        if (action === "script" && !p("script")) return "Choisissez le script."
        if (action === "script" && !p("confirmed")) return "Confirmez l'exécution du script."
        return ""
    }

    // Haut fixe : la fenêtre s'allonge vers le bas quand une catégorie se déplie, sans sauter.
    readonly property real tallest: parent ? Math.min(680, parent.height - 16) : 640
    parent: C.Overlay.overlay
    anchors.centerIn: undefined   // centré par le style : remplacé par un haut fixe
    x: parent ? (parent.width - width) / 2 : 0
    y: parent ? Math.max(8, (parent.height - tallest) / 2) : 0
    width: Math.min(560, parent ? parent.width - 16 : 560)
    height: Math.min(implicitHeight, tallest)
    modal: true; focus: true
    padding: 20; topPadding: 4
    background: Rectangle { color: S.Theme.window; radius: S.Theme.radiusWindow; border.color: S.Theme.border }
    C.Overlay.modal: Rectangle { color: S.Theme.scrim }
    Timer { interval: 1000; repeat: true; running: dialog.visible; onTriggered: dialog.status = browser.automationStatus() }

    component Caption: Text {
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
        wrapMode: Text.Wrap
    }
    // Ligne de réglage : libellé à gauche, contrôle à droite.
    component Line: Item {
        id: line
        property string label
        default property alias content: holder.data
        width: parent ? parent.width : 0
        height: Math.max(34, holder.childrenRect.height + 6)
        Text {
            width: dialog.labelWidth; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideRight
            text: line.label; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
        }
        Item {
            id: holder
            x: dialog.labelWidth + 8; width: line.width - x; height: childrenRect.height
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    // Choix parmi quelques valeurs (paramètre « key » de l'action).
    component Choice: S.Segmented {
        property string key
        property var values: []
        property var labels: []
        implicitHeight: 28
        segmentWidth: Math.min(118, Math.floor((parent ? parent.width : 360) / Math.max(1, labels.length)))
        options: labels
        currentIndex: Math.max(0, values.indexOf(dialog.p(key)))
        onActivated: (i) => dialog.set(key, values[i])
    }
    component Toggle: Item {
        id: toggle
        property string label
        property bool checked
        signal toggled(bool checked)
        width: parent ? parent.width : 0; height: Math.max(34, toggleText.implicitHeight + 10)
        Text {
            id: toggleText
            width: parent.width - 52; anchors.verticalCenter: parent.verticalCenter; wrapMode: Text.Wrap
            text: toggle.label; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.text
        }
        S.Switch {
            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
            name: toggle.label; checked: toggle.checked; onToggled: (c) => toggle.toggled(c)
        }
    }
    component Number: S.TextField {
        property int value
        signal edited(int value)
        width: 84; height: 30
        text: String(value)
        input.validator: IntValidator { bottom: 0; top: 99999 }
        input.horizontalAlignment: TextInput.AlignRight
        input.onTextEdited: if (input.acceptableInput) edited(parseInt(input.text))
    }

    header: Column {
        padding: 20; bottomPadding: 6; spacing: 2
        Text {
            text: "Action automatique"
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody + 1; font.weight: Font.DemiBold; color: S.Theme.text
        }
        Text {
            width: dialog.width - 40; elide: Text.ElideMiddle; textFormat: Text.PlainText
            text: dialog.folderLabel
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
        }
    }
    contentItem: Flickable {
        id: sheet
        implicitHeight: body.implicitHeight
        contentHeight: body.implicitHeight
        clip: true; boundsBehavior: Flickable.StopAtBounds
        C.ScrollBar.vertical: C.ScrollBar {}
        Column {
            id: body
            width: sheet.width - 4
            spacing: 2
            // Traitement en cours dans ce dossier.
            Rectangle {
                visible: dialog.status.folder === dialog.folder
                width: body.width; height: 44; radius: 9; color: S.Theme.hover
                Text {
                    x: 12; width: parent.width - 120; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideMiddle
                    textFormat: Text.PlainText
                    text: "En cours : " + (dialog.status.file || "") + (dialog.status.queue > 0 ? "  ·  " + dialog.status.queue + " en attente" : "")
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.text
                }
                S.Button {
                    anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                    text: "Arrêter"
                    onClicked: { browser.automationCancel(); dialog.status = browser.automationStatus() }
                }
            }
            Repeater {
                model: dialog.categories
                Column {
                    id: category
                    required property var modelData
                    readonly property bool open: !!dialog.expanded[modelData.id]
                    readonly property var items: dialog.actions.filter(a => a.category === modelData.id)
                    readonly property bool holds: !!dialog.current && dialog.current.category === modelData.id
                    width: body.width
                    Item {
                        width: parent.width; height: 38
                        Row {
                            x: 4; anchors.verticalCenter: parent.verticalCenter; spacing: 8
                            S.Glyph { kind: category.open ? "up" : "fwd"; width: 12; height: 12; anchors.verticalCenter: parent.verticalCenter }
                            Text {
                                text: category.modelData.label
                                font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; font.weight: Font.DemiBold
                                color: S.Theme.text
                            }
                            Text {
                                visible: category.holds && !category.open
                                text: "·  " + (dialog.current ? dialog.current.label : "")
                                font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.accent
                            }
                        }
                        HoverHandler { cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: dialog.toggle(category.modelData.id) }
                        Accessible.role: Accessible.Button
                        Accessible.name: category.modelData.label
                    }
                    Column {
                        visible: category.open
                        width: parent.width; spacing: 2
                        Repeater {
                            model: category.items
                            Column {
                                id: entry
                                required property var modelData
                                readonly property bool picked: dialog.action === modelData.id
                                width: category.width
                                Rectangle {
                                    width: parent.width; height: texts.implicitHeight + 12; radius: 9
                                    opacity: entry.modelData.available ? 1 : .55
                                    color: entry.picked ? S.Theme.selection : hover.hovered ? S.Theme.hover : "transparent"
                                    Accessible.role: Accessible.RadioButton
                                    Accessible.name: entry.modelData.label
                                    Accessible.checked: entry.picked
                                    Rectangle {
                                        x: 10; anchors.verticalCenter: parent.verticalCenter
                                        width: 16; height: 16; radius: 8
                                        color: "transparent"; border.width: 2
                                        border.color: entry.picked ? S.Theme.accent : S.Theme.border
                                        Rectangle { anchors.centerIn: parent; width: 8; height: 8; radius: 4; color: S.Theme.accent; visible: entry.picked }
                                    }
                                    Column {
                                        id: texts
                                        x: 36; width: parent.width - 46; anchors.verticalCenter: parent.verticalCenter
                                        spacing: 1
                                        Text {
                                            width: parent.width; elide: Text.ElideRight; text: entry.modelData.label
                                            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                                            color: entry.picked ? S.Theme.selectionText : S.Theme.text
                                        }
                                        Text {
                                            visible: entry.picked || !entry.modelData.available
                                            width: parent.width; wrapMode: Text.Wrap
                                            text: entry.modelData.available ? entry.modelData.description : entry.modelData.reason
                                            font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
                                            color: entry.picked ? S.Theme.selectionText : S.Theme.textSecondary
                                            opacity: entry.picked ? .8 : 1
                                        }
                                    }
                                    HoverHandler { id: hover; cursorShape: entry.modelData.available ? Qt.PointingHandCursor : Qt.ArrowCursor }
                                    TapHandler { enabled: entry.modelData.available; onTapped: dialog.pick(entry.modelData.id) }
                                }
                                // Réglages de l'action choisie, puis conditions facultatives.
                                Column {
                                    visible: entry.picked
                                    x: 36; width: parent.width - 40; topPadding: 6; bottomPadding: 10; spacing: 2
                                    Loader {
                                        width: parent.width
                                        active: entry.picked
                                        sourceComponent: ({video: videoSettings, audio: audioSettings, "image-convert": convertSettings,
                                                           "image-resize": resizeSettings, "image-strip": stripSettings, ocr: ocrSettings,
                                                           office: officeSettings, "archive-extract": extractSettings,
                                                           "archive-compress": compressSettings, move: moveSettings, rename: renameSettings,
                                                           sort: sortSettings, duplicates: duplicatesSettings, script: scriptSettings})[entry.modelData.id] || null
                                    }
                                    Line {
                                        visible: dialog.produces
                                        label: "Résultat"
                                        S.Segmented {
                                            implicitHeight: 28; segmentWidth: Math.min(190, Math.floor(parent.width / 2)); name: "Résultat"
                                            options: [dialog.current && dialog.current.subfolder ? "Dans « " + dialog.current.subfolder + " »" : "", "Même dossier"]
                                            currentIndex: dialog.same ? 1 : 0
                                            onActivated: (i) => dialog.same = i === 1
                                        }
                                    }
                                    Toggle {
                                        visible: dialog.produces
                                        label: "Garder les originaux"; checked: dialog.keep; onToggled: (c) => dialog.keep = c
                                    }
                                    Loader { width: parent.width; active: entry.picked; sourceComponent: conditionsPanel }
                                }
                            }
                        }
                    }
                }
            }
            Item { width: 1; height: 6 }
            Toggle { label: "Notifier à chaque fichier traité"; checked: dialog.notify; onToggled: (c) => dialog.notify = c }
            Caption {
                width: body.width; topPadding: 6
                text: dialog.error || dialog.blocker || (dialog.current
                      ? "S'applique aux fichiers ajoutés ensuite, même Hako fermé." + (!dialog.keep && dialog.produces ? " Les originaux iront à la corbeille." : "")
                      : "Choisissez une action.")
                color: dialog.error || dialog.blocker ? S.Theme.danger : S.Theme.textSecondary
            }
        }
    }
    footer: Item {
        implicitHeight: 64
        S.Button {
            visible: dialog.existing
            anchors.left: parent.left; anchors.leftMargin: 20; anchors.verticalCenter: parent.verticalCenter
            text: "Arrêter l'action"
            onClicked: { browser.removeAutomation(dialog.folder); dialog.close() }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 20; anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            S.Button { text: "Annuler"; onClicked: dialog.close() }
            S.Button {
                primary: true; text: "Enregistrer"
                enabled: !!dialog.current && !dialog.blocker
                onClicked: {
                    dialog.error = browser.setAutomation(dialog.rule())
                    if (!dialog.error) dialog.close()
                }
            }
        }
    }

    // ----- Réglages par action -----
    Component {
        id: videoSettings
        Column {
            Line { label: "Format"; Choice { key: "format"; values: ["mp4", "mkv", "webm"]; labels: ["MP4", "MKV", "WebM"]; name: "Format" } }
            Line {
                visible: dialog.p("format") === "webm"
                label: "Codec"; Choice { key: "codec"; values: ["vp9", "av1"]; labels: ["VP9", "AV1"]; name: "Codec" }
            }
            Caption {
                width: parent.width; bottomPadding: 4
                text: dialog.p("format") === "mp4" ? "H.264, lisible partout. Copie sans perte quand la vidéo est déjà compatible."
                    : dialog.p("format") === "mkv" ? "Format ouvert : les flux sont copiés tels quels, sans perte."
                    : dialog.p("codec") === "av1" ? "Format ouvert. AV1 : fichiers plus légers, encodage plus lent."
                    : "Format ouvert. VP9 : lu par tous les navigateurs."
            }
        }
    }
    Component {
        id: audioSettings
        Column {
            Line { label: "Format"; Choice { key: "format"; values: ["opus", "flac", "ogg", "mp3", "wav"]; labels: ["Opus", "FLAC", "Ogg", "MP3", "WAV"]; name: "Format" } }
            Line {
                visible: ["opus", "ogg", "mp3"].includes(dialog.p("format"))
                label: "Qualité"; Choice { key: "quality"; values: ["standard", "high"]; labels: ["Standard", "Élevée"]; name: "Qualité" }
            }
            Caption {
                width: parent.width; bottomPadding: 4
                text: dialog.p("format") === "flac" ? "Sans perte, format ouvert." : dialog.p("format") === "wav" ? "Sans perte, sans compression."
                    : dialog.p("format") === "opus" ? "Format ouvert, le plus compact à qualité égale." : dialog.p("format") === "ogg" ? "Format ouvert (Vorbis)."
                    : "Lu partout."
            }
        }
    }
    Component {
        id: convertSettings
        Column {
            Line { label: "Format"; Choice { key: "format"; values: ["png", "webp", "avif", "jpeg"]; labels: ["PNG", "WebP", "AVIF", "JPEG"]; name: "Format" } }
            Caption {
                width: parent.width; bottomPadding: 4
                text: dialog.p("format") === "jpeg" ? "JPEG ne gère pas la transparence : les zones transparentes deviennent blanches."
                    : dialog.p("format") === "png" ? "Sans perte, transparence gardée." : "Format ouvert et compact, transparence gardée."
            }
        }
    }
    Component {
        id: resizeSettings
        Column {
            Line { label: "Méthode"; Choice { key: "method"; values: ["classic", "hq"]; labels: ["Classique", "Haute qualité"]; segmentWidth: 130; name: "Méthode" } }
            Column {
                visible: dialog.p("method") === "classic"
                width: parent.width
                Line { label: "Taille"; Choice { key: "mode"; values: ["max", "scale"]; labels: ["Dimensions", "Échelle"]; segmentWidth: 120; name: "Taille" } }
                Line {
                    visible: dialog.p("mode") === "max"
                    label: "Au plus"
                    Row {
                        spacing: 6
                        Number { value: dialog.p("width"); onEdited: (v) => dialog.set("width", v) }
                        Text { text: "×"; anchors.verticalCenter: parent.verticalCenter; color: S.Theme.textSecondary; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody }
                        Number { value: dialog.p("height"); onEdited: (v) => dialog.set("height", v) }
                        Text { text: "pixels"; anchors.verticalCenter: parent.verticalCenter; color: S.Theme.textSecondary; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody }
                    }
                }
                Toggle {
                    visible: dialog.p("mode") === "max"
                    label: "Garder les proportions"; checked: dialog.p("ratio"); onToggled: (c) => dialog.set("ratio", c)
                }
                Toggle {
                    visible: dialog.p("mode") === "max" && dialog.p("ratio")
                    label: "Agrandir les images plus petites"; checked: dialog.p("enlarge"); onToggled: (c) => dialog.set("enlarge", c)
                }
                Line {
                    visible: dialog.p("mode") === "scale"
                    label: "Échelle"
                    Choice { key: "scale"; values: [25, 50, 75, 150, 200, 400]; labels: ["25 %", "50 %", "75 %", "150 %", "200 %", "400 %"]; name: "Échelle" }
                }
            }
            Column {
                visible: dialog.p("method") === "hq"
                width: parent.width
                Line { label: "Agrandir"; Choice { key: "factor"; values: [2, 4]; labels: ["× 2", "× 4"]; name: "Agrandissement" } }
                Caption {
                    width: parent.width; bottomPadding: 4
                    text: dialog.hq.available
                          ? "Real-ESRGAN sur la carte graphique (" + dialog.hq.device + "), une image à la fois. Pour les photos petites ou floues."
                          : (dialog.hq.reason || "")
                    color: dialog.hq.available ? S.Theme.textSecondary : S.Theme.danger
                }
            }
            Line {
                label: "Format"
                Choice { key: "format"; values: ["original", "png", "webp", "avif", "jpeg"]; labels: ["Inchangé", "PNG", "WebP", "AVIF", "JPEG"]; name: "Format" }
            }
        }
    }
    Component {
        id: stripSettings
        Column {
            Line { label: "Retirer"; Choice { key: "scope"; values: ["personal", "all"]; labels: ["Données personnelles", "Tout"]; segmentWidth: 170; name: "Retirer" } }
            Caption {
                width: parent.width; bottomPadding: 4
                text: dialog.p("scope") === "all" ? "Tout sauf l'orientation et le profil de couleurs. Sans réenregistrer l'image."
                                                  : "Lieu (GPS), numéros de série et auteur. Appareil et réglages de prise de vue gardés."
            }
        }
    }
    Component {
        id: ocrSettings
        Column {
            Line { label: "Langue"; Choice { key: "lang"; values: ["fra", "eng", "both"]; labels: ["Français", "Anglais", "Les deux"]; name: "Langue" } }
            Line { label: "Résultat"; Choice { key: "output"; values: ["pdf", "txt"]; labels: ["PDF avec texte", "Texte (TXT)"]; segmentWidth: 130; name: "Résultat" } }
            Toggle { label: "Redresser les pages tournées"; checked: dialog.p("rotate"); onToggled: (c) => dialog.set("rotate", c) }
            Caption {
                width: parent.width; bottomPadding: 4
                text: "Apparence d'origine gardée ; les pages qui ont déjà du texte ne sont pas retraitées."
            }
        }
    }
    Component {
        id: officeSettings
        Column {
            Line { label: "Textes"; Choice { key: "text"; values: ["pdf", "odt", "docx", "txt", "html"]; labels: ["PDF", "ODT", "DOCX", "TXT", "HTML"]; name: "Textes" } }
            Line { label: "Tableurs"; Choice { key: "sheet"; values: ["pdf", "ods", "xlsx", "csv"]; labels: ["PDF", "ODS", "XLSX", "CSV"]; name: "Tableurs" } }
            Line { label: "Présentations"; Choice { key: "slides"; values: ["pdf", "odp", "pptx"]; labels: ["PDF", "ODP", "PPTX"]; name: "Présentations" } }
            Caption {
                width: parent.width; bottomPadding: 4
                readonly property bool lossy: dialog.p("text") === "txt" || dialog.p("sheet") === "csv"
                text: lossy ? "TXT et CSV ne gardent que le texte : mise en forme perdue, et seulement la première feuille en CSV."
                            : "ODT, ODS et ODP : formats ouverts, à privilégier pour les documents à modifier."
                color: lossy ? S.Theme.danger : S.Theme.textSecondary
            }
        }
    }
    Component {
        id: extractSettings
        Column {
            Toggle {
                label: "Toujours dans un dossier au nom de l'archive"
                checked: dialog.p("folder") === "always"; onToggled: (c) => dialog.set("folder", c ? "always" : "auto")
            }
            Caption {
                width: parent.width; bottomPadding: 4
                visible: dialog.p("folder") !== "always"
                text: "Sinon, un dossier seulement si l'archive contient plusieurs éléments."
            }
        }
    }
    Component {
        id: compressSettings
        Column {
            Line { label: "Format"; Choice { key: "format"; values: ["tar.zst", "tar.gz", "zip", "7z"]; labels: ["TAR.ZST", "TAR.GZ", "ZIP", "7Z"]; name: "Format" } }
            Caption {
                width: parent.width; bottomPadding: 4
                text: dialog.p("format") === "zip" ? "S'ouvre partout, y compris sous Windows." : dialog.p("format") === "tar.zst" ? "Rapide et compact."
                    : dialog.p("format") === "7z" ? "Très compact, plus lent." : "Le plus répandu sous Linux."
            }
        }
    }
    Component {
        id: moveSettings
        Line {
            label: "Destination"
            Row {
                spacing: 8
                Text {
                    width: Math.max(80, parent.parent.width - pick.width - 8); anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideMiddle; textFormat: Text.PlainText
                    text: dialog.destination ? dialog.places(dialog.destination) : "Aucun dossier choisi"
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                    color: dialog.destination ? S.Theme.text : S.Theme.textDisabled
                }
                S.Button { id: pick; text: "Choisir…"; onClicked: chooser.open() }
            }
        }
    }
    Component {
        id: renameSettings
        Column {
            Line { label: "Préfixe"; S.TextField { width: 220; height: 30; text: dialog.p("prefix"); placeholder: "Aucun"; input.onTextEdited: dialog.set("prefix", input.text) } }
            Line { label: "Suffixe"; S.TextField { width: 220; height: 30; text: dialog.p("suffix"); placeholder: "Aucun"; input.onTextEdited: dialog.set("suffix", input.text) } }
            Line { label: "Date"; Choice { key: "date"; values: ["none", "modified", "today"]; labels: ["Aucune", "Modification", "Arrivée"]; segmentWidth: 110; name: "Date" } }
            Toggle { label: "Numéroter (001, 002…)"; checked: dialog.p("number"); onToggled: (c) => dialog.set("number", c) }
            Caption {
                width: parent.width; bottomPadding: 4
                text: "Exemple : " + browser.automationExample(dialog.rule())
                color: S.Theme.text
            }
        }
    }
    Component {
        id: sortSettings
        Column {
            Line { label: "Classer par"; Choice { key: "by"; values: ["type", "extension", "year", "month"]; labels: ["Type", "Extension", "Année", "Mois"]; name: "Classer par" } }
            Caption {
                width: parent.width; bottomPadding: 4
                text: dialog.p("by") === "type" ? "Images, Vidéos, Musique, Documents, Archives, Programmes, Autres."
                    : dialog.p("by") === "extension" ? "Un sous-dossier par extension (PDF, JPG…)."
                    : dialog.p("by") === "year" ? "Un sous-dossier par année de modification." : "Année puis mois de modification (2026/12)."
            }
        }
    }
    Component {
        id: duplicatesSettings
        Column {
            Line { label: "Doublons"; Choice { key: "mode"; values: ["report", "move"]; labels: ["Signaler", "Déplacer dans « Doublons »"]; segmentWidth: 176; name: "Doublons" } }
            Caption {
                width: parent.width; bottomPadding: 4
                text: "Contenu comparé (BLAKE3) avec les fichiers de même taille du dossier. Rien n'est supprimé."
            }
        }
    }
    Component {
        id: scriptSettings
        Column {
            Line {
                label: "Script"
                Row {
                    spacing: 8
                    Text {
                        width: Math.max(80, parent.parent.width - choose.width - 8); anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideMiddle; textFormat: Text.PlainText
                        text: dialog.p("script") ? dialog.places(dialog.p("script")) : "Aucun script choisi"
                        font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                        color: dialog.p("script") ? S.Theme.text : S.Theme.textDisabled
                    }
                    S.Button { id: choose; text: "Choisir…"; onClicked: scriptChooser.open() }
                }
            }
            Toggle {
                visible: !!dialog.p("script")
                label: "J'autorise ce script à s'exécuter avec mes droits pour chaque fichier ajouté"
                checked: dialog.p("confirmed"); onToggled: (c) => dialog.set("confirmed", c)
            }
            Caption {
                width: parent.width; bottomPadding: 4
                text: "Le chemin du fichier lui est donné en premier argument. Journal : ~/.local/state/sora/karakuri.log"
            }
        }
    }
    // Conditions facultatives, repliées par défaut ; toutes ou au moins une.
    Component {
        id: conditionsPanel
        Column {
            Item {
                width: parent.width; height: 34
                Row {
                    anchors.verticalCenter: parent.verticalCenter; spacing: 6
                    S.Glyph { kind: dialog.showConditions ? "up" : "fwd"; width: 12; height: 12; anchors.verticalCenter: parent.verticalCenter }
                    Text {
                        text: dialog.conditions.length ? "Conditions (" + dialog.conditions.length + ")" : "Conditions (facultatif)"
                        font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
                    }
                }
                HoverHandler { cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: dialog.showConditions = !dialog.showConditions }
                Accessible.role: Accessible.Button
                Accessible.name: "Conditions"
            }
            Column {
                visible: dialog.showConditions
                width: parent.width; spacing: 4
                Caption { width: parent.width; text: "Sans condition, tous les fichiers compatibles sont traités."; visible: !dialog.conditions.length }
                Line {
                    visible: dialog.conditions.length > 1
                    label: "Appliquer si"
                    S.Segmented {
                        implicitHeight: 28; segmentWidth: 150; name: "Appliquer si"
                        options: ["Toutes sont vraies", "Au moins une"]
                        currentIndex: dialog.any ? 1 : 0
                        onActivated: (i) => dialog.any = i === 1
                    }
                }
                Repeater {
                    model: dialog.conditions
                    Rectangle {
                        id: cond
                        required property var modelData
                        required property int index
                        readonly property string field: modelData.field
                        width: parent.width; height: content.height + 12; radius: 8; color: S.Theme.hover
                        Column {
                            id: content
                            x: 10; y: 6; width: parent.width - 44; spacing: 4
                            Text {
                                text: dialog.fieldLabels[cond.field] || cond.field
                                font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; font.weight: Font.DemiBold; color: S.Theme.textSecondary
                            }
                            Flow {
                                width: parent.width; spacing: 6
                                S.Segmented {
                                    readonly property var ops: cond.field === "extension" || cond.field === "codec" ? ["is", "isnot"]
                                                             : cond.field === "name" ? ["contains", "starts", "ends", "notcontains"]
                                                             : cond.field === "modified" ? ["newer", "older"] : ["more", "less"]
                                    readonly property var opLabels: cond.field === "extension" || cond.field === "codec" ? ["est", "n'est pas"]
                                                             : cond.field === "name" ? ["contient", "commence par", "finit par", "ne contient pas"]
                                                             : cond.field === "modified" ? ["moins de", "plus de"] : ["plus de", "moins de"]
                                    implicitHeight: 28; name: "Comparaison"
                                    segmentWidth: cond.field === "name" ? 104 : 84
                                    options: opLabels
                                    currentIndex: Math.max(0, ops.indexOf(cond.modelData.op))
                                    onActivated: (i) => dialog.setCondition(cond.index, "op", ops[i])
                                }
                                S.TextField {
                                    visible: cond.field === "extension" || cond.field === "name"
                                    width: 150; height: 28
                                    text: cond.modelData.text
                                    placeholder: cond.field === "extension" ? "jpg, png" : "texte"
                                    input.onTextEdited: dialog.setCondition(cond.index, "text", input.text)
                                }
                                Number {
                                    visible: ["size", "modified", "resolution", "duration"].includes(cond.field)
                                    height: 28; value: cond.modelData.number
                                    onEdited: (v) => dialog.setCondition(cond.index, "number", v)
                                }
                                S.Segmented {
                                    readonly property var units: cond.field === "size" ? ["Kio", "Mio", "Gio"] : cond.field === "modified" ? ["jours", "semaines", "mois"]
                                                               : cond.field === "duration" ? ["s", "min", "h"] : []
                                    readonly property var unitLabels: cond.field === "size" ? ["Ko", "Mo", "Go"] : cond.field === "duration" ? ["secondes", "minutes", "heures"] : units
                                    visible: units.length > 0
                                    implicitHeight: 28; segmentWidth: cond.field === "size" ? 44 : 76; name: "Unité"
                                    options: unitLabels
                                    currentIndex: Math.max(0, units.indexOf(cond.modelData.unit))
                                    onActivated: (i) => dialog.setCondition(cond.index, "unit", units[i])
                                }
                                Text {
                                    visible: cond.field === "resolution"
                                    height: 28; verticalAlignment: Text.AlignVCenter
                                    text: "pixels (plus grand côté)"
                                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
                                }
                                S.Segmented {
                                    readonly property var codecs: dialog.action === "audio" ? ["aac", "mp3", "opus", "flac", "vorbis"] : ["h264", "hevc", "av1", "vp9", "mpeg4"]
                                    visible: cond.field === "codec"
                                    implicitHeight: 28; segmentWidth: 62; name: "Codec"
                                    options: dialog.action === "audio" ? ["AAC", "MP3", "Opus", "FLAC", "Vorbis"] : ["H.264", "H.265", "AV1", "VP9", "MPEG-4"]
                                    currentIndex: Math.max(0, codecs.indexOf(cond.modelData.text))
                                    onActivated: (i) => dialog.setCondition(cond.index, "text", codecs[i])
                                }
                            }
                        }
                        S.IconButton {
                            anchors.right: parent.right; anchors.rightMargin: 4; anchors.top: parent.top; anchors.topMargin: 4
                            icon: "close"; name: "Retirer la condition"
                            onClicked: dialog.removeCondition(cond.index)
                        }
                    }
                }
                Flow {
                    width: parent.width; spacing: 6; topPadding: 2
                    Text {
                        height: 30; verticalAlignment: Text.AlignVCenter; text: "Ajouter :"
                        font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; color: S.Theme.textSecondary
                    }
                    Repeater {
                        model: dialog.fields
                        S.Button {
                            required property string modelData
                            text: dialog.fieldLabels[modelData].replace(" il y a", "")
                            onClicked: dialog.addCondition(modelData)
                        }
                    }
                }
            }
        }
    }

    FolderDialog {
        id: chooser
        title: "Dossier de destination"
        onAccepted: dialog.destination = decodeURIComponent(selectedFolder.toString().replace(/^file:\/\//, ""))
    }
    FileDialog {
        id: scriptChooser
        title: "Script à lancer"
        onAccepted: {
            const n = Object.assign({}, dialog.params)
            n.script = decodeURIComponent(selectedFile.toString().replace(/^file:\/\//, ""))
            n.confirmed = false   // nouveau script : nouvelle confirmation
            dialog.params = n
        }
    }
}
