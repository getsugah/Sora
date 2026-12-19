import QtQuick
import Sora.UI as S
import Sora.Controls as C

Column {
    spacing: 9
    S.Card {
        width: parent.width
        S.SettingRow {
            first: true; label: "Ouvrir les fichiers et dossiers"
            C.ComboBox {
                width: 155; model: ["Simple clic", "Double clic"]
                Accessible.name: "Ouverture dans Hako"
                currentIndex: centerApi.singleClick ? 0 : 1
                onActivated: index => centerApi.clickMode(index === 0)
            }
        }
    }
    S.Caption { text: "Sélection multiple avec Ctrl ou Maj + clic." }
}
