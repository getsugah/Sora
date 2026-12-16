import QtQuick
import Sora.UI as S

Item {
    width: 260; height: 36
    Rectangle {
        anchors.centerIn: parent
        width: label.width + 26; height: 34; radius: 11
        color: S.Theme.menu; border.color: S.Theme.menuBorder
        Text {
            id: label
            anchors.centerIn: parent
            color: S.Theme.text; font.family: "Inter"; font.pixelSize: 14
            textFormat: Text.PlainText
            width: Math.min(implicitWidth, parent.parent.width - 30)
            elide: Text.ElideRight
            text: desktop.hint
        }
    }
}
