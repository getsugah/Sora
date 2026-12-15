// Sélecteur à segments : une seule option active, pastille glissante.
import QtQuick
import Sora.UI

Rectangle {
    id: root
    property var options: []
    property int currentIndex: 0
    property int segmentWidth: 56
    property string name
    signal activated(int index)
    implicitWidth: options.length * segmentWidth + 4; implicitHeight: 24
    radius: Theme.radiusControl
    color: Theme.control
    Accessible.role: Accessible.PageTabList
    Accessible.name: name
    activeFocusOnTab: true
    function select(i) {
        if (i < 0 || i >= options.length || i === currentIndex) return
        currentIndex = i; activated(i)
    }
    Keys.onLeftPressed: select(currentIndex - 1)
    Keys.onRightPressed: select(currentIndex + 1)
    Keys.onPressed: (e) => { if (e.key === Qt.Key_Home) select(0); else if (e.key === Qt.Key_End) select(options.length - 1) }
    FocusRing { }
    Rectangle {
        x: 2 + root.currentIndex * root.segmentWidth; y: 2
        width: root.segmentWidth; height: parent.height - 4; radius: Theme.radiusControl - 1
        color: Theme.raised; border.color: Theme.line
        Behavior on x { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
    }
    Row {
        x: 2
        Repeater {
            model: root.options
            Label {
                required property string modelData
                required property int index
                width: root.segmentWidth; height: root.height
                horizontalAlignment: Text.AlignHCenter
                text: modelData; font.pixelSize: Theme.fontSmall
                color: index === root.currentIndex ? Theme.text : Theme.textSecondary
                Accessible.role: Accessible.PageTab
                Accessible.name: modelData
                TapHandler { onTapped: root.select(index) }
            }
        }
    }
}
