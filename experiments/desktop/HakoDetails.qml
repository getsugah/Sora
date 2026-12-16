import QtQuick
import QtQuick.Controls.Basic as C
import Sora.UI as S

C.Popup {
    id: popup
    property var info: ({})
    property bool preview: false
    property string target: ""
    readonly property bool picture: !!info.image && photo.status !== Image.Error
    readonly property bool large: picture || !!info.text
    parent: C.Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(large ? 680 : 490, parent ? parent.width - 26 : 400)
    height: Math.min(large ? 470 : 330, parent ? parent.height - 44 : 300)
    padding: 18
    modal: true; focus: true
    background: Rectangle { radius: 14; color: S.Theme.menu; border.color: S.Theme.menuBorder }
    contentItem: Item {
        Text {
            width: parent.width - 40; elide: Text.ElideMiddle
            font.pixelSize: 16; font.bold: true; color: S.Theme.text
            textFormat: Text.PlainText
            text: (popup.preview ? "Aperçu   ·   " : "Propriétés   ·   ") + (popup.info.name || "…")
        }
        C.ToolButton {
            anchors.right: parent.right; y: -8; text: "×"; font.pixelSize: 20
            id: closeButton
            width: 32; height: 32; focusPolicy: Qt.NoFocus
            background: Rectangle { radius: 8; color: closeButton.hovered ? S.Theme.hover : "transparent" }
            contentItem: Text {
                text: "×"; color: S.Theme.text; font.pixelSize: 20
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
            }
            onClicked: popup.close()
        }
        Image {
            id: photo
            y: 38; width: parent.width; height: parent.height - y
            sourceSize: Qt.size(1200,900); autoTransform: true
            asynchronous: true; cache: false; fillMode: Image.PreserveAspectFit
            source: popup.visible && popup.info.image ? popup.info.image : ""
        }
        Flickable {
            visible: !popup.picture; clip: true
            y: 38; width: parent.width; height: parent.height - y - (popup.info.truncated ? 22 : 0)
            contentHeight: body.implicitHeight
            C.ScrollBar.vertical: C.ScrollBar {}
            Text {
                id: body
                width: parent.width - 14; wrapMode: Text.Wrap
                textFormat: Text.PlainText; color: S.Theme.text
                font.pixelSize: 14; lineHeight: 1.4
                property var dataMap: popup.info
                text: dataMap.error || dataMap.text || (!dataMap.name ? "Chargement…" :
                      [dataMap.path, "", "Type    " + dataMap.type, "Taille    " + dataMap.size,
                       "Modification    " + dataMap.modified, "Propriétaire    " + dataMap.owner,
                       "Permissions    " + dataMap.rights].join("\n"))
            }
        }
        Text {
            visible: !!popup.info.truncated
            anchors.bottom: parent.bottom; anchors.right: parent.right
            text: "Extrait de 64 Kio"; color: S.Theme.accent
        }
    }
    onClosed: { info = {}; target = "" }
}
