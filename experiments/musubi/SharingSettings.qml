import QtQuick
import QtQuick.Dialogs as D
import QtQuick.Templates as T
import Sora.Controls as C
import Sora.UI as S

Column {
    id: view
    signal network()
    spacing: 12
    property int tab: 0
    readonly property var items: sharingApi.items
    readonly property bool samba: !!items.samba?.value
    readonly property var rootModes: ["no","prohibit-password","yes"]
    Component.onCompleted: sharingApi.refresh()
    function ask(key,value,title,description) {
        dialog.key = key
        dialog.value = value
        dialog.title = title
        dialog.description = description
        dialog.open()
    }
    Item {
        width: parent.width; height: 34
        Row {
            spacing: 6
            PageTabs {
                model: ["Réseau","Partage","SSH"]
                current: view.tab
                onSelected: position => view.tab = position
            }
        }
        S.Button {
            anchors.right: parent.right; text: sharingApi.busy ? "En cours…" : "Actualiser"
            enabled: !sharingApi.busy; onClicked: sharingApi.refresh()
        }
    }
    S.Label {
        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
        text: sharingApi.message; visible: !!text
    }
    component Option: Item {
        id: option
        required property string key
        required property string title
        required property string note
        property string off: ""
        property bool first: false
        readonly property var info: view.items[key] || ({})
        width: parent.width; height: Math.max(66,labels.height + 24)
        Rectangle { visible: !option.first; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
        Column {
            id: labels
            x: 16; width: button.x - 26; anchors.verticalCenter: parent.verticalCenter; spacing: 4
            S.Label { width: parent.width; text: option.title; font.weight: Font.Medium; wrapMode: Text.Wrap }
            S.Caption {
                width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                text: option.info.reason || option.info.detail || (option.info.value ? "Activé" : "Désactivé")
            }
        }
        S.Button {
            id: button
            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
            enabled: !!option.info.available && !sharingApi.busy
            text: option.info.value ? "Désactiver" : "Activer"
            onClicked: view.ask(option.key,option.info.value ? "off" : "on",option.title,
                option.info.value ? option.off || "Désactiver ce service ?" : option.note)
        }
    }
    component Entries: Column {
        id: section
        required property string key
        required property string title
        readonly property var rows: view.items[key]?.rows || []
        width: parent.width; spacing: 6; visible: rows.length > 0
        S.Title { text: section.title }
        S.Card {
            width: parent.width
            Repeater {
                model: section.rows
                Item {
                    id: entry
                    required property var modelData
                    required property int index
                    width: parent.width; height: Math.max(62,lines.height + 24)
                    Rectangle { visible: entry.index > 0; x: 16; width: parent.width - 32; height: 1; color: S.Theme.line }
                    Column {
                        id: lines
                        x: 16; width: actions.x - 26; spacing: 4; anchors.verticalCenter: parent.verticalCenter
                        S.Label {
                            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                            text: [entry.modelData.title,entry.modelData.value].filter(Boolean).join(" · ")
                        }
                        S.Caption {
                            width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                            text: entry.modelData.subtitle || ""; visible: !!text
                        }
                    }
                    Row {
                        id: actions
                        anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                        enabled: !sharingApi.busy; spacing: 6
                        Repeater {
                            model: [entry.modelData.action].concat(entry.modelData.more || []).filter(Boolean)
                            S.Button {
                                required property var modelData
                                text: modelData.label
                                onClicked: {
                                    if (modelData.item === "open_network") sharingApi.apply(modelData.item,modelData.value)
                                    else view.ask(modelData.item,modelData.value,modelData.label,
                                        entry.modelData.title + "\n" + (modelData.item === "unshare" ? "Le dossier ne sera plus partagé. Les fichiers seront conservés." : "Retirer ce raccourci des dossiers mémorisés ?"))
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    Column {
        width: parent.width; visible: view.tab === 0; spacing: 12
        S.Title { text: "Ouvrir et mémoriser un dossier réseau" }
        Row {
            width: parent.width; spacing: 8
            S.TextField {
                id: address; width: parent.width - openButton.width - 8
                placeholder: "smb://salon/Photos ou sftp://serveur/dossier"
                onAccepted: if (openButton.enabled) openButton.clicked()
            }
            S.Button {
                id: openButton; primary: true; text: "Ouvrir"
                enabled: !sharingApi.busy && !!address.text.trim()
                onClicked: { sharingApi.apply("open_network",address.text); address.text = "" }
            }
        }
        Entries { key: "network_bookmarks"; title: "Dossiers mémorisés" }
        S.Title { text: "Découverte locale" }
        S.Card {
            width: parent.width
            Option { first: true; key: "avahi"; title: "Visible sur le réseau local"; note: "Annoncer cet ordinateur sous son nom .local avec Avahi ?" }
            Option { key: "wsdd"; title: "Visible dans l’explorateur Windows"; note: "Activer la découverte par les ordinateurs Windows ?" }
        }
        Flow {
            width: parent.width; spacing: 8
            S.Button { text: "Rechercher les appareils"; enabled: !!view.items.scan?.available && !sharingApi.busy; onClicked: sharingApi.apply("scan","") }
            S.Button { text: "Réseau et Wi-Fi"; onClicked: view.network() }
        }
        S.Title { text: "Cet ordinateur" }
        Row {
            width: parent.width; spacing: 8
            S.TextField {
                id: hostname; width: parent.width - rename.width - 8
                placeholder: view.items.hostname?.value || "Nom de l’ordinateur"
            }
            S.Button {
                id: rename; text: "Renommer"; enabled: !sharingApi.busy && !!view.items.hostname?.available && !!hostname.text.trim()
                onClicked: view.ask("hostname",hostname.text.trim(),"Renommer cet ordinateur", "Nouveau nom sur le réseau · " + hostname.text.trim())
            }
        }
        Entries { key: "addresses"; title: "Adresses réseau" }
    }
    Column {
        width: parent.width; visible: view.tab === 1; spacing: 12
        S.Title { text: "Dossiers partagés" }
        S.Card {
            width: parent.width
            Option { first: true; key: "samba"; title: "Partage Windows (Samba)"; note: "Activer le serveur de fichiers Samba sur cet ordinateur ?"; off: "Les autres appareils perdront l’accès aux partages Samba." }
            Option { visible: view.samba; key: "usershares"; title: "Autoriser mon compte à partager des dossiers"; note: "Autoriser la création de partages Samba depuis votre session ?" }
        }
        S.Caption {
            width: parent.width; wrapMode: Text.Wrap; text: view.items.share_folder?.reason || "Choisissez un dossier à partager en lecture seule."
        }
        Flow {
            width: parent.width; spacing: 8; visible: view.samba
            S.Button {
                text: "Partager un dossier…"; primary: true
                enabled: !!view.items.share_folder?.available && !sharingApi.busy
                onClicked: picker.open()
            }
            S.Button { text: "Mot de passe dans Tsunagu…"; enabled: !!view.items.smb_password?.available && !sharingApi.busy; onClicked: centerApi.open("--module","tsunagu") }
        }
        Entries { key: "my_shares"; title: "Mes partages" }
        Entries { key: "shares"; title: "Partages administrateur" }
        S.Card {
            width: parent.width
            Option { first: true; key: "nfs"; title: "Partage Linux (NFS)"; note: "Activer le partage des dossiers déclarés dans /etc/exports ?"; off: "Les ordinateurs utilisant ces partages NFS perdront leur accès." }
        }
        Entries { key: "exports"; title: "Dossiers exportés" }
    }
    Column {
        width: parent.width; visible: view.tab === 2; spacing: 12
        S.Title { text: "Accès à distance" }
        S.Card {
            width: parent.width
            Option { first: true; key: "ssh"; title: "Serveur SSH et transfert SFTP"; note: "Autoriser les connexions SSH et SFTP vers cet ordinateur ?"; off: "Les sessions SSH peuvent être coupées. Vous ne pourrez plus vous reconnecter à distance." }
            Option { key: "ssh_password"; title: "Connexion par mot de passe"; note: "Autoriser les connexions SSH par mot de passe ?"; off: "Vérifiez que votre clé SSH fonctionne avant de désactiver les mots de passe." }
            S.SettingRow {
                label: "Connexion root"
                C.ComboBox {
                    id: policy; width: 198; Accessible.name: "Connexion root"
                    model: ["Interdite","Par clé uniquement","Autorisée"]
                    enabled: !!view.items.ssh_root?.available && !sharingApi.busy
                    currentIndex: view.rootModes.indexOf(view.items.ssh_root?.value)
                    onActivated: i => {
                        view.ask("ssh_root",view.rootModes[i],"Connexion root",i === 2 ?
                            "Autoriser l’accès direct au compte administrateur par SSH, y compris par mot de passe si activé ?" : model[i])
                        currentIndex = Qt.binding(() => view.rootModes.indexOf(view.items.ssh_root?.value))
                    }
                }
            }
        }
        Entries { key: "addresses"; title: "Adresses de cet ordinateur" }
    }
    D.FolderDialog {
        id: picker
        title: "Choisir un dossier à partager"
        onAccepted: {
            const path = sharingApi.folder(selectedFolder)
            if (path) view.ask("share_folder",path,"Partager ce dossier ?",path + "\n\nLes appareils du réseau pourront lire les fichiers. Samba autorisera les invités si les permissions du dossier le permettent.")
        }
    }
    C.Dialog {
        id: dialog
        property string key
        property string value
        property string description
        parent: T.Overlay.overlay
        modal: true; focus: true; width: 448
        onAccepted: { sharingApi.apply(key,value); if (key === "hostname") hostname.text = "" }
        contentItem: Column {
            spacing: 16
            S.Label { width: parent.width; text: dialog.description; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            Row {
                anchors.right: parent.right; spacing: 10
                S.Button { text: "Annuler"; onClicked: dialog.reject() }
                S.Button { text: "Confirmer"; onClicked: dialog.accept() }
            }
        }
    }
}
