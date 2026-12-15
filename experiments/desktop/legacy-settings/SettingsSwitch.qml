import QtQuick
import QtQuick.Controls.Basic as C

C.Switch {
    id: control
    width: parent.width; height: 54
    Accessible.name: text
    indicator: Rectangle {
        x: control.width - width; anchors.verticalCenter: parent.verticalCenter
        width: 42; height: 24; radius: 12
        color: control.checked ? "#457fa9" : "#4a5b70"
        border.color: control.visualFocus ? "white" : control.checked ? "#9ad5ff" : "#879eb6"
        Rectangle {
            x: control.checked ? 21 : 3; y: 3
            width: 18; height: 18; radius: 9; color: "#f7fbff"
        }
    }
    contentItem: Text {
        text: control.text; color: "#edf5ff"; font.family: "Inter"; font.pixelSize: 14
        verticalAlignment: Text.AlignVCenter
    }
}
