import assert from "node:assert/strict"
import {readFileSync} from "node:fs"
import {runInNewContext} from "node:vm"

const api = runInNewContext(readFileSync(new URL("contents/ui/Layout.js", import.meta.url), "utf8")
    + "\n;({zone, geometry, choices, swap, hit})")

for (const [width, height] of [[1280,656],[1365,703],[2560,1376]]) {
    for (let count = 1; count <= 12; count++) {
        const modes = api.choices(count)
        assert.equal(modes.length, count === 4 ? 2 : [2,3].includes(count) ? 3 : 1)
        for (let choice = 0; choice < modes.length; choice++) {
            const rects = []
            for (let i = 0; i < count; i++) {
                const zone = api.zone(count, i, choice, choice === 2 ? 2/3 : 0.5)
                const r = api.geometry(zone, width, height)
                assert(r.x >= 0 && r.y >= 0 && r.width > 0 && r.height > 0)
                assert(r.x + r.width <= width && r.y + r.height <= height)
                for (const other of rects) {
                    assert(r.x >= other.x + other.width || r.y >= other.y + other.height
                        || other.x >= r.x + r.width || other.y >= r.y + r.height)
                }
                rects.push(r)
            }
            if (choice) assert.equal(rects.reduce((sum,r) => sum + r.width*r.height, 0), width*height)
        }
    }
}
console.log("Layout OK")

for (const count of [2,3,4]) {
    const ids = Array.from({length: count}, (_,i) => i)
    for (const i of ids) {
        for (const j of ids) {
            const next = api.swap(ids,i,j)
            assert.equal(next[i],j)
            assert.equal(next[j],i)
            assert.deepEqual(api.swap(next,i,j), ids)
            assert.equal(new Set(next).size,count)
            assert.equal(ids[i],i)
        }
    }
    for (const invalid of [-1, count, 0.1, null]) assert.equal(api.swap(ids,0,invalid),ids)
}
const boxes = [{x: 5,y: 5,width: 210,height: 100}, {x: 226,y: 5,width: 210,height: 100}]
assert.equal(api.hit(boxes,5,5),0)
assert.equal(api.hit(boxes,226,104),1)
for (const point of [[0,0],[215,5],[225,90],[226,105],[436,6]]) assert.equal(api.hit(boxes,...point),-1)
console.log("Permutation et zones OK")
