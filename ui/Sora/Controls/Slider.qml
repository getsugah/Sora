import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.Slider {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitHandleWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitHandleHeight + topPadding + bottomPadding)
    padding: 4
    handle: Rectangle {
        x: control.leftPadding + ((control.orientation === Qt.Horizontal) ? control.visualPosition * (control.availableWidth - width) : (control.availableWidth - width) / 2)
        y: control.topPadding + ((control.orientation === Qt.Horizontal) ? (control.availableHeight - height) / 2 : control.visualPosition * (control.availableHeight - height))
        implicitWidth: 18; implicitHeight: 18; radius: 9
        color: UI.Theme.knob; border.color: UI.Theme.border
        scale: control.pressed ? 1.1 : 1
        Behavior on scale { NumberAnimation { duration: UI.Theme.durationFast } }
        UI.FocusRing { visible: control.visualFocus }
    }
    background: Rectangle {
        x: control.leftPadding + ((control.orientation === Qt.Horizontal) ? 0 : (control.availableWidth - width) / 2)
        y: control.topPadding + ((control.orientation === Qt.Horizontal) ? (control.availableHeight - height) / 2 : 0)
        implicitWidth: (control.orientation === Qt.Horizontal) ? 160 : 4; implicitHeight: (control.orientation === Qt.Horizontal) ? 4 : 160
        width: (control.orientation === Qt.Horizontal) ? control.availableWidth : implicitWidth
        height: (control.orientation === Qt.Horizontal) ? implicitHeight : control.availableHeight
        radius: 2; color: UI.Theme.track; opacity: control.enabled ? 1 : 0.5
        Rectangle {
            y: (control.orientation === Qt.Horizontal) ? 0 : control.visualPosition * parent.height
            width: (control.orientation === Qt.Horizontal) ? control.position * parent.width : parent.width
            height: (control.orientation === Qt.Horizontal) ? parent.height : control.position * parent.height
            radius: 2; color: UI.Theme.accent
        }
    }
}
