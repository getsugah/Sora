import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

// Barre d'onglets : même dessin que Sora.UI Segmented.
T.TabBar {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    padding: 3; spacing: 2
    contentItem: ListView {
        model: control.contentModel; currentIndex: control.currentIndex
        spacing: control.spacing; orientation: ListView.Horizontal
        boundsBehavior: Flickable.StopAtBounds; flickableDirection: Flickable.AutoFlickIfNeeded
        snapMode: ListView.SnapToItem
        highlightMoveDuration: UI.Theme.durationNormal; highlightResizeDuration: UI.Theme.durationNormal
        highlight: Rectangle { radius: UI.Theme.radiusControl - 2; color: UI.Theme.raised }
    }
    background: Rectangle { radius: UI.Theme.radiusControl; color: UI.Theme.control }
}
