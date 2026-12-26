// Icône d'un fichier dans Hako : page au coin plié, pastille de la couleur du type avec son
// pictogramme, extension en petit sous la pastille quand l'icône est assez grande.
import QtQuick
import Sora.UI as S

Item {
    id: root
    property string kind: "file"      // voir colors / glyphs
    property string extension: ""
    readonly property var colors: ({   // fixe : couleurs des types de fichiers, communes aux deux thèmes
        video: "#b56ad6", audio: "#e98b3a", archive: "#b58a4c", disc: "#6f8296", pdf: "#d9534f",  // fixe : couleur du type de fichier
        document: "#4a86c8", sheet: "#3f9e5a", slides: "#e0663a", code: "#2f9d9a", text: "#8a96a3",  // fixe : couleur du type de fichier
        package: "#8f6fc2", app: "#5a8fd6", font: "#c2577a", image: "#4ea3a0", file: "#9aa5b1"  // fixe : couleur du type de fichier
    })
    readonly property var glyphs: ({
        video: "film", audio: "music", archive: "archive", disc: "disc", pdf: "doc", document: "doc",
        sheet: "sheet", slides: "slides", code: "code", text: "text", package: "package", app: "app",
        font: "font", image: "image", file: "doc"
    })
    readonly property color tone: colors[kind] || colors.file
    readonly property real s: width
    // Page
    Canvas {
        id: page
        anchors.fill: parent
        onPaint: {
            const c = getContext("2d"); c.reset()
            const w = width, h = height, x0 = w * .16, x1 = w * .84, y0 = h * .04, y1 = h * .96, f = w * .2, r = w * .06
            c.beginPath()
            c.moveTo(x0 + r, y0); c.lineTo(x1 - f, y0); c.lineTo(x1, y0 + f); c.lineTo(x1, y1 - r)
            c.quadraticCurveTo(x1, y1, x1 - r, y1); c.lineTo(x0 + r, y1); c.quadraticCurveTo(x0, y1, x0, y1 - r)
            c.lineTo(x0, y0 + r); c.quadraticCurveTo(x0, y0, x0 + r, y0); c.closePath()
            c.fillStyle = "#f3f6f9"; c.fill()  // fixe : papier de la page
            c.lineWidth = Math.max(1, w / 48); c.strokeStyle = "#26000000"; c.stroke()  // fixe : bord de la page
            c.beginPath(); c.moveTo(x1 - f, y0); c.lineTo(x1 - f, y0 + f - r * .4); c.quadraticCurveTo(x1 - f, y0 + f, x1 - f + r * .4, y0 + f); c.lineTo(x1, y0 + f); c.closePath()
            c.fillStyle = "#d5dde6"; c.fill()  // fixe : coin plié
        }
        onWidthChanged: requestPaint()
    }
    // Pastille du type
    Rectangle {
        id: badge
        width: root.s * (label.visible ? .44 : .5); height: width; radius: width * .26
        x: (root.width - width) / 2; y: root.height * (label.visible ? .27 : .32)
        color: root.tone
        S.Glyph { anchors.centerIn: parent; width: parent.width * .62; height: width; kind: root.glyphs[root.kind] || "doc"; ink: "#ffffff" }  // fixe : pictogramme blanc sur la pastille
    }
    Text {
        id: label
        visible: root.s >= 40 && root.extension !== ""
        anchors.horizontalCenter: parent.horizontalCenter
        y: badge.y + badge.height + root.s * .05
        text: root.extension.toUpperCase().slice(0, 4)
        font.family: "Inter"; font.weight: Font.Bold; font.pixelSize: Math.max(7, Math.round(root.s * .13))
        color: Qt.darker(root.tone, 1.35)
    }
}
