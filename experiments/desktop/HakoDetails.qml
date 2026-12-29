import QtQuick
import Sora.Controls as C
import Sora.UI as S

// Aperçu (Espace) ou Propriétés (Alt+Entrée) d'un élément de Hako. Propriétés : faits en langage
// courant (type, taille ou contenu, emplacement copiable, application qui l'ouvre, dates, accès),
// codes Unix et type MIME dans « Détails techniques » (docs/APPLICATIONS.md).
C.Popup {
    id: popup
    property var browser: null   // panneau de Hako (objet Hako)
    property var info: ({})
    property var item: null          // élément de la liste (icône, vignette)
    property bool preview: false
    property string target: ""
    property var places: (folder) => folder   // chemin → « Accueil › Documents »
    property bool technical: false
    readonly property bool picture: preview && !!info.image && photo.status !== Image.Error
    readonly property bool large: picture || (preview && !!info.text)
    parent: C.Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(large ? 680 : preview ? 490 : 520, parent ? parent.width - 26 : 400)
    // Propriétés : hauteur du contenu, défilement au-delà de la fenêtre.
    height: Math.min(large ? 470 : preview ? 330 : facts.implicitHeight + 36, parent ? parent.height - 24 : 300)
    padding: 18
    modal: true; focus: true
    background: Rectangle { radius: 14; color: S.Theme.menu; border.color: S.Theme.menuBorder }
    contentItem: Item {
        Text {
            visible: popup.preview
            width: parent.width - 40; elide: Text.ElideMiddle
            font.family: S.Theme.font; font.pixelSize: 16; font.bold: true; color: S.Theme.text
            textFormat: Text.PlainText
            text: "Aperçu   ·   " + (popup.info.name || "…")
        }
        S.IconButton {
            anchors.right: parent.right; y: -6; z: 2
            icon: "close"; name: "Fermer"
            onClicked: popup.close()
        }
        // ----- Aperçu -----
        Image {
            id: photo
            visible: popup.preview
            y: 38; width: parent.width; height: parent.height - y
            sourceSize: Qt.size(1200,900); autoTransform: true
            asynchronous: true; cache: false; fillMode: Image.PreserveAspectFit
            source: popup.visible && popup.preview && popup.info.image ? popup.info.image : ""
        }
        Flickable {
            visible: popup.preview && !popup.picture; clip: true
            y: 38; width: parent.width; height: parent.height - y - (popup.info.truncated ? 22 : 0)
            contentHeight: body.implicitHeight
            C.ScrollBar.vertical: C.ScrollBar {}
            Text {
                id: body
                width: parent.width - 14; wrapMode: Text.Wrap
                textFormat: Text.PlainText; color: S.Theme.text
                font.family: S.Theme.font; font.pixelSize: 14; lineHeight: 1.4
                text: popup.info.error || popup.info.text || (!popup.info.name ? "Chargement…" : "Aucun aperçu pour ce type de fichier.")
            }
        }
        Text {
            visible: popup.preview && !!popup.info.truncated
            anchors.bottom: parent.bottom; anchors.right: parent.right
            text: "Extrait de 64 Kio"; color: S.Theme.accent
            font.family: S.Theme.font
        }
        // ----- Propriétés -----
        Flickable {
            id: sheet
            visible: !popup.preview; clip: true
            anchors.fill: parent
            contentHeight: facts.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            C.ScrollBar.vertical: C.ScrollBar {}
            Column {
                id: facts
                width: sheet.width - 12
                spacing: 2
                // En-tête : icône, nom, type.
                Item {
                    width: parent.width; height: 76
                    Item {
                        id: badge
                        width: 56; height: 56; anchors.verticalCenter: parent.verticalCenter
                        readonly property var it: popup.item || ({})
                        Rectangle {  // dossier
                            visible: !!badge.it.folder
                            y: parent.height * .2; width: parent.width; height: parent.height * .68
                            radius: width * .09
                            gradient: Gradient {
                                GradientStop { position: 0; color: "#9dcdf0" }  // fixe : dessin du dossier
                                GradientStop { position: 1; color: "#5f9ccc" }  // fixe : dessin du dossier
                            }
                            Rectangle { y: -parent.height * .14; width: parent.width * .42; height: parent.height * .3; radius: 4; color: "#7fb6e0"; z: -1 }  // fixe : dessin du dossier
                        }
                        FileIcon {
                            visible: !badge.it.folder && !(badge.it.preview || "").toString()
                            anchors.fill: parent
                            kind: badge.it.kind || "file"; extension: badge.it.extension || ""
                        }
                        Image {
                            visible: !badge.it.folder && !!(badge.it.preview || "").toString()
                            anchors.fill: parent; fillMode: Image.PreserveAspectFit; autoTransform: true
                            asynchronous: true; cache: false
                            source: visible ? badge.it.preview : ""
                            sourceSize: Qt.size(112, 112)
                        }
                    }
                    Column {
                        x: badge.width + 14; width: parent.width - x - 40
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 3
                        Text {
                            width: parent.width; elide: Text.ElideMiddle; textFormat: Text.PlainText
                            text: popup.info.name || (popup.item ? popup.item.name : "…")
                            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody + 3; font.weight: Font.DemiBold
                            color: S.Theme.text
                        }
                        Text {
                            width: parent.width; elide: Text.ElideRight; textFormat: Text.PlainText
                            text: popup.info.error || popup.info.type || "Chargement…"
                            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
                        }
                    }
                }
                Heading { text: "Général" }
                Fact { label: "Taille"; value: popup.info.size || "" }
                Fact { label: "Contenu"; value: popup.info.content || ""; pending: !!popup.item && !!popup.item.folder && !popup.info.name }
                Fact { label: "Dimensions"; value: popup.info.dimensions || "" }
                Fact {
                    label: "Emplacement"; value: popup.info.folder ? popup.places(popup.info.folder) : ""
                    action: "copy"; actionName: "Copier le chemin complet"
                    onTriggered: { browserCopy(popup.info.path); copied.restart() }
                }
                Fact { label: "Lien vers"; value: popup.info.link || "" }
                Fact { label: "S'ouvre avec"; value: popup.info.opener || "" }
                Fact {
                    readonly property var rule: popup.item && popup.item.folder && browser.automation ? browser.automationFor(popup.target) : ({})
                    readonly property var known: rule.action ? (browser.automationActions().actions || []).find(a => a.id === rule.action) : null
                    label: "Action automatique"; value: known ? known.label : ""
                }
                Text {
                    visible: copied.running; x: 150
                    text: "Chemin copié"; color: S.Theme.accent
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
                    Timer { id: copied; interval: 1800 }
                }
                Heading { text: "Dates" }
                Fact { label: "Créé"; value: popup.info.created || "" }
                Fact { label: "Modifié"; value: popup.info.modified || "" }
                Fact { label: "Ouvert"; value: popup.info.read || "" }
                Heading { text: "Accès" }
                Fact { label: "Vous"; value: popup.info.you || "" }
                Fact { label: "Autres comptes"; value: popup.info.others || "" }
                Fact { label: "Propriétaire"; value: popup.info.name && !popup.info.mine ? popup.info.owner : "" }
                Fact { label: "Programme"; value: popup.info.executable ? "Peut être lancé" : "" }
                // Détails techniques, repliés.
                Item {
                    width: parent.width; height: 40
                    Row {
                        anchors.verticalCenter: parent.verticalCenter; spacing: 6
                        S.Glyph { kind: popup.technical ? "up" : "fwd"; width: 12; height: 12; anchors.verticalCenter: parent.verticalCenter }
                        Text {
                            text: "Détails techniques"
                            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
                        }
                    }
                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: popup.technical = !popup.technical }
                    Accessible.role: Accessible.Button
                    Accessible.name: "Détails techniques"
                }
                Column {
                    visible: popup.technical; width: parent.width; spacing: 2
                    Fact { label: "Type MIME"; value: popup.info.mime || "" }
                    Fact { label: "Permissions"; value: popup.info.rights || "" }
                    Fact { label: "Propriétaire"; value: popup.info.owner ? popup.info.owner + " · groupe " + popup.info.group : "" }
                    Fact { label: "Chemin"; value: popup.info.path || "" }
                }
            }
        }
    }
    // Passe par Hako (presse-papiers du système).
    function browserCopy(text) { browser.copyText(text) }
    component Heading: Text {
        width: parent ? parent.width : 0; topPadding: 12; bottomPadding: 4
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; font.weight: Font.DemiBold
        color: S.Theme.textSecondary
    }
    component Fact: Item {
        id: fact
        property string label
        property string value
        property bool pending: false
        property string action: ""
        property string actionName: ""
        signal triggered()
        visible: value !== "" || pending
        width: parent ? parent.width : 0
        height: Math.max(30, shown.implicitHeight + 10)
        Text {
            width: 140; y: 5; elide: Text.ElideRight
            text: fact.label; color: S.Theme.textSecondary
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        }
        Text {
            id: shown
            x: 150; y: 5; width: parent.width - x - (fact.action ? 36 : 0)
            wrapMode: Text.WrapAnywhere; textFormat: Text.PlainText
            text: fact.pending && !fact.value ? "Calcul…" : fact.value
            color: S.Theme.text
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        }
        S.IconButton {
            visible: !!fact.action
            anchors.right: parent.right; y: 0
            icon: fact.action; name: fact.actionName
            onClicked: fact.triggered()
        }
    }
    // Détails dépliés : défilés jusqu'en bas pour qu'ils soient visibles.
    onTechnicalChanged: if (technical) Qt.callLater(() => sheet.contentY = Math.max(0, sheet.contentHeight - sheet.height))
    onClosed: { info = {}; target = ""; item = null; technical = false }
}
