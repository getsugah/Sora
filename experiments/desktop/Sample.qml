import QtQuick
import Sora.UI as S

// Cadre des fenêtres de démonstration. Hako dessine sa propre barre unifiée ;
// Kagami et Fude gardent une barre de titre simple. Boutons de fenêtre à droite.
Rectangle {
    id: sample
    width: kind === 0 ? 860 : 548
    height: kind === 0 ? 520 : 350
    radius: S.Theme.radiusWindow
    color: S.Theme.window
    border.color: Window.active ? S.Theme.border : S.Theme.line
    readonly property var view: Window.window
    readonly property bool unified: kind === 0
    Item {
        visible: !sample.unified
        x: 1; y: 1; height: 40; width: parent.width - 2
        S.Label {
            x: 16; anchors.verticalCenter: parent.verticalCenter
            text: sample.view ? sample.view.title : ""
            font.weight: Font.Medium
            color: Window.active ? S.Theme.text : S.Theme.textSecondary
        }
        MouseArea {
            anchors.fill: parent
            onPressed: sample.view.startSystemMove()
            onDoubleClicked: sample.toggleMaximized()
        }
    }
    function toggleMaximized() {
        if (view.visibility === Window.Maximized) view.showNormal()
        else view.showMaximized()
    }
    Loader {
        anchors.fill: parent
        anchors.margins: 1
        anchors.topMargin: sample.unified ? 1 : 41
        sourceComponent: kind === 0 ? files : kind === 1 ? photo : note
    }
    S.WindowButtons {
        id: controls
        z: 10
        anchors.right: parent.right; anchors.rightMargin: 14
        y: sample.unified ? 15 : 10
        active: Window.active
        maximized: sample.view && sample.view.visibility === Window.Maximized
        onMinimizeRequested: sample.view.showMinimized()
        onMaximizeRequested: sample.toggleMaximized()
        onCloseRequested: sample.view.close()
    }
    Component {
        id: files
        HakoWorkspace { windowControlsWidth: controls.width + 14 }
    }
    Component { id: photo; Landscape { dawn: true } }
    Component {
        id: note
        TextEdit {
            padding: 22; color: S.Theme.text; font.family: "Inter"; font.pixelSize: 16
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
