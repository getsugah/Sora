import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.Label {
    color: enabled ? UI.Theme.text : UI.Theme.textDisabled
    linkColor: UI.Theme.link
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
}
