import QtQuick

Item {
    id: screen
    width: 2560
    height: 1440
    property int page: 0
    property int renderLayer: 0
    property bool showWorkspaceNumbers: false
    readonly property int titleHeight: 36

    component Label: Text {
        font.family: "Inter"
        font.pixelSize: 15
        font.weight: Font.Medium
        color: "#e9edf2"
        verticalAlignment: Text.AlignVCenter
    }
    component Folder: Item {
        width: 58
        height: 48
        Rectangle { width: parent.width*.44; height: parent.height*.5; radius: 5; color: "#75a9d2" }
        Rectangle { width: parent.width; height: parent.height*.8; y: parent.height*.16; radius: 6; color: "#d0e8ff" }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: parent.height*.74
            radius: 6
            gradient: Gradient {
                GradientStop { position: 0; color: "#98cfef" }
                GradientStop { position: 1; color: "#518cbe" }
            }
        }
    }
    component Frame: Rectangle {
        required property string title
        color: "#162232"
        border.color: "#485a70"
        radius: 15
        Label { x: 16; height: screen.titleHeight; text: parent.title; font.pixelSize: 14 }
        Label { anchors.right: parent.right; anchors.rightMargin: 15; height: screen.titleHeight; text: "−     □     ×"; font.pixelSize: 16 }
    }
    Item {
        visible: screen.renderLayer !== 2
        anchors.fill: parent
        Landscape { anchors.fill: parent }
        Rectangle { anchors.fill: parent; color: "#a4111c2a"; visible: screen.page === 2 }
        Item {
            width: 1600
            height: 900
            scale: 1.6
            transformOrigin: Item.TopLeft
            component Strip: Rectangle {
                y: 14
                height: 36
                radius: 12
                color: "#cc142235"
                border.color: "#3655708b"
            }
            Strip {
                x: 18
                width: screen.showWorkspaceNumbers ? 222 : 94
                Canvas {
                    x: 14; y: 8; width: 24; height: 20
                    onPaint: {
                        const c = getContext("2d")
                        c.fillStyle = "#ffdab0"
                        c.beginPath(); c.arc(12,11,8,Math.PI,2*Math.PI); c.fill()
                        c.fillStyle = "#a8c9e2"
                        c.fillRect(0,12,24,1.5); c.fillRect(5,16,14,1.5)
                    }
                }
                Label { x: 47; height: parent.height; text: "Sora"; font.weight: Font.DemiBold; font.pixelSize: 14 }
                Rectangle { visible: screen.showWorkspaceNumbers; x: 96; y: 9; width: 1; height: 18; color: "#516378" }
                Row {
                    visible: screen.showWorkspaceNumbers
                    x: 105
                    spacing: 2
                    Repeater {
                        model: 3
                        Item {
                            width: 35; height: 36
                            Label {
                                anchors.centerIn: parent
                                text: "0" + (index + 1)
                                color: index ? "#a4b7ca" : "#f2f6fa"
                                font.pixelSize: 13
                            }
                            Rectangle {
                                visible: index === 0
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: 29; width: 16; height: 2; radius: 1; color: "#a8c9e2"
                            }
                        }
                    }
                }
            }
            Strip {
                anchors.right: parent.right
                anchors.rightMargin: 18
                width: 252
                Row {
                    anchors.centerIn: parent
                    height: parent.height
                    spacing: 14
                    Label { height: parent.height; text: "Lun. 14 déc."; font.pixelSize: 13; color: "#b9cbda" }
                    Label { height: parent.height; text: "19:42"; font.pixelSize: 14; font.weight: Font.DemiBold }
                    Rectangle { y: 9; width: 1; height: 18; color: "#516378" }
                    Canvas {
                        width: 76; height: 36
                        onPaint: {
                            const c=getContext("2d")
                            c.strokeStyle="#e9edf2"
                            c.lineWidth=1.6
                            for(let i=0;i<3;i++){
                                c.beginPath(); c.arc(10,24,3+4*i,3.92,5.5); c.stroke()
                            }
                            c.beginPath(); c.moveTo(32,16); c.lineTo(35,16); c.lineTo(40,12); c.lineTo(40,24)
                            c.lineTo(35,20); c.lineTo(32,20); c.closePath(); c.stroke()
                            c.beginPath(); c.arc(39,18,7,-.8,.8); c.stroke()
                            c.strokeRect(59,13,14,10)
                            c.fillStyle="#e9edf2"; c.fillRect(61,15,9,6); c.fillRect(74,16,2,4)
                        }
                    }
    
                }
            }
            Row {
                visible: screen.page === 2
                anchors.horizontalCenter: parent.horizontalCenter
                y: 66
                spacing: 14
                Repeater {
                    model: 3
                    Rectangle {
                        width: 126; height: 74; radius: 10
                        color: index ? "#26394f" : "#425e7a"
                        border.color: index ? "#50647a" : "#bcddf9"
                        border.width: index ? 1 : 2
                        Label { anchors.centerIn: parent; text: "Bureau " + (index+1); font.pixelSize: 13 }
                    }
                }
            }
            Frame {
                visible: screen.page !== 0
                x: screen.page === 1 ? 204 : 86
                y: screen.page === 1 ? 142 : 218
                width: 770; height: 492
                scale: screen.page === 1 ? 1 : .89
                transformOrigin: Item.TopLeft
                title: "Hako"
                Rectangle {
                    x: 186; y: screen.titleHeight; width: parent.width-187; height: parent.height-y-1
                    color: "#202e40"; radius: 12
                    Label { x: 26; y: 24; text: "‹      ›          Dossier personnel"; font.pixelSize: 17 }
                    Grid {
                        x: 26; y: 98; columns: 4; spacing: 14
                        Repeater {
                            model: ["Bureau","Documents","Images","Musique","Projets","Téléchargements","Vidéos","Public"]
                            Item {
                                width: 122; height: 128
                                Folder { anchors.horizontalCenter: parent.horizontalCenter }
                                Label { y: 62; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: modelData; font.pixelSize: 13 }
                            }
                        }
                    }
                    Label { x: 26; y: parent.height-36; text: "8 dossiers"; color: "#a8bbce"; font.pixelSize: 13 }
                }
                Column {
                    x: 12; y: screen.titleHeight + 23; spacing: 5
                    Repeater {
                        model: ["Accueil","Récents","Documents","Images","Musique","Téléchargements","Corbeille"]
                        Rectangle {
                            width: 162; height: 37; radius: 8; color: index ? "transparent" : "#304b64"
                            Label { x: 15; height: parent.height; text: modelData; font.pixelSize: 14 }
                        }
                    }
                }
            }
            Frame {
                visible: screen.page !== 0
                x: screen.page === 1 ? 786 : 823
                y: screen.page === 1 ? 326 : 222
                width: 692; height: 440
                title: "Kagami    /    Aube.png"
                Landscape { x: 2; y: screen.titleHeight; width: parent.width-4; height: parent.height-y-3; dawn: true }
            }
            Row {
                visible: screen.page === 2
                anchors.horizontalCenter: parent.horizontalCenter
                y: 728; spacing: 8
                Repeater {
                    model: ["Flottant","Deux colonnes","Principale à gauche"]
                    Rectangle {
                        width: 178; height: 42; radius: 12; color: index ? "#213247" : "#a8c9e2"
                        Label { anchors.centerIn: parent; text: modelData; color: index ? "#e9edf2" : "#151d28"; font.pixelSize: 14 }
                    }
                }
            }
        }
    }
    Item {
        visible: screen.renderLayer !== 1
        width: 1600
        height: 900
        scale: 1.6
        transformOrigin: Item.TopLeft
        Rectangle {
            width: 454; height: 76; radius: 23
            anchors.horizontalCenter: parent.horizontalCenter
            y: 804
            color: "#e6152131"
            border.color: "#566879"
            Row {
                anchors.centerIn: parent
                spacing: 15
                Repeater {
                    model: ["#34485d","#254666","#865854","#526b81","#3a787c","#283648","#57677c"]
                    Rectangle {
                        width: 46; height: 46; radius: 13; color: modelData
                        Folder { visible: index === 1; anchors.centerIn: parent; width: 34; height: 28 }
                        Label {
                            anchors.centerIn: parent
                            text: ["⠿","","◒","✎","♫","›_","⚙"][index]
                            font.pixelSize: 26
                            font.family: "DejaVu Sans"
                        }
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 51; width: 5; height: 5; radius: 3
                            visible: screen.page > 0 && (index === 1 || index === 2)
                            color: "#a8c9e2"
                        }
                    }
                }
            }
        }
    }
}
