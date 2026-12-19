import QtQuick
import QtQuick.Templates as T
import QtQuick.Controls.impl
import Sora.UI as UI

// Bouton : « highlighted » = action principale (accent), « flat » = discret sans fond au repos.
T.Button {
    id: control
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.buttonText: UI.Theme.text
    palette.disabled.buttonText: UI.Theme.textDisabled
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding, 32)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    // Marge latérale réduite pour un bouton icône seule (sinon l'icône est écrasée dans un bouton étroit).
    readonly property real sidePadding: text.length > 0 && display !== T.AbstractButton.IconOnly ? 14 : 8
    padding: 6; leftPadding: sidePadding; rightPadding: sidePadding; spacing: 6
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody; font.weight: Font.Medium
    icon.width: 16; icon.height: 16
    icon.color: enabled && highlighted ? UI.Theme.accentText : palette.buttonText
    contentItem: IconLabel {
        spacing: control.spacing; mirrored: control.mirrored; display: control.display
        icon: control.icon; text: control.text; font: control.font
        color: control.enabled && control.highlighted ? UI.Theme.accentText : control.palette.buttonText
    }
    background: Rectangle {
        implicitWidth: 88; implicitHeight: 32
        radius: UI.Theme.radiusControl
        color: !control.enabled ? (control.flat ? "transparent" : UI.Theme.control)
             : control.highlighted ? (control.down ? Qt.darker(UI.Theme.accent, 1.2) : control.hovered ? Qt.lighter(UI.Theme.accent, 1.08) : UI.Theme.accent)
             : control.down || control.checked ? Qt.darker(UI.Theme.control, 1.6) : control.hovered ? UI.Theme.hover
             : control.flat ? "transparent" : UI.Theme.control
        Behavior on color { ColorAnimation { duration: UI.Theme.durationFast } }
        UI.FocusRing { visible: control.visualFocus }
    }
}
