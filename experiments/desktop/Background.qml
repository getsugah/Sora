import QtQuick

Rectangle {
    width: Screen.width
    height: Screen.height
    color: "#263c54"  // fixe : teinte de repli du fond d'écran
    Landscape {
        anchors.fill: parent
        visible: sessionSettings.wallpaper !== "slate" && photo.status !== Image.Ready
        dawn: sessionSettings.wallpaper === "dawn"
        onDawnChanged: requestPaint()
    }
    Image {
        id: photo
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        sourceSize: Qt.size(width, height)
        autoTransform: true
        asynchronous: true
        cache: false
        source: sessionSettings.photo
    }
}
