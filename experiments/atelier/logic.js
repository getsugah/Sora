function classify(code){
 if([71,73,75,77,85,86].includes(code))return 'snow'
 if(code>=51)return 'rain'
 return code>=2?'cloud':'sun'
}
const clone=data=>data.map(row=>row.slice())
const clamp=(v,lo,hi)=>Math.max(lo,Math.min(v,hi))
