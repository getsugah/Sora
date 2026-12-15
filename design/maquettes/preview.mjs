import {readFileSync, writeFileSync} from "node:fs"
const files = ['desk','windows','overview','empty','active','desk-numbers','windows-numbers','overview-numbers']
const images = files.map(file => 'data:image/png;base64,' + readFileSync(new URL(file+'.png',import.meta.url)).toString('base64'))
const previous = JSON.parse(readFileSync(new URL('v1/Sora.html',import.meta.url),'utf8').match(/const frames=(\[.*?\]),buttons=/)[1])
writeFileSync(new URL('Sora.html',import.meta.url),`<!doctype html>
<html lang="fr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sora — Aperçu du bureau</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0d141e;color:#e9edf2;font:14px system-ui;height:100dvh;display:flex;flex-direction:column}
nav,fieldset,label{display:flex;justify-content:center;align-items:center;gap:8px;flex-wrap:wrap}
nav{padding:10px}fieldset{margin:0;border:0;padding:0 10px 10px;gap:18px}
button,select{color:inherit;background:#223447;border:0;border-radius:9px;padding:9px 14px;cursor:pointer;font:inherit}
button[aria-pressed=true],button:hover{background:#a8c9e2;color:#151d28}
input{accent-color:#a8c9e2}output{min-width:4ch}
main{flex:1;min-height:0;display:grid;place-items:center;container-type:size}
section{position:relative;width:min(100cqw,177.77778cqh);aspect-ratio:16/9;overflow:hidden}
img{width:100%;display:block}
section button{position:absolute;background:transparent!important;padding:0}
#dock{left:50%;transform:translateX(-50%);bottom:0;padding-bottom:1.2%;border-radius:0;transition:transform .18s ease-out}
#dock img{border-radius:5.2% / 31%}
#dock.auto:not(:hover):not(:focus-visible){transform:translate(-50%,calc(100% - 9px))}
#spaces{left:7%;width:8%;top:1%;height:5%}
#back{left:0;top:7%;width:7%;height:85%}
[hidden]{display:none}
@media(prefers-reduced-motion:reduce){#dock{transition:none}}
</style>
<nav aria-label="Maquettes"><button>Bureau</button><button>Fenêtres</button><button>Overview</button><button id="compare">Voir la V1</button><button id="full">Plein écran</button></nav>
<fieldset><label>Taille du dock <input id="size" type="range" min="70" max="120" step="5" value="100"><output for="size"></output></label>
<label>Affichage <select id="mode"><option value="fixed">Toujours visible</option><option value="auto">Masquage automatique</option></select></label>
<label><input id="numbers" type="checkbox">Numéros des bureaux</label>
<button id="reset">Réinitialiser</button></fieldset>
<main><section><img id="scene" alt="Bureau Sora"><button id="dock" aria-label="Afficher les fenêtres"><img alt=""></button><button id="spaces" title="Basculer Overview"></button><button id="back" title="Retour au bureau"></button></section></main>
<script>
const frames=${JSON.stringify(images)},old=${JSON.stringify(previous)}
const $=s=>document.querySelector(s),buttons=[...document.querySelectorAll('nav button')].slice(0,3)
const numbers=$('#numbers'),dock=$('#dock'),size=$('#size'),mode=$('#mode')
let current=1,previous=false
function configure(){
 $('output').textContent=size.value+' %'
 dock.style.width=(728/2560*Number(size.value))+'%'
 dock.classList.toggle('auto',mode.value==='auto'&&current!==2)
}
function show(i){
 current=i
 $('#scene').src=previous?old[i]:frames[i+(numbers.checked?5:0)]
 $('#scene').alt='Sora — '+buttons[i].textContent
 buttons.forEach((b,j)=>b.setAttribute('aria-pressed',j===i))
 $('#compare').textContent=previous?'Revenir à la V2':'Voir la V1'
 $('fieldset').disabled=previous
 dock.hidden=previous
 $('#spaces').style.left=previous?'46%':'7%'
 $('#spaces').hidden=!previous&&!numbers.checked
 $('#dock img').src=frames[i===0?3:4]
 configure()
}
buttons.forEach((b,i)=>b.onclick=()=>show(i))
numbers.onchange=()=>show(current)
size.oninput=mode.onchange=configure
$('#reset').onclick=()=>{size.value=100;mode.value='fixed';numbers.checked=false;show(current)}
$('#compare').onclick=()=>{previous=!previous;show(current)}
dock.onclick=()=>show(1)
$('#spaces').onclick=()=>show(current===2?1:2)
$('#back').onclick=()=>show(0)
$('#full').onclick=()=>$('main').requestFullscreen()
onkeydown=e=>{
 if(e.target.matches('input,select'))return
 if(e.key==='Escape')show(0)
 if(e.key==='ArrowRight')show((current+1)%3)
 if(e.key==='ArrowLeft')show((current+2)%3)
}
show(current)
</script></html>`)
