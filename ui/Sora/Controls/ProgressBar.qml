import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.ProgressBar {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth, implicitContentWidth)
    implicitHeight: Math.max(implicitBackgroundHeight, implicitContentHeight)
    contentItem: Item {
        implicitWidth: 160; implicitHeight: 4; clip: true
        Rectangle {
            id: bar
            height: parent.height; radius: 2; color: UI.Theme.accent
            width: control.indeterminate ? parent.width * 0.3 : control.visualPosition * parent.width
            Behavior on width { enabled: !control.indeterminate; NumberAnimation { duration: UI.Theme.durationNormal } }
            NumberAnimation on x {
                running: control.indeterminate && control.visible
                from: -bar.width; to: control.width; duration: 1200; loops: Animation.Infinite
            }
        }
    }
    background: Rectangle { implicitWidth: 160; implicitHeight: 4; radius: 2; color: UI.Theme.track }
}
