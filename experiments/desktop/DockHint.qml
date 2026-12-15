import QtQuick

Item {
    width: 260; height: 36
    Rectangle {
        anchors.centerIn: parent
        width: label.implicitWidth + 26; height: 34; radius: 11
        color: "#162538"; border.color: "#55728e"
        Text {
            id: label
            anchors.centerIn: parent
            color: "#edf5ff"; font.family: "Inter"; font.pixelSize: 14
            textFormat: Text.PlainText
            text: desktop.hint
        }
    }
}
