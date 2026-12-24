import QtQuick
import Sora.Controls as C
import Sora.UI as S

// Menu des applications. La surface couvre l'écran et reste transparente : un clic hors du
// contenu le ferme. Trois styles, au choix dans Musubi (Bureau › Dock) :
// 0 plein écran (grandes icônes sur fond assombri), 1 panneau (récentes et rubriques),
// 2 compact (épinglées puis liste).
Item {
    id: root
    readonly property int style: desktop.launcherStyle
    readonly property bool full: style === 0
    // Rubrique choisie ("" : toutes). Masquée pendant une recherche.
    property string group: ""
    readonly property bool searching: field.text.trim().length > 0
    readonly property var groups: {
        const order = ["Internet", "Multimédia", "Bureautique", "Jeux", "Système"]
        return order.filter(g => apps.results.some(a => a.group === g))
    }
    readonly property var shown: searching || !group ? apps.results : apps.results.filter(a => a.group === group)
    readonly property bool showRecent: style === 1 && !searching && !group && apps.recent.length > 0
    // Ouverture : fondu et léger zoom.
    property real reveal: 0
    NumberAnimation { id: opening; target: root; property: "reveal"; from: 0; to: 1; duration: 180; easing.type: Easing.OutCubic }

    component Label: Text {
        textFormat: Text.PlainText
        font.family: "Inter"; font.pixelSize: 14; color: S.Theme.text
    }
    // Infobulle aux couleurs Sora.
    component Tip: C.ToolTip {
        id: tip
        delay: 450
        padding: 0; leftPadding: 10; rightPadding: 10; topPadding: 6; bottomPadding: 6
        contentItem: Text { text: tip.text; font.family: "Inter"; font.pixelSize: 12; color: S.Theme.text }
        background: Rectangle { color: S.Theme.menu; radius: 8; border.color: S.Theme.menuBorder }
    }
    // Épingle : grise au survol, bleue quand l'application est déjà dans le dock.
    component Pin: C.AbstractButton {
        id: pin
        property var app
        readonly property bool pinned: apps.pinned.some(a => a.id === pin.app.id)
        width: 26; height: 26
        Accessible.name: (pinned ? "Retirer du dock " : "Épingler au dock ") + app.name
        background: Rectangle {
            radius: 13
            color: pin.hovered ? S.Theme.cardHover : S.Theme.menu
            border.color: pin.visualFocus ? S.Theme.accent : S.Theme.menuBorder
        }
        contentItem: Item {
            S.Glyph { anchors.centerIn: parent; width: 14; height: 14; kind: "pin"; ink: pin.pinned ? S.Theme.accent : S.Theme.text }
        }
        Tip { visible: pin.hovered; text: pin.pinned ? "Retirer du dock" : "Épingler au dock" }
        onClicked: apps.pin(app.id)
    }

    Shortcut { sequence: "Escape"; enabled: apps.opened; onActivated: apps.close() }
    Connections {
        target: apps
        function onOpenedChanged() {
            if (!apps.opened) return
            field.text = ""
            root.group = ""
            grid.positionViewAtBeginning()
            list.positionViewAtBeginning()
            field.forceActiveFocus()
            opening.restart()
        }
        function onResultsChanged() {
            if (field.text !== apps.query) field.text = apps.query
            grid.positionViewAtBeginning()
            list.positionViewAtBeginning()
        }
    }

    // Fond : assombri en plein écran, transparent sinon. Un clic ferme le menu.
    Rectangle {
        anchors.fill: parent
        opacity: root.reveal
        color: !root.full ? "transparent" : S.Theme.dark ? "#e6111419" : "#ebeef1f6"  // fixe : voile plein écran, plus couvrant que scrim
        TapHandler {
            onTapped: (point) => {
                const at = frame.mapFromItem(root, point.position.x, point.position.y)
                if (root.full || !frame.contains(at)) apps.close()
            }
        }
    }

    Rectangle {
        id: frame
        // Panneau et compact : posés au-dessus du dock, centrés.
        readonly property int wide: root.style === 2 ? 420 : 760
        width: root.full ? root.width : Math.min(wide, root.width - 30)
        height: root.full ? root.height : Math.min(root.style === 2 ? 580 : 560, root.height - 140)
        x: (root.width - width) / 2
        y: root.full ? 0 : root.height - height - 100
        radius: 22
        color: root.full ? "transparent" : S.Theme.window
        border.color: root.full ? "transparent" : S.Theme.menuBorder
        opacity: root.reveal
        scale: root.full ? 1.04 - .04 * root.reveal : .97 + .03 * root.reveal
        transformOrigin: root.full ? Item.Center : Item.Bottom

        C.TextField {
            id: field
            width: root.full ? Math.min(480, parent.width - 60) : parent.width - 44
            x: (parent.width - width) / 2
            y: root.full ? Math.max(70, parent.height * .1) : 22
            height: 42
            leftPadding: 42; font.pixelSize: 15; color: S.Theme.text
            placeholderText: "Rechercher une application"
            placeholderTextColor: S.Theme.textSecondary
            Accessible.name: "Rechercher une application"
            background: Rectangle {
                radius: root.full ? 21 : 12; color: S.Theme.field
                border.color: field.activeFocus ? S.Theme.accent : S.Theme.border
                S.Glyph { x: 15; anchors.verticalCenter: parent.verticalCenter; width: 16; height: 16; kind: "search" }
            }
            onTextChanged: apps.search(text)
            onAccepted: {
                const first = root.style === 2 ? list.model[0] : grid.model[0]
                if (first) apps.start(first.id)
            }
            Keys.onDownPressed: (root.style === 2 ? list : grid).forceActiveFocus()
        }

        // Rubriques : visibles et cliquables, pas seulement au clavier.
        Row {
            id: chips
            visible: root.style !== 2 && !root.searching && root.groups.length > 1
            x: root.full ? (parent.width - width) / 2 : 22
            y: field.y + field.height + (root.full ? 16 : 14)
            spacing: 6
            Repeater {
                model: [""].concat(root.groups)
                C.AbstractButton {
                    id: chip
                    required property string modelData
                    readonly property bool on: root.group === modelData
                    height: 30; width: chipLabel.implicitWidth + 26
                    Accessible.name: modelData || "Toutes"
                    background: Rectangle {
                        radius: 15
                        color: chip.on ? S.Theme.accent : chip.hovered ? S.Theme.hover : S.Theme.control
                        border.color: chip.visualFocus ? S.Theme.accent : "transparent"
                    }
                    contentItem: Label {
                        id: chipLabel
                        text: chip.modelData || "Toutes"; font.pixelSize: 13
                        font.weight: chip.on ? Font.DemiBold : Font.Normal
                        color: chip.on ? S.Theme.accentText : S.Theme.text
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: { root.group = modelData; grid.positionViewAtBeginning() }
                }
            }
        }

        // Panneau : dernières applications ouvertes.
        Item {
            id: recentRow
            visible: root.showRecent
            x: 16; y: chips.y + (chips.visible ? chips.height : 0) + 14
            width: parent.width - 32; height: visible ? 112 : 0
            Label { x: 10; text: "Récentes"; color: S.Theme.textSecondary; font.pixelSize: 12; font.weight: Font.DemiBold }
            Row {
                y: 20
                Repeater {
                    model: root.showRecent ? apps.recent.slice(0, 6) : []
                    C.AbstractButton {
                        id: recentTile
                        required property var modelData
                        width: recentRow.width / 6; height: 84
                        Accessible.name: "Ouvrir " + modelData.name
                        background: Rectangle { radius: 14; color: recentTile.hovered ? S.Theme.hover : "transparent"
                                                border.color: recentTile.visualFocus ? S.Theme.accent : "transparent" }
                        contentItem: Item {
                            Image {
                                anchors.horizontalCenter: parent.horizontalCenter; y: 8
                                width: 40; height: 40; sourceSize: Qt.size(64, 64)
                                source: recentTile.modelData.icon; fillMode: Image.PreserveAspectFit
                            }
                            Label {
                                x: 4; y: 56; width: parent.width - 8; text: recentTile.modelData.name
                                elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 13
                            }
                        }
                        onClicked: apps.start(modelData.id)
                    }
                }
            }
            Rectangle { x: 6; y: parent.height - 1; width: parent.width - 12; height: 1; color: S.Theme.line }
        }

        Label {
            visible: !root.full && root.style !== 2 && !root.searching
            x: 26; y: recentRow.y + recentRow.height + (recentRow.visible ? 12 : 0)
            text: root.group || "Toutes les applications"
            color: S.Theme.textSecondary; font.pixelSize: 12; font.weight: Font.DemiBold
        }

        // Plein écran et panneau : grille d'icônes sans cadre, nom puis rôle.
        GridView {
            id: grid
            visible: root.style !== 2
            readonly property int iconSize: root.full ? 64 : 44
            readonly property int cell: root.full ? 150 : Math.floor(width / 6)
            readonly property int columns: Math.max(1, Math.floor((root.full ? Math.min(parent.width - 80, 1100) : parent.width - 32) / cell))
            width: root.full ? columns * cell : parent.width - 32
            x: (parent.width - width) / 2
            y: root.full ? chips.y + chips.height + 36
                         : recentRow.y + recentRow.height + (root.searching ? 0 : recentRow.visible ? 36 : 24)
            height: parent.height - y - (root.full ? 110 : 16)
            cellWidth: root.full ? cell : width / columns
            cellHeight: iconSize + 70
            clip: true
            model: visible ? root.shown : []
            boundsBehavior: Flickable.StopAtBounds
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            Keys.onReturnPressed: if (currentItem) apps.start(currentItem.modelData.id)
            Keys.onSpacePressed: if (currentItem) apps.pin(currentItem.modelData.id)
            Keys.onUpPressed: (event) => { if (currentIndex < columns) field.forceActiveFocus(); else event.accepted = false }
            // Un clic dans le vide de la grille ferme aussi le menu plein écran.
            TapHandler { enabled: root.full; onTapped: (point) => { if (!grid.itemAt(point.position.x + grid.contentX, point.position.y + grid.contentY)) apps.close() } }
            delegate: Item {
                id: tile
                required property var modelData
                required property int index
                width: grid.cellWidth; height: grid.cellHeight
                readonly property bool focused: grid.activeFocus && GridView.isCurrentItem
                HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                C.AbstractButton {
                    id: open
                    anchors.fill: parent; anchors.margins: 4
                    Accessible.name: "Ouvrir " + tile.modelData.name
                    background: Rectangle {
                        radius: 16
                        color: open.pressed ? S.Theme.selection : over.hovered ? S.Theme.hover : "transparent"
                        border.width: 2; border.color: tile.focused || open.visualFocus ? S.Theme.accent : "transparent"
                    }
                    contentItem: Item {
                        Image {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: root.full ? 12 : 8
                            width: grid.iconSize; height: width
                            sourceSize: Qt.size(128, 128); source: tile.modelData.icon
                            fillMode: Image.PreserveAspectFit
                            scale: over.hovered ? 1.06 : 1
                            Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                        }
                        Label {
                            x: 4; width: parent.width - 8
                            y: grid.iconSize + (root.full ? 20 : 14)
                            text: tile.modelData.name; elide: Text.ElideRight
                            horizontalAlignment: Text.AlignHCenter; font.pixelSize: root.full ? 14 : 13
                        }
                        Label {
                            x: 4; width: parent.width - 8
                            y: grid.iconSize + (root.full ? 39 : 32)
                            text: tile.modelData.role || ""; elide: Text.ElideRight
                            horizontalAlignment: Text.AlignHCenter
                            font.pixelSize: 11; color: S.Theme.textSecondary
                        }
                    }
                    onClicked: apps.start(tile.modelData.id)
                }
                Pin {
                    app: tile.modelData
                    x: parent.width - width - 10; y: 10
                    visible: over.hovered || tile.focused || pinned
                    opacity: over.hovered || tile.focused ? 1 : .85
                }
            }
        }

        // Compact : épinglées en haut, puis toutes les applications en liste.
        Item {
            id: pinnedRow
            visible: root.style === 2 && !root.searching && apps.pinned.length > 0
            x: 12; y: field.y + field.height + 12
            width: parent.width - 24; height: visible ? 108 : 0
            Label { x: 10; text: "Épinglées"; color: S.Theme.textSecondary; font.pixelSize: 12; font.weight: Font.DemiBold }
            Row {
                y: 20
                Repeater {
                    model: pinnedRow.visible ? apps.pinned.slice(0, 5) : []
                    C.AbstractButton {
                        id: pinTile
                        required property var modelData
                        width: pinnedRow.width / 5; height: 76
                        Accessible.name: "Ouvrir " + modelData.name
                        background: Rectangle { radius: 12; color: pinTile.hovered ? S.Theme.hover : "transparent"
                                                border.color: pinTile.visualFocus ? S.Theme.accent : "transparent" }
                        contentItem: Item {
                            Image {
                                anchors.horizontalCenter: parent.horizontalCenter; y: 6
                                width: 36; height: 36; sourceSize: Qt.size(64, 64)
                                source: pinTile.modelData.icon; fillMode: Image.PreserveAspectFit
                            }
                            Label {
                                x: 3; y: 50; width: parent.width - 6; text: pinTile.modelData.name
                                elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 12
                            }
                        }
                        onClicked: apps.start(modelData.id)
                    }
                }
            }
            Rectangle { x: 6; y: parent.height - 1; width: parent.width - 12; height: 1; color: S.Theme.line }
        }
        Label {
            id: listTitle
            visible: root.style === 2 && !root.searching
            x: 22; y: pinnedRow.y + pinnedRow.height + (pinnedRow.visible ? 12 : 0)
            text: "Toutes les applications"
            color: S.Theme.textSecondary; font.pixelSize: 12; font.weight: Font.DemiBold
        }
        ListView {
            id: list
            visible: root.style === 2
            x: 10; width: parent.width - 20
            y: root.searching ? field.y + field.height + 12 : listTitle.y + 22
            height: parent.height - y - 12
            clip: true
            model: visible ? root.shown : []
            boundsBehavior: Flickable.StopAtBounds
            C.ScrollBar.vertical: C.ScrollBar { policy: C.ScrollBar.AsNeeded }
            Keys.onReturnPressed: if (currentItem) apps.start(currentItem.modelData.id)
            Keys.onSpacePressed: if (currentItem) apps.pin(currentItem.modelData.id)
            Keys.onUpPressed: (event) => { if (currentIndex === 0) field.forceActiveFocus(); else event.accepted = false }
            delegate: Item {
                id: row
                required property var modelData
                required property int index
                width: list.width; height: 46
                readonly property bool focused: list.activeFocus && ListView.isCurrentItem
                HoverHandler { id: rowOver; cursorShape: Qt.PointingHandCursor }
                C.AbstractButton {
                    id: rowOpen
                    anchors.fill: parent
                    Accessible.name: "Ouvrir " + row.modelData.name
                    background: Rectangle {
                        radius: 10
                        color: rowOpen.pressed ? S.Theme.selection : rowOver.hovered ? S.Theme.hover : "transparent"
                        border.width: 2; border.color: row.focused || rowOpen.visualFocus ? S.Theme.accent : "transparent"
                    }
                    contentItem: Item {
                        Image {
                            x: 10; anchors.verticalCenter: parent.verticalCenter
                            width: 30; height: 30; sourceSize: Qt.size(64, 64)
                            source: row.modelData.icon; fillMode: Image.PreserveAspectFit
                        }
                        Label {
                            x: 52; y: row.modelData.role ? 5 : 13; width: parent.width - 100
                            text: row.modelData.name; elide: Text.ElideRight
                        }
                        Label {
                            x: 52; y: 24; width: parent.width - 100; visible: !!row.modelData.role
                            text: row.modelData.role || ""; elide: Text.ElideRight
                            font.pixelSize: 11; color: S.Theme.textSecondary
                        }
                    }
                    onClicked: apps.start(row.modelData.id)
                }
                Pin {
                    app: row.modelData
                    anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
                    visible: rowOver.hovered || row.focused || pinned
                }
            }
        }

        Label {
            visible: !(root.style === 2 ? list.count : grid.count)
            anchors.centerIn: parent
            text: "Aucune application trouvée"; color: S.Theme.textSecondary
        }
        Label {
            x: (parent.width - width) / 2; y: parent.height - (root.full ? 100 : 30)
            font.pixelSize: 13
            visible: apps.error.length > 0
            color: S.Theme.danger
            text: apps.error
        }
    }
}
