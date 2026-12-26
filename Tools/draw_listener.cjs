// Original 48 x 48 test sprite. Run with Node 24 from the repository root.
const { deflateSync, crc32 } = require('node:zlib')
const fs = require('node:fs')
const dir = 'source_art/Listener'
fs.mkdirSync(dir, {recursive:true})
const n=48, ink='231f42', navy='2b3472', blue='3862bf', silk='618bef', pale='d1e5ff', light='fff7dd', amber='d68244', gold='ffce69', shadow='7378a8'
function word(i){const b=Buffer.alloc(4); b.writeUInt32BE(i); return b}
function chunk(t,...data){
  const payload=Buffer.concat([Buffer.from(t),...data])
  return Buffer.concat([word(payload.length-4),payload,word(crc32(payload))])
}
for (let frame=0; frame<11; ++frame) {
 const step=frame-4, airborne=frame===10
 const bob=[0,-1,0,0,-1,0,-1][step] ?? 0
 const rows=Buffer.alloc(n*(n*4+1))
 function dot(x,y,c) {
   y+=bob
   if(x>=0 && x<n && y>=0 && y<n)rows.writeUInt32BE(parseInt(c+'ff',16), y*(n*4+1)+1+4*x)
 }
 function polygon(c,...v){
   const xy=[]
   for(let i=0;i<v.length;i+=2)xy.push([v[i],v[i+1]])
   for(let y=0;y<n;y++){
     const xs=[]
     for(let i=0;i<xy.length;i++){
       const [a,b]=xy[i], [d,e]=xy[(i+1)%xy.length]
       if((b<=y && e>y)||(e<=y && b>y))xs.push(Math.round(a+(d-a)*(y-b)/(e-b)))
     }
     xs.sort((a,b)=>a-b)
     for(let i=0;i<xs.length;i+=2)for(let x=xs[i];x<xs[i+1];x++)dot(x,y,c)
   }
 }
 function box(c,x,y,w,h){polygon(c,x,y,x+w,y,x+w,y+h,x,y+h)}
 const k=[0,1,2,1,3,4,3,2,3,4,5][frame]
 // Cloak, boots and lower armour
 polygon(ink,18,21,28,23,24,35,8,40-k,11,36,3,35-k,12,30)
 polygon(blue,19,22,26,27,21,34,11,38-k,14,34,6,34-k,15,30)
 polygon(silk,18,23,21,24,15,33,8,34-k)
 for(const side of [-1,1]){
   const x=22+side*4
   if(step<0){
     box(ink,x,32,5,10);box(ink,x,40,7,2)
     box(shadow,x+1,34,3,5);box(pale,x+2,34,2,3);box(gold,x+1,38,3,1)
     continue
   }
   const reach=[5,2,-2,-5,-2,2,4][step] ?? 0
   const lift=side===1 ? [0,0,1,3,5,2,3][step] : [3,5,2,0,0,1,5][step]
   const toe=x+side*reach+(airborne ? -1 : 0)
   const sole=42-(lift ?? 0)-bob
   polygon(ink,x,31,x+5,31,toe+5,sole,toe,sole)
   box(ink,toe,sole-3,7,3)
   polygon(shadow,x+1,32,x+4,32,toe+4,sole-3,toe+1,sole-3)
   box(pale,toe+2,sole-5,2,3);box(gold,toe+1,sole-4,3,1)
 }
 polygon(ink,17,21,29,20,31,28,34,33,26,36,15,34,18,28)
 polygon(pale,19,22,28,22,29,28,32,33,26,34,17,33,20,28)
 polygon(shadow,19,23,26,23,23,33,17,33)
 polygon(light,27,23,29,26,26,28,23,26)
 box(navy,19,28,11,2);box(gold,25,28,3,2)
 // Short straight sword
 polygon(ink,30,23,34,25,47,37,42,36,30,28)
 polygon(pale,32,25,35,27,45,36,41,34,32,27)
 polygon(ink,30,29,35,22,37,23,31,30)
 polygon(gold,30,29,35,23,36,23,31,29)
 box(ink,29,24,4,4);box(shadow,30,25,2,2)
 // Hair, cheeks and fringe
 polygon(ink,14,13,32,12,33,19,28,23,20,23,14,27,6,27-k,12,22)
 polygon(amber,15,15,26,14,20,22,13,26,8,26-k,14,21)
 polygon(gold,15,15,22,15,18,21,11,25-k,15,20)
 box('ec9970',22,15,9,6);box('ffe1b3',24,16,7,4)
 box(ink,28,16,2,3);dot(28,16,pale);dot(30,19,'f49772')
 polygon(gold,19,14,31,14,29,16,26,16,23,20,21,18,19,22)
 box(light,19,15,4,1);box(blue,21,21,7,2);box(gold,26,22,2,2)
 // Silver brim and blue ribbon
 polygon(ink,9,14,16,11,20,6,28,6,32,11,38,12,35,15,14,17)
 polygon(pale,12,14,18,11,21,7,28,7,31,12,36,13,15,16)
 polygon(light,20,10,23,7,27,7,30,11)
 polygon(navy,16,12,30,10,32,12,14,14)
 polygon(ink,18,13,10,11,8,6,15,8)
 polygon(silk,17,12,11,10,10,7,14,9)
 box(gold,17,11,3,3);dot(18,11,light)
 // Enamel shield
 for(let y=-6;y<=6;y++)for(let x=-5;x<=5;x++){
   const r=x*x*1.4+y*y
   if(r<=39)dot(18+x,28+y,r>28?ink:r>18?(x+y<0?light:amber):r<4?gold:x+y<0?blue:navy)
 }
 const name=dir+'/T_Listener_'+frame+'.png'
 fs.writeFileSync(name,Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',word(n),word(n),Buffer.from([8,6,0,0,0])),chunk('IDAT',deflateSync(rows)),chunk('IEND')]))
}
