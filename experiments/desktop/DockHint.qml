import QtQuick
import Sora.UI as S

Item {
    id: root
    // Bande de la largeur de l'écran, transparente au pointeur : le nom se place au-dessus de son icône.
    width: 260; height: 36
    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        x: Math.round(Math.max(8, Math.min(root.width - width - 8, (desktop.hintX < 0 ? root.width / 2 : desktop.hintX) - width / 2)))
        width: label.width + 26; height: 34; radius: 11
        color: S.Theme.menu; border.color: S.Theme.menuBorder
        Text {
            id: label
            anchors.centerIn: parent
            color: S.Theme.text; font.family: "Inter"; font.pixelSize: 14
            textFormat: Text.PlainText
            width: Math.min(implicitWidth, root.width - 46, desktop.hintX < 0 ? 600 : 230)
            elide: Text.ElideRight
            text: desktop.hint
        }
    }
}
