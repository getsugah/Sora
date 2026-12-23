pragma ComponentBehavior: Bound
import QtQuick
import Sora.Controls as C
import Sora.UI as S

Item {
    id: root
    required property var activity
    required property var metrics
    required property var options
    readonly property int cpuWidth: options.madoCpu && options.madoCpuTemperature ? 112
                                   : options.madoCpu || options.madoCpuTemperature ? 76 : 0
    readonly property int gpuWidth: options.madoGpu && options.madoGpuTemperature ? 112
                                   : options.madoGpu || options.madoGpuTemperature ? 76 : 0
    readonly property int ramWidth: options.madoRam ? 68 : 0
    readonly property int groups: Number(cpuWidth > 0) + Number(gpuWidth > 0) + Number(ramWidth > 0)
    readonly property bool active: !!activity.title
    readonly property bool expanded: hover.hovered && (active
        ? !!activity.description || activity.details.length > 0 : groups > 0)
    readonly property real activityOpacity: taskLayer.opacity
    readonly property int compactWidth: active
        ? Math.max(184, Math.min(350, taskTitle.implicitWidth + taskProgress.implicitWidth + 58))
        : cpuWidth + gpuWidth + ramWidth + 24 + Math.max(0, groups - 1) * 10
    // Conserver le contenu sortant durant le fondu vers les mesures.
    property var shownActivity: ({})
    onActivityChanged: if (activity.title) shownActivity = activity
    readonly property int panelHeight: !expanded ? 36 : active ? 50 + activityDetails.implicitHeight
                                                       : 18 + hardwareDetails.implicitHeight

    function percent(value) {
        return value === undefined ? "—" : value + " %"
    }
    function degrees(value) {
        return value === undefined ? "—" : value + " °C"
    }

    function join(parts) {
        return parts.filter(Boolean).join(" · ")
    }
    // MHz → « 4,2 GHz ».
    function ghz(mhz) {
        return mhz ? (mhz / 1000).toLocaleString(Qt.locale("fr_FR"), "f", 1) + " GHz" : ""
    }

    function reading(label, load, temperature, showLoad, showTemperature) {
        const parts = []
        if (showLoad) parts.push(percent(load))
        if (showTemperature) parts.push(degrees(temperature))
        return parts.length ? label + " " + parts.join(" · ") : ""
    }
    readonly property string cpuReading: reading("CPU", metrics.cpu, metrics.cpuTemperature, options.madoCpu, options.madoCpuTemperature)
    readonly property string gpuReading: reading("GPU", metrics.gpu, metrics.gpuTemperature, options.madoGpu, options.madoGpuTemperature)
    readonly property string ramReading: options.madoRam ? "RAM " + percent(metrics.ram) : ""

    Accessible.role: Accessible.StaticText
    Accessible.name: active ? activity.title + " · " + taskProgress.text
                            : ["Mado", cpuReading, gpuReading, ramReading].filter(Boolean).join(" · ")
    Accessible.description: active ? [activity.description].concat(Array.from(activity.details)).filter(Boolean).join(" · ") : ""

    HoverHandler { id: hover; blocking: true }

    component Caption: S.Label {
        font.pixelSize: 11
        textFormat: Text.PlainText
        elide: Text.ElideRight
    }

    // Colonne de la vue dépliée : nom, valeur principale, précisions, jauge facultative.
    component Detail: Column {
        id: detail
        required property string label
        required property string value
        property var lines: []
        property string gauge: ""
        property real fill: -1
        width: hardwareDetails.column
        spacing: 2
        Caption { width: parent.width; text: detail.label; color: S.Theme.textSecondary }
        S.Label {
            width: parent.width
            text: detail.value
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.pixelSize: 20
            font.weight: Font.DemiBold
        }
        Repeater {
            model: detail.lines.filter(Boolean)
            Caption {
                required property string modelData
                width: detail.width
                text: modelData
            }
        }
        Caption {
            visible: detail.gauge.length > 0
            width: parent.width
            topPadding: 2
            text: detail.gauge
            color: S.Theme.textSecondary
        }
        Rectangle {
            visible: detail.fill >= 0
            width: parent.width
            height: 2
            radius: 1
            color: S.Theme.track
            Rectangle {
                height: parent.height
                radius: 1
                color: S.Theme.accent
                width: parent.width * Math.min(100, Math.max(0, detail.fill)) / 100
            }
        }
    }

    component Metric: Item {
        id: metric
        required property string label
        required property var value
        property var temperature
        property bool showLoad: true
        property bool showTemperature: false

        Caption {
            width: parent.width
            y: metric.showLoad ? 7 : (parent.height - height) / 2
            text: root.reading(metric.label, metric.value, metric.temperature, metric.showLoad,
                               metric.showTemperature && (!metric.showLoad || metric.width >= 100))
            font.weight: Font.Medium
        }
        Rectangle {
            y: 24
            width: parent.width
            height: 2
            radius: 1
            color: S.Theme.track
            visible: metric.showLoad && metric.value !== undefined
            Rectangle {
                height: parent.height
                radius: 1
                color: S.Theme.accent
                width: metric.value === undefined ? 0 : parent.width * metric.value / 100
                Behavior on width {
                    enabled: !root.active
                    NumberAnimation { duration: S.Theme.durationNormal; easing.type: Easing.OutCubic }
                }
            }
        }
    }

    Item {
        anchors.fill: parent
        opacity: root.active ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: S.Theme.durationNormal } }

        Row {
            id: metricsRow
            x: 12
            opacity: root.expanded ? 0 : 1
            Behavior on opacity { NumberAnimation { duration: S.Theme.durationNormal } }
            width: parent.width - 24
            height: 36
            spacing: 10
            readonly property real available: Math.max(0, width - Math.max(0, root.groups - 1) * spacing)
            readonly property real columnScale: root.groups ? available / (root.cpuWidth + root.gpuWidth + root.ramWidth) : 0
            Metric {
                visible: root.cpuWidth > 0
                width: root.cpuWidth * metricsRow.columnScale; height: 36
                label: "CPU"; value: root.metrics.cpu; temperature: root.metrics.cpuTemperature
                showLoad: root.options.madoCpu; showTemperature: root.options.madoCpuTemperature
            }
            Metric {
                visible: root.gpuWidth > 0
                width: root.gpuWidth * metricsRow.columnScale; height: 36
                label: "GPU"; value: root.metrics.gpu; temperature: root.metrics.gpuTemperature
                showLoad: root.options.madoGpu; showTemperature: root.options.madoGpuTemperature
            }
            Metric {
                visible: root.ramWidth > 0
                width: root.ramWidth * metricsRow.columnScale; height: 36
                label: "RAM"; value: root.metrics.ram
            }
        }

        // Vue dépliée : chaque colonne détaille sa mesure, sans répéter la ligne compacte.
        Row {
            id: hardwareDetails
            x: 12; y: 9
            width: parent.width - 24
            spacing: 10
            opacity: root.expanded && !root.active ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: S.Theme.durationNormal } }
            readonly property real column: root.groups ? (width - (root.groups - 1) * spacing) / root.groups : 0
            readonly property bool power: !!root.options.madoPower

            Detail {
                visible: root.cpuWidth > 0
                label: "CPU"
                value: root.options.madoCpu ? root.percent(root.metrics.cpu) : root.degrees(root.metrics.cpuTemperature)
                lines: [
                    root.join([root.options.madoCpu && root.options.madoCpuTemperature ? root.degrees(root.metrics.cpuTemperature) : "",
                               hardwareDetails.power ? root.ghz(root.metrics.cpuFrequency) : ""]),
                    hardwareDetails.power && root.metrics.cpuPower !== undefined ? root.metrics.cpuPower + " W" : ""
                ]
            }
            Detail {
                visible: root.gpuWidth > 0
                label: "GPU"
                value: root.options.madoGpu ? root.percent(root.metrics.gpu) : root.degrees(root.metrics.gpuTemperature)
                lines: [
                    root.join([root.options.madoGpu && root.options.madoGpuTemperature ? root.degrees(root.metrics.gpuTemperature) : "",
                               hardwareDetails.power ? root.ghz(root.metrics.gpuFrequency) : ""]),
                    hardwareDetails.power && root.metrics.gpuPower !== undefined
                        ? root.metrics.gpuPower + (root.metrics.gpuPowerCap ? " / " + root.metrics.gpuPowerCap : "") + " W" : "",
                    hardwareDetails.power && root.metrics.gpuFan !== undefined ? "Ventilateur " + root.metrics.gpuFan + " tr/min" : ""
                ]
                gauge: root.options.madoGpu && root.metrics.vram ? "VRAM " + root.metrics.vram : ""
                fill: root.metrics.vramUsage === undefined ? -1 : root.metrics.vramUsage
            }
            Detail {
                visible: root.ramWidth > 0
                label: "RAM"
                value: root.metrics.ramUsed || "—"
                lines: [root.metrics.ramTotal ? "sur " + root.metrics.ramTotal : "",
                        root.metrics.swapUsed ? "Swap " + root.metrics.swapUsed : ""]
                gauge: root.metrics.ram === undefined ? "" : root.percent(root.metrics.ram)
                fill: root.metrics.ram === undefined ? -1 : root.metrics.ram
            }
        }
    }

    Item {
        id: taskLayer
        anchors.fill: parent
        opacity: root.active ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: S.Theme.durationNormal } }

        Image {
            x: 12; y: 9; width: 18; height: 18
            sourceSize: Qt.size(32, 32)
            source: root.shownActivity.icon ? "image://apps/" + root.shownActivity.icon : "image://apps/system-run"
        }
        S.Label {
            id: taskTitle
            x: 38; y: 5
            width: Math.max(0, taskProgress.x - x - 8)
            text: root.shownActivity.title || ""
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.pixelSize: 13
            font.weight: Font.Medium
        }
        Caption {
            id: taskProgress
            anchors.right: parent.right
            anchors.rightMargin: 12
            y: 6
            text: !root.shownActivity.title ? "" : root.shownActivity.caption ? root.shownActivity.caption
                  : root.shownActivity.progress < 0
                  ? qsTr("En cours") : Math.round(root.shownActivity.progress * 100) + " %"
            color: S.Theme.textSecondary
        }
        C.ProgressBar {
            x: 38; y: 26; width: parent.width - x - 12; height: 2
            visible: taskLayer.opacity > 0 && root.shownActivity.bar !== false
            indeterminate: root.shownActivity.progress < 0
            value: root.shownActivity.title ? Math.max(0, root.shownActivity.progress) : 0
        }

        Column {
            id: activityDetails
            x: 12; y: 41; width: parent.width - 24
            opacity: root.expanded && root.active ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: S.Theme.durationNormal } }
            spacing: 4

            Caption {
                width: parent.width
                visible: text.length > 0
                text: root.shownActivity.description || ""
                wrapMode: Text.Wrap
                maximumLineCount: 2
            }
            Repeater {
                model: root.shownActivity.details || []
                Caption {
                    required property string modelData
                    width: activityDetails.width
                    text: modelData
                    color: S.Theme.textSecondary
                }
            }
        }
    }
}
