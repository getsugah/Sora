import QtQuick

Rectangle {
    id: root
    width: 440
    height: 56
    radius: 16
    color: "#151D28"
    property var windows: JSON.parse(bridge.snapshot)
    property int step: 0
    onWindowsChanged: {
        if (!testing) return
        console.log("WINDOWS", JSON.stringify(windows))
        if (step === 2 && windows.length === 1 && windows[0].name === "Xmessage") {
            console.log("REMOVED_OK")
            return
        }
        if (windows.length !== 2) return
        const current = windows.find(w => w.active)
        const target = windows.find(w => !w.active)
        if (!current || !target || current.id === target.id) return
        if ((step === 0 && current.name === "Xmessage") ||
            (step === 1 && current.name === "org.freedesktop.weston.simple-shm")) {
            step++
            console.log("REQUEST", target.name)
            bridge.activate(target.id)
        } else if (step === 2 && current.name === "Xmessage") {
            console.log("ROUNDTRIP_OK")
        }
    }
    Text {
        anchors.centerIn: parent
        visible: root.windows.length === 0
        text: "Sora"
        color: "#8BAEC8"
    }
    Row {
        anchors.centerIn: parent
        spacing: Math.min(6, 200 / Math.max(1, root.windows.length))
        Repeater {
            model: root.windows
            Rectangle {
                required property var modelData
                radius: 10
                width: Math.min(204, (414 - parent.spacing * (root.windows.length - 1)) / Math.max(1, root.windows.length))
                height: 40
                color: modelData.active ? "#8BAEC8" : "#263648"
                Text {
                    anchors.centerIn: parent
                    width: parent.width - 18
                    text: modelData.title || modelData.name
                    textFormat: Text.PlainText
                    elide: Text.ElideLeft
                    horizontalAlignment: Text.AlignHCenter
                    color: modelData.active ? "#151D28" : "#E9EDF2"
                }
                TapHandler { onTapped: bridge.activate(modelData.id) }
            }
        }
    }
}
