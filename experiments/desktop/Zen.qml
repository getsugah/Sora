import QtQuick

// Zen : le paysage seul, par-dessus les fenêtres, le dock et les îlots.
// Les fenêtres ne sont pas touchées : en sortant, tout est comme avant.
// Ce n'est pas un verrouillage (voir docs/DECISIONS.md).
Item {
    id: root
    width: Screen.width
    height: Screen.height
    focus: true
    readonly property bool shown: desktop.zen
    // Ignore le clic ou la touche qui vient de lancer le Zen.
    property bool armed: false
    property point origin: Qt.point(-1, -1)
    opacity: shown ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: root.shown ? 900 : 450; easing.type: Easing.InOutCubic } }
    onShownChanged: {
        armed = false
        origin = Qt.point(-1, -1)
        if (shown) { arm.restart(); forceActiveFocus() }
    }
    Timer { id: arm; interval: 900; onTriggered: root.armed = true }
    function leave() { if (root.armed && root.shown) desktop.toggleZen() }

    Background {
        id: scene
        anchors.fill: parent
        transformOrigin: Item.Center
        // Respiration très lente, presque imperceptible.
        SequentialAnimation on scale {
            running: root.shown
            loops: Animation.Infinite
            NumberAnimation { from: 1.0; to: 1.06; duration: 45000; easing.type: Easing.InOutSine }
            NumberAnimation { from: 1.06; to: 1.0; duration: 45000; easing.type: Easing.InOutSine }
        }
    }
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.BlankCursor
        onPressed: root.leave()
        onWheel: root.leave()
        onPositionChanged: mouse => {
            if (root.origin.x < 0) { root.origin = Qt.point(mouse.x, mouse.y); return }
            if (Math.abs(mouse.x - root.origin.x) + Math.abs(mouse.y - root.origin.y) > 12) root.leave()
        }
    }
    Keys.onPressed: event => { root.leave(); event.accepted = true }
}
