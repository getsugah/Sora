import QtQuick

Rectangle {
    id: icon
    required property int kind
    property bool hot: false
    radius: width * .28
    readonly property color tint: ["#34485d","#254666","#865854","#526b81","#3a787c","#485568"][kind]
    gradient: Gradient {
        GradientStop { position: 0; color: Qt.lighter(icon.tint,icon.hot ? 1.65 : 1.25) }
        GradientStop { position: 1; color: icon.tint }
    }
    border.color: "#29ffffff"
    Canvas {
        anchors.fill: parent
        onPaint: {
            const c=getContext("2d")
            c.reset()
            c.scale(width/48,height/48)
            c.fillStyle="#ecf4ff"; c.strokeStyle="#ecf4ff"
            c.lineWidth=2.3; c.lineCap="round"; c.lineJoin="round"
            function line(x,y,a,b) {c.beginPath();c.moveTo(x,y);c.lineTo(a,b);c.stroke()}
            function dot(x,y,r){c.beginPath();c.arc(x,y,r,0,Math.PI*2);c.fill()}
            switch(icon.kind) {
            case 0:
                for(let i=0;i<9;i++) dot(14+i%3*10,14+Math.floor(i/3)*10,2.7)
                break
            case 1:
                c.fillStyle="#85bbeb";c.beginPath();c.roundedRect(7,11,15,12,3,3);c.fill()
                c.fillStyle="#d1efff";c.beginPath();c.roundedRect(7,15,34,21,3,3);c.fill()
                const blue=c.createLinearGradient(0,18,0,38)
                blue.addColorStop(0,"#a3dcff");blue.addColorStop(1,"#559dd6")
                c.fillStyle=blue;c.beginPath();c.roundedRect(7,18,34,20,3,3);c.fill();break
            case 2:
                c.fillStyle="#ffdda5";dot(29,17,5)
                c.fillStyle="#f1d4cc";c.beginPath();c.moveTo(6,34);c.lineTo(17,18);c.lineTo(26,30)
                c.lineTo(33,24);c.lineTo(42,34);c.closePath();c.fill();break
            case 3:
                c.fillStyle="#eaf4fb";c.beginPath();c.roundedRect(12,8,24,32,3,3);c.fill()
                c.strokeStyle="#537991";line(17,17,31,17);line(17,23,31,23);line(17,29,25,29);break
            case 4:
                for(let n=0;n<3;n++){
                    let y=14+10*n
                    line(11,y,37,y);dot(n===1?29:19,y,3.8)
                }
                break
            case 5:
                c.beginPath(); c.moveTo(24,11); c.lineTo(12,11); c.lineTo(12,37)
                c.lineTo(24,37); c.stroke()
                line(21,24,37,24);line(30,17,37,24);line(30,31,37,24);break
            }
        }
    }
}
