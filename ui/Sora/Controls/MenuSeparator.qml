import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.MenuSeparator {
    implicitWidth: 200; implicitHeight: 9
    padding: 4; leftPadding: 8; rightPadding: 8
    contentItem: Rectangle { implicitHeight: 1; color: UI.Theme.line }
}
