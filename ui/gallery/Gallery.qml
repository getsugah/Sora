// Galerie de Sora UI : chaque composant, sombre puis clair.
import QtQuick
import Sora.UI

Rectangle {
    width: 760; height: 420
    color: Theme.dark ? "#14181e" : "#cfd6e2"
    Rectangle {
        x: 20; y: 20; width: 720; height: 380; radius: Theme.radiusWindow; clip: true
        color: Theme.window; border.color: Theme.border
        Rectangle { x: 1; y: 1; width: 200; height: parent.height - 2; radius: Theme.radiusWindow - 1; color: Theme.sidebar
            Rectangle { anchors.right: parent.right; width: 12; height: parent.height; color: Theme.sidebar }
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.sideEdge } }
        Column {
            x: 10; y: 46; width: 181; spacing: 1
            SidebarHeading { text: "Favoris" }
            SidebarItem { icon: "home"; label: "Accueil"; selected: true }
            SidebarItem { icon: "doc"; label: "Documents" }
            SidebarItem { icon: "network"; label: "Indisponible"; dim: true }
            SidebarHeading { text: "Réglages" }
            SidebarItem { icon: "dock"; label: "Bureau et dock"; tint: Theme.tints.dock; selected: true }
            SidebarItem { icon: "sound"; label: "Son"; tint: Theme.tints.sound }
            SidebarItem { icon: "screen"; label: "Inactive"; tint: Theme.tints.screen; selected: true; muted: true }
        }
        Row {
            x: 216; y: 11; spacing: 4
            IconButton { objectName: "back"; icon: "back"; name: "Précédent"; property int hits: 0; onClicked: hits++ }
            IconButton { icon: "fwd"; name: "Suivant"; enabled: false }
            Label { height: 30; leftPadding: 8; text: "Sora UI"; font.pixelSize: Theme.fontTitle; font.weight: Font.DemiBold }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 14; y: 15; spacing: 14
            IconButton { icon: "search"; name: "Rechercher"; y: -4 }
            WindowButtons { }
            WindowButtons { active: false }
        }
        Card {
            x: 224; y: 70; width: 472
            SettingRow { first: true; label: "Taille des icônes"
                Segmented { objectName: "size"; options: ["Petite", "Normale", "Grande"]; currentIndex: 1; name: "Taille des icônes" } }
            SettingRow { label: "Masquer automatiquement"; Switch { objectName: "autohide"; name: "Masquer automatiquement" } }
            SettingRow { label: "Repères des applications ouvertes"; description: "Un point sous chaque application ouverte"
                Switch { checked: true; name: "Repères des applications ouvertes" } }
        }
        Flow {
            x: 224; y: 240; width: 472; spacing: 12
            Repeater {
                model: ["back","fwd","grid","list","search","more","min","max","close","home","folder","desktop","download","doc","image","music","video","drive","trash","network","sliders","palette","dock","screen","keyboard","wifi","sound","battery","power","terminal","bell"]
                Glyph { required property string modelData; kind: modelData; ink: Theme.text; width: 18; height: 18 }
            }
        }
    }
}
