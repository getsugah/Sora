import QtQuick
import QtQuick.Controls.Basic as C
import Sora.UI as S

// Calendrier du centre de contrôle (clic sur la date de l'îlot) : mois en cours, semaines ISO,
// lundi en premier, jours fériés français. Molette ou flèches pour changer de mois,
// Origine pour revenir à aujourd'hui, clic sur un jour pour le sélectionner.
Column {
    id: cal
    width: parent ? parent.width : 336
    spacing: 10
    property date today: new Date()
    property int year: today.getFullYear()
    property int month: today.getMonth()
    property date selected: today
    readonly property var locale: Qt.locale("fr_FR")

    function reset() {
        today = new Date()
        year = today.getFullYear(); month = today.getMonth(); selected = today
    }
    function shift(delta) {
        const d = new Date(year, month + delta, 1)
        year = d.getFullYear(); month = d.getMonth()
    }
    function same(a, b) {
        return a.getFullYear() === b.getFullYear() && a.getMonth() === b.getMonth() && a.getDate() === b.getDate()
    }
    function key(d) { return d.getFullYear() + "-" + (d.getMonth() + 1) + "-" + d.getDate() }
    // Jours fériés en France (métropole) : fixes et mobiles (Pâques, algorithme de Butcher).
    function holidays(y) {
        const a = y % 19, b = Math.floor(y / 100), c = y % 100, d = Math.floor(b / 4), e = b % 4
        const f = Math.floor((b + 8) / 25), g = Math.floor((b - f + 1) / 3)
        const h = (19 * a + b - d - g + 15) % 30, i = Math.floor(c / 4), k = c % 4
        const l = (32 + 2 * e + 2 * i - h - k) % 7, m = Math.floor((a + 11 * h + 22 * l) / 451)
        const easter = new Date(y, Math.floor((h + l - 7 * m + 114) / 31) - 1, ((h + l - 7 * m + 114) % 31) + 1)
        const after = n => new Date(y, easter.getMonth(), easter.getDate() + n)
        const out = {}
        const add = (d, name) => out[key(d)] = name
        add(new Date(y, 0, 1), "Jour de l'an")
        add(after(1), "Lundi de Pâques")
        add(new Date(y, 4, 1), "Fête du Travail")
        add(new Date(y, 4, 8), "Victoire 1945")
        add(after(39), "Ascension")
        add(after(50), "Lundi de Pentecôte")
        add(new Date(y, 6, 14), "Fête nationale")
        add(new Date(y, 7, 15), "Assomption")
        add(new Date(y, 10, 1), "Toussaint")
        add(new Date(y, 10, 11), "Armistice 1918")
        add(new Date(y, 11, 25), "Noël")
        return out
    }
    readonly property var feast: Object.assign({}, holidays(year - 1), holidays(year), holidays(year + 1))
    // Semaine ISO 8601 du jour donné.
    function week(d) {
        const t = new Date(d.getFullYear(), d.getMonth(), d.getDate() + 3 - (d.getDay() + 6) % 7)
        const first = new Date(t.getFullYear(), 0, 4)
        return 1 + Math.round(((t - first) / 86400000 - 3 + (first.getDay() + 6) % 7) / 7)
    }
    // 6 semaines × 7 jours, à partir du lundi qui précède le 1er du mois.
    readonly property var days: {
        const first = new Date(year, month, 1)
        const start = new Date(year, month, 1 - (first.getDay() + 6) % 7)
        const out = []
        for (let n = 0; n < 42; ++n) out.push(new Date(start.getFullYear(), start.getMonth(), start.getDate() + n))
        return out
    }
    function capital(s) { return s.charAt(0).toUpperCase() + s.slice(1) }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_PageUp || event.key === Qt.Key_Left) { shift(-1); event.accepted = true }
        else if (event.key === Qt.Key_PageDown || event.key === Qt.Key_Right) { shift(1); event.accepted = true }
        else if (event.key === Qt.Key_Home) { reset(); event.accepted = true }
    }

    // Jour sélectionné, en toutes lettres, et sa fête éventuelle.
    Column {
        width: parent.width
        Text {
            width: parent.width; leftPadding: 4
            text: cal.capital(cal.locale.toString(cal.selected, "dddd"))
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody; color: S.Theme.textSecondary
        }
        Text {
            width: parent.width; leftPadding: 4
            text: cal.locale.toString(cal.selected, "d MMMM yyyy")
            font.family: S.Theme.font; font.pixelSize: 22; font.weight: Font.DemiBold; color: S.Theme.text
        }
        Text {
            width: parent.width; leftPadding: 4; topPadding: 2
            height: 18   // toujours réservée : la grille ne bouge pas quand un jour férié est choisi
            text: cal.feast[cal.key(cal.selected)] || ""
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; color: S.Theme.warm
        }
    }

    // Mois affiché et navigation.
    Item {
        width: parent.width; height: 34
        component Arrow: C.ToolButton {
            id: arrow
            property string glyph
            width: 34; height: 34
            icon.source: glyph ? "symbols/" + glyph + "-symbolic.png" : ""
            icon.width: 16; icon.height: 16; icon.color: S.Theme.text
            background: Rectangle { radius: 10; color: arrow.hovered || arrow.visualFocus ? S.Theme.hover : "transparent" }
        }
        Text {
            x: 4; anchors.verticalCenter: parent.verticalCenter
            text: cal.capital(cal.locale.standaloneMonthName(cal.month)) + " " + cal.year
            font.family: S.Theme.font; font.pixelSize: S.Theme.fontTitle; font.weight: Font.DemiBold; color: S.Theme.text
        }
        Row {
            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; spacing: 2
            C.ToolButton {
                id: todayKey
                visible: cal.year !== cal.today.getFullYear() || cal.month !== cal.today.getMonth()
                height: 34; text: "Aujourd'hui"
                font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall
                palette.buttonText: S.Theme.text
                background: Rectangle { radius: 10; color: todayKey.hovered || todayKey.visualFocus ? S.Theme.hover : S.Theme.control }
                onClicked: cal.reset()
            }
            Arrow { glyph: "pan-start"; Accessible.name: "Mois précédent"; onClicked: cal.shift(-1) }
            Arrow { glyph: "pan-end"; Accessible.name: "Mois suivant"; onClicked: cal.shift(1) }
        }
    }

    // Grille : numéro de semaine, puis lundi → dimanche.
    Grid {
        id: grid
        columns: 8
        readonly property real cell: Math.floor(cal.width / 8)
        x: Math.round((cal.width - cell * 8) / 2)
        WheelHandler { onWheel: event => cal.shift(event.angleDelta.y > 0 ? -1 : 1) }
        Item { width: grid.cell; height: 26 }
        Repeater {
            model: ["L", "M", "M", "J", "V", "S", "D"]
            Text {
                required property string modelData
                width: grid.cell; height: 26
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                text: modelData
                font.family: S.Theme.font; font.pixelSize: S.Theme.fontSmall; font.weight: Font.DemiBold
                color: S.Theme.textSecondary
            }
        }
        Repeater {
            model: 48
            Item {
                id: cell
                required property int index
                readonly property bool weekCell: index % 8 === 0
                readonly property date day: cal.days[Math.floor(index / 8) * 7 + Math.max(0, index % 8 - 1)]
                readonly property bool inside: day.getMonth() === cal.month
                readonly property bool isToday: cal.same(day, cal.today)
                readonly property bool isSelected: cal.same(day, cal.selected)
                readonly property string holiday: cal.feast[cal.key(day)] || ""
                width: grid.cell; height: grid.cell - 6
                Accessible.role: weekCell ? Accessible.StaticText : Accessible.Button
                Accessible.name: weekCell ? "Semaine " + cal.week(day) : cal.locale.toString(day, "dddd d MMMM") + (holiday ? ", " + holiday : "")
                Text {
                    visible: cell.weekCell
                    anchors.centerIn: parent
                    text: cal.week(cell.day)
                    font.family: S.Theme.font; font.pixelSize: 11; color: S.Theme.textDisabled
                }
                Rectangle {
                    visible: !cell.weekCell
                    anchors.centerIn: parent
                    width: Math.min(parent.width, parent.height) - 2; height: width; radius: width / 2
                    color: cell.isToday ? S.Theme.accent : cell.isSelected ? S.Theme.selection
                         : tap.hovered ? S.Theme.hover : "transparent"
                }
                Text {
                    visible: !cell.weekCell
                    anchors.centerIn: parent
                    text: cell.day.getDate()
                    font.family: S.Theme.font; font.pixelSize: S.Theme.fontBody
                    font.weight: cell.isToday ? Font.DemiBold : Font.Normal
                    color: cell.isToday ? S.Theme.accentText : !cell.inside ? S.Theme.textDisabled
                         : cell.day.getDay() === 0 ? S.Theme.textSecondary : S.Theme.text
                }
                Rectangle {
                    visible: !cell.weekCell && !!cell.holiday
                    anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom
                    anchors.bottomMargin: 3
                    width: 4; height: 4; radius: 2; color: S.Theme.warm
                }
                HoverHandler { id: tap; enabled: !cell.weekCell; cursorShape: Qt.PointingHandCursor }
                TapHandler {
                    enabled: !cell.weekCell
                    onTapped: {
                        // Copie : changer d'année recalcule la grille, et cell.day avec elle.
                        const day = new Date(cell.day)
                        cal.selected = day
                        if (day.getMonth() !== cal.month || day.getFullYear() !== cal.year) {
                            cal.month = day.getMonth(); cal.year = day.getFullYear()
                        }
                    }
                }
            }
        }
    }
}
