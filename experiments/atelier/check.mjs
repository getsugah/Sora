import {readFileSync} from 'node:fs'
import {runInNewContext} from 'node:vm'
import assert from 'node:assert/strict'
const html=readFileSync(new URL('../../design/maquettes/Atelier.html',import.meta.url),'utf8')
const source=html.split('<script>')[1].split('</script>')[0]
new Function(source)
const logic=readFileSync(new URL('logic.js',import.meta.url),'utf8')
const api=runInNewContext(logic+';\n({clone,clamp,classify})')
const rows=[[2,10,33,45,2],[60,5,40,70,1]],saved=api.clone(rows)
rows[0][0]=42
assert.equal(saved[0][0],2)
assert.equal(api.clamp(105,0,60),60)
for(const [code,label] of [[0,'sun'],[2,'cloud'],[45,'cloud'],[63,'rain'],[71,'snow'],[86,'snow'],[95,'rain']])
 assert.equal(api.classify(code),label)
assert(!html.includes('@desk@')&&!html.includes('@active@'))
console.log('Atelier OK')
