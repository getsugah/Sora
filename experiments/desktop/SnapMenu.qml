import QtQuick
import Sora.UI as S

// Dispositions proposées au survol du bouton agrandir : moitiés, quarts, agrandie.
// Une zone survolée s'éclaire et son nom s'affiche avec le raccourci clavier équivalent.
Rectangle {
    id: root
    width: 12 * 2 + 88 * 3 + 10 * 2
    height: 12 + 56 + 6 + 22 + 8
    radius: 14; color: S.Theme.menu; border.color: S.Theme.menuBorder
    property string zone: ""
    readonly property var names: ({
        Left: "Moitié gauche · Super+←", Right: "Moitié droite · Super+→",
        TopLeft: "Quart haut gauche · Super+← puis ↑", TopRight: "Quart haut droit · Super+→ puis ↑",
        BottomLeft: "Quart bas gauche · Super+← puis ↓", BottomRight: "Quart bas droit · Super+→ puis ↓",
        Maximize: "Agrandir · Super+Page préc."
    })
    Accessible.role: Accessible.PopupMenu
    Accessible.name: "Disposer la fenêtre"
    HoverHandler {
        onHoveredChanged: if (hovered) snap.keep(); else { root.zone = ""; snap.withdraw() }
    }
    Connections { target: snap; function onChanged() { if (snap.open) { root.zone = ""; appear.restart() } } }
    NumberAnimation { id: appear; target: root; property: "opacity"; from: 0; to: 1; duration: 120; easing.type: Easing.OutCubic }

    // Zone d'une vignette : fraction (x, y, largeur, hauteur) de l'écran miniature.
    component Zone: Rectangle {
        id: cell
        required property string name
        property real fx: 0; property real fy: 0; property real fw: 1; property real fh: 1
        readonly property real gap: 3
        x: gap + fx * (parent.width - gap) ; y: gap + fy * (parent.height - gap)
        width: fw * (parent.width - gap) - gap; height: fh * (parent.height - gap) - gap
        radius: 4
        color: root.zone === name ? S.Theme.accent : S.Theme.hover
        Behavior on color { ColorAnimation { duration: 90 } }
        Accessible.role: Accessible.MenuItem
        Accessible.name: root.names[name]
        Accessible.onPressAction: snap.apply(name)
        HoverHandler { cursorShape: Qt.PointingHandCursor; onHoveredChanged: if (hovered) root.zone = cell.name }
        TapHandler { onTapped: snap.apply(cell.name) }
    }
    component Thumb: Rectangle {
        width: 88; height: 56; radius: 7
        color: "transparent"; border.color: S.Theme.line
    }
    Row {
        x: 12; y: 12; spacing: 10
        Thumb {
            Zone { name: "Left"; fw: .5 }
            Zone { name: "Right"; fx: .5; fw: .5 }
        }
        Thumb {
            Zone { name: "TopLeft"; fw: .5; fh: .5 }
            Zone { name: "TopRight"; fx: .5; fw: .5; fh: .5 }
            Zone { name: "BottomLeft"; fy: .5; fw: .5; fh: .5 }
            Zone { name: "BottomRight"; fx: .5; fy: .5; fw: .5; fh: .5 }
        }
        Thumb {
            Zone { name: "Maximize" }
        }
    }
    Text {
        x: 12; y: 12 + 56 + 6; width: parent.width - 24; height: 22
        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight; textFormat: Text.PlainText
        text: root.names[root.zone] || "Disposer la fenêtre"
        font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
        color: root.zone ? S.Theme.text : S.Theme.textSecondary
    }
}
