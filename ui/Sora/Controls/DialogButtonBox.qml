import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.DialogButtonBox {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    spacing: 8; padding: 24; topPadding: 8
    alignment: Qt.AlignRight
    // Action principale à droite, comme dans tout Sora.
    buttonLayout: T.DialogButtonBox.GnomeLayout
    delegate: Button { highlighted: DialogButtonBox.buttonRole === DialogButtonBox.AcceptRole || DialogButtonBox.buttonRole === DialogButtonBox.YesRole }
    contentItem: ListView {
        implicitWidth: contentWidth; model: control.contentModel
        spacing: control.spacing; orientation: ListView.Horizontal
        boundsBehavior: Flickable.StopAtBounds; snapMode: ListView.SnapToItem
    }
    background: Item { }
}
