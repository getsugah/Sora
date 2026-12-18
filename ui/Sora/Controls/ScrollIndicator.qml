import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.ScrollIndicator {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight, implicitContentHeight + topPadding + bottomPadding)
    padding: 2
    contentItem: Rectangle {
        implicitWidth: 3; implicitHeight: 3; radius: 1.5
        color: UI.Theme.textDisabled
        opacity: control.active && control.size < 1.0 ? 0.8 : 0
        Behavior on opacity { NumberAnimation { duration: UI.Theme.durationNormal } }
    }
}
