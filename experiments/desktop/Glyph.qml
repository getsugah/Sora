import QtQuick

// Icônes fixes du dock (Applications, Hako, Kagami, Fude, Musubi, Session) :
// mêmes dessins que le thème d'icônes Sora (experiments/icons/make-icons.py --dock).
Item {
    id: icon
    required property int kind
    property bool hot: false
    Image {
        anchors.fill: parent
        source: "dock/" + icon.kind + ".svg"
        sourceSize: Qt.size(128, 128)
        smooth: true; mipmap: true
    }
    // Survol : léger éclaircissement, sur la surface du carré arrondi (8/128 de marge).
    Rectangle {
        x: parent.width * 8 / 128; y: x
        width: parent.width - 2 * x; height: width
        radius: parent.width * 28 / 128
        color: "white"  // fixe : reflet de survol posé sur l'icône colorée
        opacity: icon.hot ? .14 : 0
        Behavior on opacity { NumberAnimation { duration: 120 } }
    }
}
