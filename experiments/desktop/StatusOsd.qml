import QtQuick
import Sora.UI as S

Rectangle {
    id: card
    width: 248
    height: 72
    radius: S.Theme.radiusControl
    color: S.Theme.menu
    border.color: S.Theme.menuBorder

    property string label: ""
    property string indicator: ""
    property int level: -1
    property bool muted: false
    property string glyph: "sound"

    Accessible.role: Accessible.StaticText
    Accessible.name: label + " " + (level >= 0 ? (muted ? "Son coupé" : level + " %") : "")

    Row {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12
        Rectangle {
            width: 42
            height: 42
            radius: S.Theme.radiusControl
            color: S.Theme.control
            anchors.verticalCenter: parent.verticalCenter
            S.Glyph {
                anchors.centerIn: parent
                width: 22
                height: 22
                visible: card.level >= 0 || card.indicator === ""
                kind: card.glyph
            }
            Rectangle {
                anchors.centerIn: parent
                width: 24
                height: 2
                radius: 1
                rotation: -42
                color: S.Theme.text
                visible: card.level >= 0 && card.muted
            }
            Text {
                anchors.centerIn: parent
                visible: card.level < 0 && card.indicator !== ""
                text: card.indicator
                font.pixelSize: 15
                font.weight: Font.DemiBold
                color: S.Theme.text
            }
        }
        Column {
            width: parent.width - 54
            anchors.verticalCenter: parent.verticalCenter
            spacing: 7
            S.Label {
                text: card.level < 0 ? card.label : card.muted ? "Son coupé" : card.label + " · " + card.level + " %"
                font.weight: Font.DemiBold
            }
            Rectangle {
                visible: card.level >= 0
                width: parent.width
                height: 5
                radius: 3
                color: S.Theme.track
                Rectangle {
                    width: parent.width * (card.muted ? 0 : Math.min(card.level, 100) / 100)
                    height: parent.height
                    radius: parent.radius
                    color: S.Theme.accent
                }
            }
        }
    }
}
