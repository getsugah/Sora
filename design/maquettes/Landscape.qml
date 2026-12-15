import QtQuick

Canvas {
    property bool dawn: false
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onPaint: {
        const c = getContext("2d")
        c.reset()
        const scaleFactor = Math.max(width/1600, height/900)
        c.translate((width - 1600*scaleFactor)/2, (height - 900*scaleFactor)/2)
        c.scale(scaleFactor, scaleFactor)
        let seed = 134
        function noise() {
            seed = (seed * 16807) % 2147483647
            return seed / 2147483647
        }
        const sky = c.createLinearGradient(0,0,0,720)
        sky.addColorStop(0,dawn ? "#6288ac" : "#182c46")
        sky.addColorStop(0.65,dawn ? "#f5b391" : "#628cb0")
        sky.addColorStop(1,dawn ? "#ffe0ac" : "#eed8c4")
        c.fillStyle = sky
        c.fillRect(0,0,1600,900)
        for(let i=0;i<420;i++){
            c.fillStyle=Qt.rgba(1,1,1,noise()*0.65)
            c.fillRect(noise()*1600,noise()*410,1.3,1.3)
        }
        let sx = dawn ? 550 : 1100
        let sy = dawn ? 374 : 266
        const glow = c.createRadialGradient(sx,sy,45,sx,sy,390)
        glow.addColorStop(0,"#46ffebd4")
        glow.addColorStop(1,"#00ffebd4")
        c.fillStyle=glow
        c.fillRect(0,0,1600,900)
        c.fillStyle="#fff0d6"
        c.beginPath()
        c.arc(sx,sy,57,0,2*Math.PI)
        c.fill()
        for(let j=0;j<25;j++){
            let x=noise()*1600, y=310+noise()*240
            c.fillStyle=Qt.rgba(1,.93,.84,0.07)
            c.beginPath()
            c.ellipse(x-190,y,380*noise(),1+noise()*5)
            c.fill()
        }
        const lake=c.createLinearGradient(0,636,0,900)
        lake.addColorStop(0,dawn?"#efb59b":"#b9b9bc")
        lake.addColorStop(1,"#274764")
        c.fillStyle=lake
        c.fillRect(0,636,1600,264)
        for(let i=0;i<1400;i++){
            const x=noise()*1600, y=636+noise()*264
            const light = Math.abs(x-sx)<(y-625)*0.45*noise()+18
            c.fillStyle=Qt.rgba(1,.89,.76,noise()*(light?.8:.16))
            c.fillRect(x,y,noise()*64,.5+noise()*1.5)
        }
        const layers = [
            [642,"#8395ab",[410,465,408,323,406,503,475,512,490,553,526,432,405,337,415,380,472]],
            [656,"#547291",[540,480,455,473,515,465,546,540,593,571,603,565,483,455,426,481,480]],
            [682,"#335875",[423,434,484,541,534,610,637,658,687,700,745,743,756,780,770,820,850]],
            [716,"#25445e",[790,780,812,831,835,820,824,790,742,715,692,642,611,537,517,444,392]],
            [761,"#172f46",[472,551,567,594,643,690,725,746,766,806,874,841,873,886,900,930,945]],
            [914,"#10263a",[950,935,950,960,959,970,974,984,940,914,893,872,844,802,740,678,650]]]
        for(let k=0;k<layers.length;k++){
            const [floor,col,ys]=layers[k]
            const tint=c.createLinearGradient(0,300,0,floor)
            tint.addColorStop(0,col)
            tint.addColorStop(1,k<2?"#a4a9b5":col)
            c.fillStyle=tint
            c.beginPath()
            c.moveTo(0,floor)
            for(let x=0;x<1600;x++){
                const n=Math.floor(x/100),t=x/100-n
                let h=ys[n]*(1-t)+ys[n+1]*t
                h+=Math.sin(x*.042+k)*5+Math.sin(x*.097)*2+Math.sin(x*.37)+noise()*2
                if(k>=3 && h<floor) h-=Math.pow(noise(),6)*(k-2)*5
                c.lineTo(x,Math.min(floor,h))
            }
            c.lineTo(1600,floor)
            c.fill()
        }
        c.strokeStyle="#263f55"
        c.lineWidth=2
        for(let i=0;i<7;i++){
            let x=645+i*35,y=355-Math.sin(i*.65)*37+noise()*18
            c.beginPath()
            c.moveTo(x-10,y-4)
            c.quadraticCurveTo(x-3,y-4,x,y)
            c.quadraticCurveTo(x+3,y-5,x+9,y-6)
            c.stroke()
        }
    }
}
