import QtQuick
import Sora.UI as S

Repeater {
    id: tabs
    required property int current
    signal selected(int position)
    S.Button {
        required property int index
        required property string modelData
        text: modelData
        primary: tabs.current === index
        Accessible.checkable: true
        Accessible.checked: primary
        onClicked: tabs.selected(index)
    }
}
