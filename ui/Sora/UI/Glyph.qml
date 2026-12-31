// Pictogramme symbolique dessiné au trait, sur une grille de 16 unités.
// Provisoire, en attendant un jeu d'icônes Sora complet.
import QtQuick
import Sora.UI

Canvas {
    property string kind
    property color ink: Theme.textSecondary
    implicitWidth: 16; implicitHeight: 16
    onInkChanged: requestPaint()
    onKindChanged: requestPaint()
    onWidthChanged: requestPaint()
    onPaint: {
        const c = getContext("2d")
        c.reset()
        c.scale(width/16, height/16)
        c.strokeStyle = ink; c.fillStyle = ink
        c.lineWidth = 1.4; c.lineCap = "round"; c.lineJoin = "round"
        const L = (pts) => { c.beginPath(); c.moveTo(pts[0], pts[1]); for (let i = 2; i < pts.length; i += 2) c.lineTo(pts[i], pts[i+1]); c.stroke() }
        const R = (x, y, w, h, r) => { c.beginPath(); c.roundedRect(x, y, w, h, r, r); c.stroke() }
        const O = (x, y, r, f) => { c.beginPath(); c.arc(x, y, r, 0, 2*Math.PI); f ? c.fill() : c.stroke() }
        switch (kind) {
        case "archive": R(3,2.5,10,11,1.5); L([8,2.5,8,4]); L([8,5.5,8,6.5]); R(6.8,7.5,2.4,3,0.6); break
        case "disc": O(8,8,5.5); O(8,8,1.6); break
        case "slides": R(2.5,3,11,8,1.2); L([8,11,8,13.5]); L([5.5,13.5,10.5,13.5]); L([5,8.5,7,6.5,8.5,8,11,5.5]); break
        case "sheet": R(2.5,2.5,11,11,1.2); L([2.5,6.2,13.5,6.2]); L([2.5,9.8,13.5,9.8]); L([6.2,2.5,6.2,13.5]); break
        case "code": L([5.5,4.5, 2.5,8, 5.5,11.5]); L([10.5,4.5, 13.5,8, 10.5,11.5]); L([9,3.5,7,12.5]); break
        case "text": L([3,4,13,4]); L([3,7,13,7]); L([3,10,13,10]); L([3,13,9,13]); break
        case "package": L([8,2.5, 13.5,5.2, 13.5,10.8, 8,13.5, 2.5,10.8, 2.5,5.2, 8,2.5]); L([2.5,5.2, 8,8, 13.5,5.2]); L([8,8,8,13.5]); break
        case "font": L([3,13, 6.5,3, 10,13]); L([4.3,9.5,8.7,9.5]); L([12,8,12,13]); O(12,11.2,1.8); break
        case "app": R(3,3,4.2,4.2,1); R(8.8,3,4.2,4.2,1); R(3,8.8,4.2,4.2,1); R(8.8,8.8,4.2,4.2,1); break
        case "pin": c.beginPath(); c.moveTo(6,2.5); c.lineTo(10,2.5); c.lineTo(9.6,6.8); c.lineTo(12,9.5); c.lineTo(4,9.5); c.lineTo(6.4,6.8); c.closePath(); c.stroke(); L([8,9.5,8,14]); break
        case "back": L([10,3, 5,8, 10,13]); break
        case "fwd": L([6,3, 11,8, 6,13]); break
        case "up": L([3,10.5, 8,5.5, 13,10.5]); break
        case "plus": L([8,3,8,13]); L([3,8,13,8]); break
        case "split": R(2.5,3,11,10,1.5); L([8,3,8,13]); break
        case "tab": R(2.5,5,11,8,1.5); L([2.5,5,2.5,3.5,7,3.5,7,5]); break
        case "star": L([8,2.5, 9.7,6.2, 13.5,6.6, 10.6,9.2, 11.4,13, 8,11, 4.6,13, 5.4,9.2, 2.5,6.6, 6.3,6.2, 8,2.5]); break
        case "refresh": c.beginPath(); c.arc(8,8,5,-0.4,4.4); c.stroke(); L([13.3,3,13.2,6.3,10,6.1]); break
        case "phone": R(4.5,2,7,12,1.5); L([7,12,9,12]); break
        case "grid": R(2.5,2.5,4.5,4.5,1); R(9,2.5,4.5,4.5,1); R(2.5,9,4.5,4.5,1); R(9,9,4.5,4.5,1); break
        case "list": L([3,4,13,4]); L([3,8,13,8]); L([3,12,13,12]); break
        case "search": O(7,7,4.3); L([10.3,10.3,13.5,13.5]); break
        case "more": O(4,8,1.1,true); O(8,8,1.1,true); O(12,8,1.1,true); break
        case "min": L([4.5,8,11.5,8]); break
        case "max": R(4.5,4.5,7,7,1.5); break
        case "close": L([5,5,11,11]); L([11,5,5,11]); break
        case "home": L([2.5,8, 8,3, 13.5,8]); L([4,7, 4,13.5, 12,13.5, 12,7]); break
        case "folder": c.beginPath(); c.moveTo(2,4.5); c.lineTo(6,4.5); c.lineTo(7.5,6); c.lineTo(14,6); c.lineTo(14,13); c.lineTo(2,13); c.closePath(); c.stroke(); break
        case "desktop": R(2.5,3,11,8,1.5); L([6,13.5,10,13.5]); L([8,11,8,13.5]); break
        case "download": L([8,2.5,8,10]); L([4.5,7,8,10.5,11.5,7]); L([3,13.5,13,13.5]); break
        case "doc": c.beginPath(); c.moveTo(4,2.5); c.lineTo(9.5,2.5); c.lineTo(12.5,5.5); c.lineTo(12.5,13.5); c.lineTo(4,13.5); c.closePath(); c.stroke(); L([6,8,10.5,8]); L([6,10.5,10.5,10.5]); break
        case "image": R(2.5,3.5,11,9,1.5); L([3.5,11.5, 6.5,8.5, 9,11, 10.5,9.5, 12.5,11.5]); O(10.5,6.3,1.1,true); break
        case "music": L([6,12, 6,4, 12,2.8, 12,10.5]); O(4.4,12,1.7,true); O(10.4,10.5,1.7,true); break
        case "video": R(2.5,4,8,8,1.5); L([10.5,7, 13.5,5, 13.5,11, 10.5,9]); break
        case "drive": R(2,5,12,6,1.5); O(11,8,0.9,true); break
        case "usb": R(4.5,5.5,7,8.5,1.5); L([6,5.5,6,2.5,10,2.5,10,5.5]); L([7.3,3.8,7.3,4.2]); L([8.7,3.8,8.7,4.2]); break
        case "eject": c.beginPath(); c.moveTo(8,3.5); c.lineTo(12.5,9); c.lineTo(3.5,9); c.closePath(); c.stroke(); L([3.5,12.5,12.5,12.5]); break
        case "trash": L([3,4.5,13,4.5]); L([6.5,4.5,6.5,3,9.5,3,9.5,4.5]); L([4,4.5,5,13.5,11,13.5,12,4.5]); break
        case "network": O(8,8,5.5); c.beginPath(); c.ellipse(5.5,2.5,5,11); c.stroke(); L([2.5,8,13.5,8]); break
        case "sliders": L([2.5,4,13.5,4]); L([2.5,8,13.5,8]); L([2.5,12,13.5,12]); O(10,4,1.6,true); O(5.5,8,1.6,true); O(9,12,1.6,true); break
        case "palette": O(8,8,5.5); O(6,6,1,true); O(10,6,1,true); O(5.5,9.5,1,true); break
        case "dock": R(2.5,9,11,4.5,1.5); L([5.5,11.2,6.5,11.2]); L([8,11.2,9,11.2]); L([10.5,11.2,11.5,11.2]); break
        case "screen": R(2.5,3,11,8,1.5); L([8,11,8,13.5]); L([5.5,13.5,10.5,13.5]); break
        case "keyboard": R(2,4.5,12,7.5,1.5); L([5,9.5,11,9.5]); O(5,7,0.6,true); O(8,7,0.6,true); O(11,7,0.6,true); break
        case "wifi": c.beginPath(); c.arc(8,13,9,-2.3,-0.84); c.stroke(); c.beginPath(); c.arc(8,13,5.5,-2.3,-0.84); c.stroke(); O(8,12.3,1.2,true); break
        case "sound": L([2.5,6.5,5,6.5,8.5,3.5,8.5,12.5,5,9.5,2.5,9.5]); c.closePath(); c.beginPath(); c.arc(9,8,3.5,-0.9,0.9); c.stroke(); c.beginPath(); c.arc(9,8,6,-0.9,0.9); c.stroke(); break
        case "touchpad": R(2.5,3,11,10,1.8); L([2.5,10,13.5,10]); L([8,10,8,13]); break
        case "airplane": L([8,2, 9,3.5, 9,6.5, 14,9.5, 14,10.5, 9,9, 9,12, 10.8,13.5, 10.8,14.2, 8,13.4, 5.2,14.2, 5.2,13.5, 7,12, 7,9, 2,10.5, 2,9.5, 7,6.5, 7,3.5, 8,2]); break
        case "brightness": O(8,8,2.8); for (let i = 0; i < 8; ++i) { const a = i * Math.PI / 4; L([8 + 4.6 * Math.cos(a), 8 + 4.6 * Math.sin(a), 8 + 6.2 * Math.cos(a), 8 + 6.2 * Math.sin(a)]) } break
        case "battery": R(2,5,11,6,1.5); c.fillRect(3.5,6.5,6.5,3); c.fillRect(13.5,7,1.2,2); break
        case "power": c.beginPath(); c.arc(8,8.5,5,-1.05,4.19); c.stroke(); L([8,2.5,8,7.5]); break
        case "terminal": L([4,5.5,7,8,4,10.5]); L([8.5,11,12,11]); break
        case "rotate-right": c.beginPath(); c.arc(8,9,4.5,Math.PI,Math.PI*1.65); c.stroke(); c.beginPath(); c.arc(8,9,4.5,Math.PI*0.35,Math.PI); c.stroke(); L([9.3,2.6, 10.1,5, 7.7,5.8]); break
        case "rotate-left": c.beginPath(); c.arc(8,9,4.5,Math.PI*1.35,0); c.stroke(); c.beginPath(); c.arc(8,9,4.5,0,Math.PI*0.65); c.stroke(); L([6.7,2.6, 5.9,5, 8.3,5.8]); break
        case "info": O(8,8,5.5); L([8,7.3,8,11]); O(8,5.1,0.8,true); break
        case "fullscreen": L([2.5,6,2.5,2.5,6,2.5]); L([10,2.5,13.5,2.5,13.5,6]); L([13.5,10,13.5,13.5,10,13.5]); L([6,13.5,2.5,13.5,2.5,10]); break
        case "copy": R(5.5,5.5,8,8,1.5); L([10.5,3.5, 10.5,2.5, 2.5,2.5, 2.5,10.5, 3.5,10.5]); break
        case "play": c.beginPath(); c.moveTo(5,3); c.lineTo(13,8); c.lineTo(5,13); c.closePath(); c.fill(); break
        case "pause": c.fillRect(4,3,2.8,10); c.fillRect(9.2,3,2.8,10); break
        case "crop": L([4.5,1.5,4.5,11.5,14.5,11.5]); L([1.5,4.5,11.5,4.5,11.5,14.5]); break
        case "cut": O(4.5,12,2); O(11.5,12,2); L([5.8,10.5,12,2.5]); L([10.2,10.5,4,2.5]); break
        case "mute": L([2.5,6.5,5,6.5,8.5,3.5,8.5,12.5,5,9.5,2.5,9.5]); c.closePath(); L([10.5,6,14,10]); L([14,6,10.5,10]); break
        case "mirror": L([8,2,8,14]); c.beginPath(); c.moveTo(6,4); c.lineTo(2,12); c.lineTo(6,12); c.closePath(); c.stroke(); c.beginPath(); c.moveTo(10,4); c.lineTo(14,12); c.lineTo(10,12); c.closePath(); c.fill(); break
        case "check": L([3,8.5,6.5,12,13,4.5]); break
        case "film": R(2.5,2.5,11,11,1.5); L([5,2.5,5,13.5]); L([11,2.5,11,13.5]); L([2.5,8,5,8]); L([11,8,13.5,8]); break
        case "bell": L([4,11.5,4,7.5]); c.beginPath(); c.arc(8,7.5,4,Math.PI,0); c.stroke(); L([12,7.5,12,11.5]); L([3,11.5,13,11.5]); L([7,13.5,9,13.5]); break
        case "game": R(1.5,4.5,13,8,4); L([4.8,7,4.8,10]); L([3.3,8.5,6.3,8.5]); O(10.6,7.6,0.9,true); O(12,9.6,0.9,true); break
        case "brush": L([13.5,2.5, 8,8]); c.beginPath(); c.moveTo(8,8); c.bezierCurveTo(9.5,9.5, 8.5,12.5, 5.5,12.8); c.bezierCurveTo(4,13, 2.8,13.4, 2.5,13.5); c.bezierCurveTo(2.8,12.5, 2.8,11.2, 3.5,10); c.bezierCurveTo(4.5,8.5, 6.5,6.8, 8,8); c.fill(); break
        case "tool": L([2.8,13.2, 8.8,7.2]); c.beginPath(); c.arc(10.8,5.2,2.8,-0.29,5.0); c.stroke(); break
        }
    }
}
