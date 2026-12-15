// Interrupteur animé. Le nom accessible décrit le réglage.
import QtQuick
import Sora.UI

Rectangle {
    id: root
    property bool checked: false
    property string name
    signal toggled(bool checked)
    implicitWidth: 34; implicitHeight: 20
    radius: height / 2
    color: checked ? Theme.accent : (Theme.dark ? "#3c434d" : "#d3d8e1")
    Behavior on color { ColorAnimation { duration: Theme.durationNormal } }
    Accessible.role: Accessible.CheckBox
    Accessible.name: name
    Accessible.checkable: true
    Accessible.checked: checked
    activeFocusOnTab: true
    function toggle() { checked = !checked; toggled(checked) }
    Keys.onSpacePressed: toggle()
    Keys.onReturnPressed: toggle()
    FocusRing { }
    Rectangle {
        width: parent.height - 4; height: width; radius: width / 2; y: 2
        x: root.checked ? parent.width - width - 2 : 2
        color: "#ffffff"
        Behavior on x { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
    }
    TapHandler { onTapped: root.toggle() }
}
