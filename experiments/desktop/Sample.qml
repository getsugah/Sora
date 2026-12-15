import QtQuick

Rectangle {
    id: sample
    width: kind === 0 ? 816 : 548
    height: kind === 0 ? 490 : 350
    radius: 14
    color: "#162232"
    border.color: Window.active ? "#8298ad" : "#4d6077"
    readonly property var view: Window.window
    Rectangle {
        x: 1; y: 1; height: 35; width: parent.width - 2
        radius: 14
        color: "#162232"
        Text {
            x: 17; anchors.verticalCenter: parent.verticalCenter
            text: sample.view ? sample.view.title : ""
            color: "#e9edf2"; font.family: "Inter"; font.pixelSize: 14
        }
        MouseArea {
            anchors.fill: parent
            onPressed: sample.view.startSystemMove()
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 7
            Repeater {
                model: ["−","□","×"]
                Rectangle {
                    required property int index
                    required property string modelData
                    width: 32; height: 32; radius: 9
                    color: over.hovered ? (index === 2 ? "#994657" : "#31445c") : "transparent"
                    Text { anchors.centerIn: parent; text: parent.modelData; color: "#e9edf2"; font.pixelSize: 16 }
                    HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                    TapHandler {
                        onTapped: {
                            if(index === 0) sample.view.showMinimized()
                            else if(index === 2) sample.view.close()
                            else if(sample.view.visibility === Window.Maximized) sample.view.showNormal()
                            else sample.view.showMaximized()
                        }
                    }
                }
            }
        }
    }
    Loader {
        anchors.fill: parent
        anchors.margins: 2
        anchors.topMargin: 36
        sourceComponent: kind === 0 ? files : kind === 1 ? photo : note
    }
    Component {
        id: files
        HakoWorkspace {}
    }
    Component { id: photo; Landscape { dawn: true } }
    Component {
        id: note
        TextEdit {
            padding: 22; color: "#e9edf2"; font.family: "Inter"; font.pixelSize: 16
            wrapMode: TextEdit.Wrap; clip: true; selectByMouse: true
            text: "Au bord du lac\n\nLes montagnes prennent la couleur du soir.\n\n空   Sora"
        }
    }
    MouseArea {
        anchors.right: parent.right; anchors.bottom: parent.bottom
        width: 14; height: 14; cursorShape: Qt.SizeFDiagCursor
        onPressed: sample.view.startSystemResize(Qt.RightEdge | Qt.BottomEdge)
    }
}
