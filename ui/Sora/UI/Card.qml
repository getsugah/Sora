// Groupe de réglages : rangées séparées par un trait fin.
import QtQuick
import Sora.UI

Rectangle {
    default property alias rows: column.data
    implicitHeight: column.implicitHeight
    radius: Theme.radiusCard
    color: Theme.card; border.color: Theme.line
    Column { id: column; width: parent.width }
}
