import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.ToolTip {
    id: control
    x: parent ? (parent.width - implicitWidth) / 2 : 0
    y: -implicitHeight - 6
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    margins: 6; padding: 6; leftPadding: 9; rightPadding: 9
    delay: 600
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent | T.Popup.CloseOnReleaseOutsideParent
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontSmall
    contentItem: Text { text: control.text; font: control.font; color: UI.Theme.tooltipText; wrapMode: Text.Wrap }
    background: Rectangle { radius: 6; color: UI.Theme.tooltip }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: UI.Theme.durationFast } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: UI.Theme.durationFast } }
}
