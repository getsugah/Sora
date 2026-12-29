import QtQuick
import QtQuick.Dialogs
import Sora.Controls as C
import Sora.UI as S

// Action automatique d'un dossier (Karakuri, exécuté par le shell Sora) : une action au choix,
// le dossier du résultat, garder ou non les originaux, notification. Seuls les fichiers ajoutés
// ensuite sont traités.
C.Dialog {
    id: dialog
    property var browser: null   // panneau de Hako (objet Hako)
    property var places: (path) => path   // chemin → « Accueil › Documents »
    property string folder: ""
    property string folderLabel: ""
    property var actions: []
    property string action: ""
    property bool same: false
    property bool keep: true
    property bool notify: true
    property string destination: ""
    property bool existing: false
    property string error: ""
    readonly property var current: actions.find(a => a.id === action) || null
    readonly property bool moving: !!current && !current.output
    function openFor(path, label) {
        folder = path
        folderLabel = label
        actions = browser.automationActions()
        const rule = browser.automationFor(path)
        existing = !!rule.action
        action = rule.action || (actions.length ? actions[0].id : "")
        same = !!rule.same
        keep = rule.keep === undefined ? true : rule.keep
        notify = rule.notify === undefined ? true : rule.notify
        destination = rule.destination || ""
        error = actions.length ? "" : "Le bureau Sora ne répond pas."
        open()
    }
    parent: C.Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(480, parent ? parent.width - 16 : 480)
    height: Math.min(implicitHeight, parent ? parent.height - 16 : 600)
    modal: true; focus: true
    padding: 20; topPadding: 4
    background: Rectangle { color: S.Theme.window; radius: S.Theme.radiusWindow; border.color: S.Theme.border }
    C.Overlay.modal: Rectangle { color: S.Theme.scrim }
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
        implicitHeight: body.implicitHeight
        contentHeight: body.implicitHeight
        clip: true; boundsBehavior: Flickable.StopAtBounds
        C.ScrollBar.vertical: C.ScrollBar {}
        Column {
            id: body
            width: parent.width
            spacing: 2
            Repeater {
                model: dialog.actions
                Rectangle {
                    id: choice
                    required property var modelData
                    readonly property bool picked: dialog.action === modelData.id
                    width: body.width; height: texts.implicitHeight + 12; radius: 9
                    color: picked ? S.Theme.selection : hover.hovered ? S.Theme.hover : "transparent"
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: modelData.label
                    Accessible.checked: picked
                    Rectangle {
                        x: 10; anchors.verticalCenter: parent.verticalCenter
                        width: 16; height: 16; radius: 8
                        color: "transparent"; border.width: 2
                        border.color: choice.picked ? S.Theme.accent : S.Theme.border
                        Rectangle { anchors.centerIn: parent; width: 8; height: 8; radius: 4; color: S.Theme.accent; visible: choice.picked }
                    }
                    Column {
                        id: texts
                        x: 36; width: parent.width - 46; anchors.verticalCenter: parent.verticalCenter
                        spacing: 1
                        Text {
                            width: parent.width; elide: Text.ElideRight; text: choice.modelData.label
                            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                            color: choice.picked ? S.Theme.selectionText : S.Theme.text
                        }
                        Text {
                            visible: choice.picked
                            width: parent.width; wrapMode: Text.Wrap; text: choice.modelData.description
                            font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
                            color: choice.picked ? S.Theme.selectionText : S.Theme.textSecondary
                            opacity: choice.picked ? .8 : 1
                        }
                    }
                    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: { dialog.action = choice.modelData.id; dialog.error = "" } }
                }
            }
            Item { width: 1; height: 8 }
            // Résultat : sous-dossier de l'action ou même dossier ; destination pour « Déplacer ».
            Row {
                visible: !!dialog.current && !dialog.moving
                width: body.width; height: 34; spacing: 10
                Text {
                    width: 120; anchors.verticalCenter: parent.verticalCenter
                    text: "Résultat"; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
                }
                S.Segmented {
                    anchors.verticalCenter: parent.verticalCenter
                    implicitHeight: 28
                    segmentWidth: 140
                    name: "Résultat"
                    options: [dialog.current ? "Dans « " + dialog.current.subfolder + " »" : "", "Même dossier"]
                    currentIndex: dialog.same ? 1 : 0
                    onActivated: (i) => dialog.same = i === 1
                }
            }
            Row {
                visible: dialog.moving
                width: body.width; height: 34; spacing: 10
                Text {
                    width: 120; anchors.verticalCenter: parent.verticalCenter
                    text: "Destination"; font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
                }
                Text {
                    width: body.width - 120 - 10 - pick.width - 10; anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideMiddle; textFormat: Text.PlainText
                    text: dialog.destination ? dialog.places(dialog.destination) : "Aucun dossier choisi"
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                    color: dialog.destination ? S.Theme.text : S.Theme.textDisabled
                }
                S.Button { id: pick; text: "Choisir…"; anchors.verticalCenter: parent.verticalCenter; onClicked: chooser.open() }
            }
            Row {
                visible: !!dialog.current && !dialog.moving
                width: body.width; height: 34; spacing: 10
                Text {
                    width: body.width - 44; anchors.verticalCenter: parent.verticalCenter
                    text: "Garder les originaux"
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.text
                }
                S.Switch { anchors.verticalCenter: parent.verticalCenter; name: "Garder les originaux"; checked: dialog.keep; onToggled: (c) => dialog.keep = c }
            }
            Row {
                width: body.width; height: 34; spacing: 10
                Text {
                    width: body.width - 44; anchors.verticalCenter: parent.verticalCenter
                    text: "Notifier à chaque fichier traité"
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.text
                }
                S.Switch { anchors.verticalCenter: parent.verticalCenter; name: "Notifier"; checked: dialog.notify; onToggled: (c) => dialog.notify = c }
            }
            Text {
                width: body.width; wrapMode: Text.Wrap; topPadding: 6
                text: dialog.error || ("S'applique aux fichiers ajoutés ensuite, même Hako fermé."
                      + (!dialog.keep && !dialog.moving ? " Les originaux iront à la corbeille." : ""))
                font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
                color: dialog.error ? S.Theme.danger : S.Theme.textSecondary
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
                enabled: !!dialog.current && (!dialog.moving || !!dialog.destination)
                onClicked: {
                    const rule = {folder: dialog.folder, action: dialog.action, same: dialog.same, keep: dialog.keep, notify: dialog.notify}
                    if (dialog.moving) rule.destination = dialog.destination
                    dialog.error = browser.setAutomation(rule)
                    if (!dialog.error) dialog.close()
                }
            }
        }
    }
    FolderDialog {
        id: chooser
        title: "Dossier de destination"
        onAccepted: dialog.destination = decodeURIComponent(selectedFolder.toString().replace(/^file:\/\//, ""))
    }
}
