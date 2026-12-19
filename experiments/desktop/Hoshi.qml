import QtQuick
import Sora.Controls as C
import Sora.UI as S

// Hoshi, recherche universelle. Surface transparente sur tout l'écran : un clic à côté ferme.
// Flèches pour choisir, Entrée pour ouvrir, Échap pour fermer.
Item {
    id: root
    property int current: 0
    readonly property var rows: hoshi.results

    MouseArea { anchors.fill: parent; onClicked: hoshi.close() }
    Connections {
        target: hoshi
        function onOpenChanged() {
            if (!hoshi.open) return
            appear.restart()
            field.forceActiveFocus()
        }
        function onResultsChanged() {
            if (field.text !== hoshi.text) field.text = hoshi.text
            // Après une demande de confirmation, la ligne reste choisie.
            const confirming = root.rows.findIndex(r => r.confirm)
            root.current = confirming >= 0 ? confirming : 0
            list.positionViewAtIndex(root.current, ListView.Contain)
        }
    }
    function move(step) {
        if (!rows.length) return
        current = Math.max(0, Math.min(rows.length - 1, current + step))
        list.positionViewAtIndex(current, ListView.Contain)
    }

    Rectangle {
        id: panel
        width: Math.min(640, root.width - 32)
        x: (root.width - width) / 2
        y: Math.max(64, Math.round(root.height * 0.16))
        height: 64 + (rows.length ? Math.min(list.contentHeight + 12, root.height - y - 190) : 0)
        radius: 20; color: S.Theme.menu; border.color: S.Theme.menuBorder
        transform: Translate { id: shift }
        MouseArea { anchors.fill: parent }
        Behavior on height { NumberAnimation { duration: S.Theme.durationFast; easing.type: Easing.OutCubic } }
        ParallelAnimation {
            id: appear
            NumberAnimation { target: panel; property: "opacity"; from: 0; to: 1; duration: 150; easing.type: Easing.OutCubic }
            NumberAnimation { target: shift; property: "y"; from: -10; to: 0; duration: 200; easing.type: Easing.OutCubic }
        }
        C.ToolButton {
            enabled: false
            x: 16; y: 16; width: 32; height: 32
            icon.source: "symbols/system-search-symbolic.png"
            icon.width: 20; icon.height: 20; icon.color: S.Theme.textSecondary
            background: null
        }
        C.TextField {
            id: field
            x: 52; y: 8; width: parent.width - 64; height: 48
            font.family: S.Theme.font; font.pixelSize: 19
            color: S.Theme.text
            placeholderText: "Rechercher"
            placeholderTextColor: S.Theme.textSecondary
            Accessible.name: "Rechercher des applications, fichiers, réglages ou actions"
            background: null
            onTextEdited: hoshi.query(text)
            Keys.onDownPressed: root.move(1)
            Keys.onUpPressed: root.move(-1)
            Keys.onTabPressed: root.move(1)
            Keys.onBacktabPressed: root.move(-1)
            Keys.onEscapePressed: hoshi.close()
            onAccepted: hoshi.activate(root.current)
        }
        Rectangle { visible: rows.length > 0; x: 14; y: 63; width: parent.width - 28; height: 1; color: S.Theme.line }
        ListView {
            id: list
            x: 8; y: 70; width: parent.width - 16; height: parent.height - 76
            clip: true
            model: root.rows
            boundsBehavior: Flickable.StopAtBounds
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            section.property: "section"
            section.delegate: Text {
                required property string section
                width: list.width; leftPadding: 12; topPadding: 8; bottomPadding: 3
                text: section; textFormat: Text.PlainText
                font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; font.weight: Font.DemiBold
                color: S.Theme.textSecondary
            }
            delegate: C.AbstractButton {
                id: line
                required property var modelData
                required property int index
                readonly property bool chosen: index === root.current
                width: list.width; height: modelData.detail ? 48 : 40
                Accessible.name: modelData.title + (modelData.detail ? ", " + modelData.detail : "")
                focusPolicy: Qt.NoFocus
                onClicked: { root.current = index; hoshi.activate(index) }
                onHoveredChanged: if (hovered) root.current = index
                background: Rectangle {
                    radius: 11
                    color: line.chosen ? S.Theme.selection : "transparent"
                }
                contentItem: Item {
                    Image {
                        visible: !!line.modelData.icon
                        x: 8; anchors.verticalCenter: parent.verticalCenter
                        width: 28; height: 28
                        sourceSize: Qt.size(56, 56)
                        source: line.modelData.icon || ""
                        fillMode: Image.PreserveAspectFit
                        asynchronous: true
                    }
                    C.ToolButton {
                        visible: !line.modelData.icon
                        enabled: false
                        x: 6; anchors.verticalCenter: parent.verticalCenter
                        width: 32; height: 32
                        icon.source: line.modelData.glyph ? "symbols/" + line.modelData.glyph + "-symbolic.png" : ""
                        icon.width: 18; icon.height: 18
                        icon.color: line.modelData.confirm ? S.Theme.warm : S.Theme.text
                        background: null
                    }
                    Column {
                        x: 46; width: parent.width - 54; anchors.verticalCenter: parent.verticalCenter
                        Text {
                            width: parent.width; elide: Text.ElideMiddle; textFormat: Text.PlainText
                            text: line.modelData.title
                            font.family: S.Theme.font; font.pixelSize: 14
                            font.weight: line.modelData.section === "Calcul" || line.modelData.section === "Conversion" ? Font.DemiBold : Font.Normal
                            color: line.chosen ? S.Theme.selectionText : S.Theme.text
                        }
                        Text {
                            visible: !!line.modelData.detail
                            width: parent.width; elide: Text.ElideMiddle; textFormat: Text.PlainText
                            text: line.modelData.detail || ""
                            font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
                            color: line.modelData.confirm ? S.Theme.warm : S.Theme.textSecondary
                        }
                    }
                }
            }
        }
    }
    Text {
        visible: field.text.trim().length > 0 && !rows.length
        anchors.horizontalCenter: panel.horizontalCenter
        y: panel.y + panel.height + 12
        text: "Aucun résultat"
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
        color: "#e6ffffff"; style: Text.Outline; styleColor: "#40000000"  // fixe : texte posé sur le fond d'écran
    }
}
