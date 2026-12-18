import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

// Barre de défilement fine, épaissie au survol, masquée au repos.
T.ScrollBar {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight, implicitContentHeight + topPadding + bottomPadding)
    padding: 2
    visible: policy !== T.ScrollBar.AlwaysOff
    minimumSize: orientation === Qt.Horizontal ? height / width : width / height
    contentItem: Rectangle {
        implicitWidth: control.interactive ? (control.hovered || control.pressed ? 8 : 5) : 3
        implicitHeight: implicitWidth
        radius: width / 2
        color: control.pressed ? UI.Theme.textSecondary : UI.Theme.textDisabled
        opacity: control.policy === T.ScrollBar.AlwaysOn || (control.active && control.size < 1.0) ? 0.8 : 0
        Behavior on opacity { NumberAnimation { duration: UI.Theme.durationNormal } }
        Behavior on implicitWidth { NumberAnimation { duration: UI.Theme.durationFast } }
    }
}
