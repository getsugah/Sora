import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.Popup {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    padding: 12
    background: Rectangle {
        radius: 12; color: UI.Theme.menu; border.color: UI.Theme.menuBorder
        UI.Shadow { anchors.fill: parent; radius: parent.radius }
    }
    T.Overlay.modal: Rectangle { color: UI.Theme.scrim }
    T.Overlay.modeless: Rectangle { color: "transparent" }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: UI.Theme.durationFast } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: UI.Theme.durationFast } }
}
