import QtQuick
import Sora.Files 1.0
import Sora.UI as S

Rectangle {
    id: workspace
    color: S.Theme.window
    radius: S.Theme.radiusWindow
    // Marge réservée aux boutons de fenêtre dessinés par le cadre, en haut à droite.
    property int windowControlsWidth: 0
    property bool split: false
    readonly property bool stacked: split && width < 650
    property int active: 0
    readonly property var pane: active === 0 ? left : right
    readonly property bool unlocked: pane.page !== null && !pane.page.modalOpen
    function toggleSplit() {
        if (!split && !right.count) right.add(left.page.browser.path)
        split = !split
        if (!split) active = 0
    }
    Shortcut { enabled: unlocked; sequence: "F3"; onActivated: toggleSplit() }
    Shortcut { enabled: unlocked; sequence: "Ctrl+T"; onActivated: pane.add(pane.page.browser.path) }
    Shortcut { enabled: unlocked; sequence: "Ctrl+W"; onActivated: pane.closeTab() }
    Shortcut { enabled: unlocked; sequence: "Ctrl+Tab"; onActivated: pane.current = (pane.current + 1) % pane.count }
    component Tool: Rectangle {
        property string symbol
        signal clicked()
        width: 24; height: 24; radius: 6
        color: hover.hovered ? S.Theme.control : "transparent"
        opacity: enabled ? 1 : .35
        S.Glyph { anchors.centerIn: parent; width: 12; height: 12; kind: parent.symbol }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: parent.clicked() }
    }
    component Pane: Item {
        id: panel
        required property int number
        property int current: 0
        readonly property int count: tabs.count
        readonly property var page: pages.count && current < pages.count ? pages.itemAt(current) : null
        readonly property bool chosen: workspace.active === number
        function add(path) {
            tabs.append({initial: path || ""})
            current = count - 1
        }
        function closeTab(closing = current) {
            if (count < 2 || pages.itemAt(closing).browser.busy) return
            if (closing <= current) current = Math.max(0, current - 1)
            tabs.remove(closing)
        }
        PointHandler {
            acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.BackButton | Qt.ForwardButton
            onActiveChanged: if (active) workspace.active = panel.number
        }
        ListModel { id: tabs }
        readonly property bool tabbed: count > 1
        // En haut à droite de la fenêtre, le panneau laisse la place aux boutons de fenêtre.
        readonly property bool cornered: number === (workspace.split && !workspace.stacked ? 1 : 0)
        ListView {
            id: strip
            visible: panel.tabbed
            x: 8; y: 6
            width: parent.width - x - 10 - (panel.cornered ? workspace.windowControlsWidth : 0); height: 30
            orientation: ListView.Horizontal; spacing: 3; clip: true
            model: tabs; currentIndex: panel.current
            highlightMoveDuration: 0
            delegate: Rectangle {
                required property int index
                readonly property var tab: index < pages.count ? pages.itemAt(index) : null
                width: Math.min(163, Math.max(101, strip.width / panel.count - 3))
                height: 28; radius: S.Theme.radiusControl
                color: panel.current !== index ? "transparent" : panel.chosen ? S.Theme.selection : S.Theme.control
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 11; width: parent.width - 43; elide: Text.ElideRight
                    text: parent.tab ? parent.tab.title : ""
                    textFormat: Text.PlainText
                    color: S.Theme.text; font.family: S.Theme.font; font.pixelSize: 12
                }
                MouseArea {
                    width: parent.width - 30; height: parent.height
                    onClicked: panel.current = index
                }
                Tool {
                    anchors.right: parent.right; anchors.rightMargin: 3; anchors.verticalCenter: parent.verticalCenter
                    symbol: "close"; visible: panel.count > 1
                    onClicked: panel.closeTab(index)
                }
            }
        }
        Repeater {
            id: pages
            model: tabs
            Hako {
                required property int index
                required property string initial
                browser: HakoModel {}
                Component.onCompleted: browser.open(initial || browser.home)
                y: panel.tabbed ? 40 : 0; width: panel.width; height: panel.height - y
                visible: index === panel.current
                currentPane: visible && panel.chosen
                headerInset: panel.cornered && !panel.tabbed ? workspace.windowControlsWidth : 0
                splitActive: workspace.split
                onNewTabRequested: panel.add(browser.path)
                onSplitRequested: workspace.toggleSplit()
            }
        }
    }
    Pane {
        id: left; number: 0
        width: workspace.split && !workspace.stacked ? Math.floor((parent.width - 4) / 2) : parent.width
        height: workspace.stacked ? Math.floor((parent.height - 4) / 2) : parent.height
        Component.onCompleted: add(typeof startPath === "string" ? startPath : "")
    }
    Rectangle {
        visible: workspace.split; color: S.Theme.sideEdge; z: 5
        x: workspace.stacked ? 0 : left.width + 1; y: workspace.stacked ? left.height + 1 : 0
        width: workspace.stacked ? parent.width : 2; height: workspace.stacked ? 2 : parent.height
    }
    Pane {
        id: right; number: 1
        visible: workspace.split
        x: workspace.stacked ? 0 : left.width + 4
        y: workspace.stacked ? left.height + 4 : 0
        width: left.width; height: left.height
    }
}
