import QtQuick
import Sora.Files 1.0

Rectangle {
    id: workspace
    color: "#162232"
    radius: 12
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
        width: 30; height: 28; radius: 7
        color: hover.hovered ? "#3c5470" : "transparent"
        opacity: enabled ? 1 : .35
        Text { anchors.centerIn: parent; text: parent.symbol; color: "#c4ddf6"; font.pixelSize: 18 }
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
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onActiveChanged: if (active) workspace.active = panel.number
        }
        ListModel { id: tabs }
        ListView {
            id: strip
            width: parent.width - 101; height: 31
            orientation: ListView.Horizontal; spacing: 3; clip: true
            model: tabs; currentIndex: panel.current
            highlightMoveDuration: 0
            delegate: Rectangle {
                required property int index
                readonly property var tab: index < pages.count ? pages.itemAt(index) : null
                width: Math.min(163, Math.max(101, strip.width / panel.count - 3))
                height: 30; radius: 7
                color: panel.current !== index ? "#1c2a3d" : panel.chosen ? "#375572" : "#293d54"
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 11; width: parent.width - 43; elide: Text.ElideRight
                    text: parent.tab ? parent.tab.title : ""
                    textFormat: Text.PlainText
                    color: "#e5eff9"; font.pixelSize: 13
                }
                MouseArea {
                    width: parent.width - 30; height: parent.height
                    onClicked: panel.current = index
                }
                Tool {
                    anchors.right: parent.right; symbol: "×"; visible: panel.count > 1
                    onClicked: panel.closeTab(index)
                }
            }
        }
        Row {
            anchors.right: parent.right; spacing: 2
            Tool { symbol: "+"; onClicked: panel.add(panel.page.browser.path) }
            Tool { symbol: "⚲"; rotation: -40; onClicked: panel.page.find() }
            Tool { symbol: workspace.split ? "▣" : "◫"; onClicked: workspace.toggleSplit() }
        }
        Repeater {
            id: pages
            model: tabs
            Hako {
                required property int index
                required property string initial
                browser: HakoModel {}
                Component.onCompleted: browser.open(initial || browser.home)
                y: 32; width: panel.width; height: panel.height - y
                visible: index === panel.current
                currentPane: visible && panel.chosen
            }
        }
    }
    Pane {
        id: left; number: 0
        width: workspace.split && !workspace.stacked ? Math.floor((parent.width - 4) / 2) : parent.width
        height: workspace.stacked ? Math.floor((parent.height - 4) / 2) : parent.height
        Component.onCompleted: add("")
    }
    Pane {
        id: right; number: 1
        visible: workspace.split
        x: workspace.stacked ? 0 : left.width + 4
        y: workspace.stacked ? left.height + 4 : 0
        width: left.width; height: left.height
    }
}
