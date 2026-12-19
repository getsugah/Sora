import QtQuick
import QtQuick.Templates as T
import QtQuick.Controls.impl
import Sora.UI as UI

// Bouton d'outil : discret, carré pour une icône seule.
T.ToolButton {
    id: control
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.buttonText: UI.Theme.text
    palette.disabled.buttonText: UI.Theme.textDisabled
    implicitWidth: Math.max(implicitBackgroundWidth, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight, implicitContentHeight + topPadding + bottomPadding)
    padding: 6; spacing: 6
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    icon.width: 16; icon.height: 16
    icon.color: control.palette.buttonText
    // IconLabel (Qt) : icône par nom ou par chemin résolu depuis le fichier appelant, teintée.
    contentItem: IconLabel {
        spacing: control.spacing; mirrored: control.mirrored; display: control.display
        icon: control.icon; text: control.text; font: control.font
        color: control.palette.buttonText
    }
    background: Rectangle {
        implicitWidth: 30; implicitHeight: 30; radius: UI.Theme.radiusControl
        color: control.down || control.checked ? Qt.darker(UI.Theme.control, 1.6) : control.hovered ? UI.Theme.hover : "transparent"
        Behavior on color { ColorAnimation { duration: UI.Theme.durationFast } }
        UI.FocusRing { visible: control.visualFocus }
    }
}
