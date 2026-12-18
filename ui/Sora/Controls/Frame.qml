import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.Frame {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    padding: 12
    background: Rectangle { radius: UI.Theme.radiusCard; color: UI.Theme.card; border.color: UI.Theme.line }
}
