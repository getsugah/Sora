import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

// Dialogue : carte de Sora, titre en tête, boutons en pied.
T.Dialog {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding, implicitHeaderWidth, implicitFooterWidth)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding + (implicitHeaderHeight > 0 ? implicitHeaderHeight + spacing : 0) + (implicitFooterHeight > 0 ? implicitFooterHeight + spacing : 0))
    padding: 24; topPadding: 12; spacing: 8
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    anchors.centerIn: parent
    background: Rectangle {
        radius: 16; color: UI.Theme.window; border.color: UI.Theme.border
        UI.Shadow { anchors.fill: parent; radius: parent.radius; depth: 24 }
    }
    header: Text {
        visible: control.title; text: control.title
        topPadding: 24; leftPadding: 24; rightPadding: 24
        font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontTitle; font.weight: Font.DemiBold
        color: UI.Theme.text; elide: Text.ElideRight
    }
    footer: DialogButtonBox { visible: count > 0 }
    T.Overlay.modal: Rectangle { color: UI.Theme.scrim }
    T.Overlay.modeless: Rectangle { color: "transparent" }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: UI.Theme.durationNormal; easing.type: Easing.OutCubic }
        NumberAnimation { property: "scale"; from: 0.97; to: 1; duration: UI.Theme.durationNormal; easing.type: Easing.OutCubic }
    }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: UI.Theme.durationFast } }
}
