import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

// Menu : surface flottante de Sora (même dessin que les menus de Hako).
T.Menu {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    margins: 6; padding: 6; overlap: 1
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    delegate: MenuItem { }
    contentItem: ListView {
        implicitHeight: contentHeight
        // Largeur du plus large élément : un libellé long élargit le menu au lieu d'être coupé.
        implicitWidth: {
            let w = 0
            for (let i = 0; i < control.count; ++i) { const it = control.itemAt(i); if (it) w = Math.max(w, it.implicitWidth) }
            return w
        }
        model: control.contentModel
        interactive: Window.window ? contentHeight + control.topPadding + control.bottomPadding > Window.window.height : false
        clip: true
        currentIndex: control.currentIndex
        ScrollIndicator.vertical: ScrollIndicator { }
    }
    background: Rectangle {
        implicitWidth: 220; implicitHeight: 32
        radius: 12; color: UI.Theme.menu; border.color: UI.Theme.menuBorder
        UI.Shadow { anchors.fill: parent; radius: parent.radius }
    }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: UI.Theme.durationFast } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: UI.Theme.durationFast } }
}
