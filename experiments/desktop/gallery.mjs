import {existsSync, readFileSync, writeFileSync} from "node:fs"
import {join} from "node:path"
const base=process.argv[2]
const titles = [
    ["desktop","Bureau","Minato au format normal. Les bureaux virtuels restent masqués dans le groupe de gauche."],
    ["applications","Applications","La grille de Minato ouvre les applications installées. Firefox et Inkscape sont épinglés dans cet exemple."],
    ["recherche","Recherche","Recherchez une application par son nom ou sa fonction."],
    ["compact","Dock compact","Les curseurs ouvrent les réglages du dock. La dernière icône quitte uniquement la démo."],
    ["windows","Fenêtres","Deux fenêtres Wayland de démonstration avec des barres de titre de 36 pixels."],
    ["overview","Overview","Le paysage s’assombrit pour laisser les miniatures au premier plan."],
    ["preview","Aperçu","La disposition proposée donne les deux tiers de l’espace à Hako."],
    ["applied","Mosaïque","La mosaïque appliquée réserve le haut et le bas du bureau."],
    ["three","Trois fenêtres","Deuxième ouverture d’Overview après lancement de la fenêtre Fude."]
]
const pages=titles.filter(([file])=>!["applications","recherche"].includes(file) || existsSync(join(base,file+".png"))).map(([file,title,description])=>({
    title,description,image:"data:image/png;base64,"+readFileSync(join(base,file+".png")).toString('base64')
}))
writeFileSync(join(base,"Sora-V2.html"),`<!doctype html>
<html lang="fr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sora — Bureau V2</title>
<style>
*{box-sizing:border-box}body{margin:0;display:flex;flex-direction:column;height:100dvh;color:#e9edf2;background:#101b28;font:14px system-ui}
nav,footer{display:flex;justify-content:center;align-items:center;gap:7px;flex-wrap:wrap;padding:12px}
button{color:inherit;background:#25384c;border:0;border-radius:10px;padding:9px 13px;font:inherit;cursor:pointer}
button:hover,button[aria-pressed=true]{color:#102033;background:#b6d5eb}
img{object-fit:contain;min-height:0;flex:1;cursor:zoom-in}
footer{color:#bbcedf;text-align:center}
</style>
<nav aria-label="Captures de la session KWin"></nav>
<img alt="Bureau Sora" title="Plein écran">
<footer aria-live="polite"></footer>
<script>
const pages=${JSON.stringify(pages)},image=document.querySelector("img")
let selected=0
const buttons=pages.map((page,i)=>{
 const b=document.createElement("button")
 b.textContent=page.title
 b.onclick=()=>show(i)
 document.querySelector("nav").append(b)
 return b
})
function show(i){
 selected=(i+pages.length)%pages.length
 const page=pages[selected]
 image.src=page.image
 image.alt=page.title
 document.querySelector("footer").textContent=page.description
 buttons.forEach((b,j)=>b.setAttribute("aria-pressed",j===selected))
}
image.onclick=()=>document.fullscreenElement?document.exitFullscreen():image.requestFullscreen()
document.onkeydown=e=>{
 if(e.key==="ArrowLeft")show(selected-1)
 if(e.key==="ArrowRight")show(selected+1)
}
show(0)
</script></html>`)
