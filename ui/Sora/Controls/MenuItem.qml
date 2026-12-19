import QtQuick
import QtQuick.Templates as T
import QtQuick.Controls.impl
import Sora.UI as UI

T.MenuItem {
    id: control
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.windowText: UI.Theme.text
    palette.disabled.windowText: UI.Theme.textDisabled
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, 33)
    leftPadding: 11; rightPadding: 11; spacing: 11
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    icon.width: 16; icon.height: 16
    icon.color: control.palette.windowText
    contentItem: IconLabel {
        // Place réservée à droite pour la coche ou la flèche de sous-menu.
        rightPadding: control.subMenu || control.checkable ? 22 : 0
        spacing: control.spacing; mirrored: control.mirrored; display: control.display
        alignment: Qt.AlignLeft
        icon: control.icon; text: control.text; font: control.font
        color: control.palette.windowText
    }
    indicator: Text {
        visible: control.checkable && control.checked
        x: control.width - width - control.rightPadding; y: (control.height - height) / 2
        text: "✓"; color: UI.Theme.accent; font.pixelSize: UI.Theme.fontBody
    }
    arrow: Text {
        visible: !!control.subMenu
        x: control.width - width - control.rightPadding; y: (control.height - height) / 2
        text: "›"; color: UI.Theme.textSecondary; font.pixelSize: 16
    }
    background: Rectangle {
        implicitWidth: 200; implicitHeight: 33; radius: 8
        color: control.highlighted ? UI.Theme.selection : "transparent"
    }
}
