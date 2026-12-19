import QtQuick
import Sora.UI

// Icône d'application : l'image si elle se charge, sinon une tuile teintée avec l'initiale.
Item {
    id: appIcon
    property url source
    property string name
    property color tint: Theme.accent
    property int size: 44
    property bool showInitial: true
    readonly property bool loaded: image.status === Image.Ready
    implicitWidth: size; implicitHeight: size
    Rectangle {
        anchors.fill: parent; radius: Math.round(appIcon.width * 0.24)
        visible: !appIcon.loaded
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.lighter(appIcon.tint, 1.25) }
            GradientStop { position: 1; color: appIcon.tint }
        }
        Text {
            visible: appIcon.showInitial
            anchors.centerIn: parent; text: (appIcon.name || "?").charAt(0).toUpperCase(); color: Theme.tintText
            font.family: Theme.font; font.pixelSize: Math.round(appIcon.width * 0.46); font.weight: Font.DemiBold
        }
    }
    Image {
        id: image
        anchors.fill: parent; source: appIcon.source; asynchronous: true
        sourceSize: Qt.size(appIcon.width * 2, appIcon.height * 2); fillMode: Image.PreserveAspectFit; smooth: true; mipmap: true
        visible: appIcon.loaded
    }
}
