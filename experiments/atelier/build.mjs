import {readFileSync,writeFileSync} from "node:fs"
const path=s=>new URL(s,import.meta.url)
let html=readFileSync(path('atelier.html'),'utf8')
html=html.replace('/* LOGIC */',readFileSync(path('logic.js'),'utf8'))
for (const name of ['desk','active']) {
  const data=readFileSync(path('../../design/maquettes/'+name+'.png')).toString('base64')
  html=html.replaceAll('@'+name+'@','data:image/png;base64,'+data)
}
writeFileSync(path('../../design/maquettes/Atelier.html'),html)
