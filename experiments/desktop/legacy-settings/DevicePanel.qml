import QtQuick
import QtQuick.Controls.Basic as C

Item {
    id: page
    readonly property int tab: sessionSettings.hardwarePage
    readonly property var hardwareState: devices.state
    readonly property bool testing: devices.remaining > 0
    component Note: Text {
        width: parent.width
        font.family: "Inter"; font.pixelSize: 13; color: "#c5d9ec"
        wrapMode: Text.Wrap; textFormat: Text.PlainText
    }
    component Heading: Note {
        color: "#add7ff"; font.pixelSize: 15; font.bold: true; topPadding: 8
    }
    component Action: C.Button {
        property bool selected: false
        width: parent.width; height: 36
        Accessible.name: text
        contentItem: Note {
            text: parent.text; color: "#edf5ff"
            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight; wrapMode: Text.NoWrap
        }
        background: Rectangle {
            radius: 8; color: parent.selected ? "#335f85" : parent.hovered ? "#406487" : "#293f58"
            border.color: parent.visualFocus ? "white" : parent.selected ? "#9ad5ff" : "transparent"
        }
    }
    Row {
        id: tabs
        spacing: 8; visible: !page.testing
        Repeater {
            model: ["Connexions","Écrans","Saisie"]
            Action {
                required property int index
                required property string modelData
                text: modelData; width: 120; selected: index === page.tab
                onClicked: sessionSettings.showHardware(index)
            }
        }
    }
    Column {
        visible: page.testing; spacing: 16; width: parent.width
        Heading { text: "Conserver ce nouvel affichage ?" }
        Note { text: "Sans confirmation, le réglage précédent reviendra dans " + devices.remaining + " s." }
        Row {
            spacing: 8
            Action { width: 184; text: "Revenir en arrière"; onClicked: devices.confirm(false) }
            Action { width: 184; text: "Conserver"; selected: true; onClicked: devices.confirm(true) }
        }
    }
    Flickable {
        id: scroll
        visible: !page.testing
        y: 46; width: parent.width; height: parent.height - y - 95
        clip: true; contentHeight: body.height
        C.ScrollBar.vertical: C.ScrollBar {}
        Connections { target: sessionSettings; function onPageChanged() { scroll.contentY = 0 } }
        Column {
            id: body
            width: parent.width - 12; spacing: 9
            enabled: !devices.busy
            visible: !devices.busy || page.hardwareState.screens !== undefined
            Column {
                visible: tab === 0; width: parent.width; spacing: 9
                Heading { text: "Réseau" }
                Note { text: !page.hardwareState.nm ? "Service réseau indisponible." : page.hardwareState.wired ?
                        "Connexion par câble active." : "Aucune connexion par câble." }
                SettingsSwitch {
                    visible: !!page.hardwareState.wifi; text: "Wi-Fi"; height: 36
                    checked: !!page.hardwareState.wifiOn; onToggled: devices.radio(true, checked)
                }
                Note {
                    visible: !!page.hardwareState.nm && !page.hardwareState.wifi
                    text: "Aucun adaptateur Wi-Fi détecté."
                }
                Note {
                    visible: !!page.hardwareState.wifiOn
                    text: page.hardwareState.networks?.length ? "Se connecter à un réseau enregistré" : "Aucun réseau enregistré."
                }
                Repeater {
                    model: page.hardwareState.wifiOn ? page.hardwareState.networks : []
                    Action {
                        required property var modelData
                        required property int index
                        text: modelData.name
                        onClicked: devices.connectDevice(true, index, true)
                    }
                }
                Action { visible: !!page.hardwareState.wifiEditor; text: "Gérer les connexions réseau"; onClicked: devices.editor(true) }
                Heading { text: "Bluetooth" }
                SettingsSwitch {
                    visible: !!page.hardwareState.bt; text: "Activer le Bluetooth"; height: 36
                    checked: !!page.hardwareState.btOn; onToggled: devices.radio(false, checked)
                }
                Note { visible: !page.hardwareState.bt; text: "Aucun adaptateur Bluetooth disponible." }
                Repeater {
                    model: page.hardwareState.btOn ? page.hardwareState.paired : []
                    Action {
                        required property var modelData
                        required property int index
                        text: (modelData.connected ? "Déconnecter " : "Connecter ") + modelData.name
                        onClicked: devices.connectDevice(false, index, !modelData.connected)
                    }
                }
                Action { visible: !!page.hardwareState.btEditor && !!page.hardwareState.bt; text: "Associer un appareil"; onClicked: devices.editor(false) }
                Note { visible: !!page.hardwareState.btOn && !page.hardwareState.btEditor; text: "Blueman permet d’associer de nouveaux appareils." }
            }
            Column {
                visible: tab === 1; width: parent.width; spacing: 8
                Note { visible: !page.hardwareState.screens?.length; text: "Aucun écran configurable détecté par KScreen." }
                Repeater {
                    model: page.hardwareState.screens || []
                    Column {
                        id: screen
                        required property int index
                        required property var modelData
                        width: parent.width; spacing: 8
                        readonly property int mode: modelData.modes.findIndex(m => m.id === modelData.currentModeId)
                        Heading { text: "Écran " + (index + 1) + " · " + modelData.name }
                        Note { text: "Taille du texte et des éléments" }
                        Row {
                            spacing: 6
                            Repeater {
                                model: [1,1.25,1.5,1.75,2]
                                Action {
                                    required property real modelData
                                    width: 68; text: Math.round(modelData * 100) + " %"
                                    selected: screen.modelData.scale === modelData
                                    onClicked: if (!selected) devices.display(screen.index, screen.mode, modelData)
                                }
                            }
                        }
                        Note { text: "Résolution et fréquence" }
                        Repeater {
                            model: screen.modelData.modes
                            Action {
                                required property int index
                                required property var modelData
                                selected: screen.mode === index
                                text: modelData.size.width + " × " + modelData.size.height + "   ·   " +
                                      Math.round(modelData.refreshRate * 100) / 100 + " Hz"
                                onClicked: if (!selected) devices.display(screen.index, index, screen.modelData.scale)
                            }
                        }
                    }
                }
                Note { visible: !!page.hardwareState.screens?.length; text: "Après chaque changement, vous avez 15 secondes pour confirmer." }
            }
            Column {
                visible: tab === 2; width: parent.width; spacing: 9
                Heading { text: "Disposition du clavier" }
                Note { visible: !page.hardwareState.layouts?.length; text: "Aucune disposition communiquée par KWin." }
                Repeater {
                    model: page.hardwareState.layouts || []
                    Action {
                        required property int index
                        required property string modelData
                        text: modelData === "English (US)" ? "Anglais (États-Unis)" : modelData
                        selected: page.hardwareState.layout === index
                        onClicked: if (!selected) devices.layout(index)
                    }
                }
                Heading { text: "Souris et pavé tactile" }
                Note { visible: !page.hardwareState.pointers?.length; text: "KWin ne propose aucun réglage de pointage dans cette session." }
                Repeater {
                    model: page.hardwareState.pointers || []
                    Column {
                        id: pointer
                        required property int index
                        required property var modelData
                        width: parent.width
                        Note { text: pointer.modelData.name }
                        Note { visible: speed.visible; text: "Vitesse du pointeur" }
                        C.Slider {
                            id: speed; width: parent.width; from: -1; to: 1; stepSize: 0.1
                            visible: pointer.modelData.pointerAcceleration !== undefined
                            value: pointer.modelData.pointerAcceleration || 0
                            Accessible.name: "Vitesse du pointeur"
                            onPressedChanged: if (!pressed && visible) devices.pointer(pointer.index, "pointerAcceleration", value)
                        }
                        Repeater {
                            model: [["leftHanded","Inverser les boutons"],["naturalScroll","Défilement naturel"],["tapToClick","Toucher pour cliquer"]]
                            SettingsSwitch {
                                required property var modelData
                                visible: pointer.modelData[modelData[0]] !== undefined
                                checked: !!pointer.modelData[modelData[0]]
                                text: modelData[1]
                                onToggled: devices.pointer(pointer.index, modelData[0], checked)
                            }
                        }
                    }
                }
            }
        }
    }
    Column {
        visible: !page.testing; width: parent.width; anchors.bottom: parent.bottom; spacing: 8
        Note {
            height: 38
            text: devices.busy ? "Vérification en cours…" : devices.message
        }
        Row {
            spacing: 8
            Action { width: 184; text: "Retour"; onClicked: sessionSettings.showHardware(-1) }
            Action { width: 184; text: "Actualiser"; enabled: !devices.busy; onClicked: devices.refresh() }
        }
    }
}
