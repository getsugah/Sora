import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.Label {
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.windowText: UI.Theme.text
    palette.disabled.windowText: UI.Theme.textDisabled
    color: palette.windowText
    linkColor: UI.Theme.link
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
}
