// Chibi knight. Pixel poses are composed directly at game resolution.
// Run with Node 24: node Tools/draw_knight.cjs
const fs = require('node:fs')
const {deflateSync,crc32} = require('node:zlib')
const dir='source_art/Knight'
fs.mkdirSync(dir,{recursive:true})
const W=128,H=112, TAU=2*Math.PI, round=Math.round
const clips={Idle:[24,12],Run:[16,24],Rise:[8,20],Fall:[8,20],Nap:[48,12],Hat:[48,12],Polish:[48,12]}
const [ink,edge,metal,steel,frost,white,navy,blue,sky,ice,oak,caramel,honey,lemon,cream,skin,blush,cheek,iris,lilac,black]=
 '211936 393254 575781 8b99c5 ccdafb fffcf3 20336e 3056b5 5495ee 96e0fc 824455 bc6950 d39a54 f3d58e ffeab9 ffe4d9 f59e8c ffad9d 7954c9 c498ff 241326'.split(' ').map(c=>parseInt(c+'ff',16))
function png(name,w,h,buf) {
 const word=i=>{const b=Buffer.alloc(4);b.writeUInt32BE(i);return b}
 function chunk(key,...data){
   const p=Buffer.concat([Buffer.from(key),...data])
   return Buffer.concat([word(p.length-4),p,word(crc32(p))])
 }
 const rows=Buffer.alloc(h*(4*w+1))
 for(let y=0;y<h;y++)for(let x=0;x<w;x++)rows.writeUInt32BE(buf[y*w+x],y*(w*4+1)+1+4*x)
 fs.writeFileSync(name,Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',word(w),word(h),Buffer.from([8,6,0,0,0])),chunk('IDAT',deflateSync(rows)),chunk('IEND')]))
}
const ease=t=>.5-.5*Math.cos(Math.PI*Math.min(1,Math.max(0,t)))
function frame(kind,i,count) {
 const out=new Uint32Array(W*H)
 let dx=0,dy=0,angle=0
 function origin(x=0,y=0,a=0){dx=x;dy=y;angle=a}
 function xy(x,y){return [round(dx+x*Math.cos(angle)-y*Math.sin(angle)),round(dy+x*Math.sin(angle)+y*Math.cos(angle))]}
 function dot(x,y,c){if(x>=0&&x<W&&y>=0&&y<H)out[y*W+x]=c}
 function p(c,...v){
   let pts=[]
   for(let j=0;j<v.length;j+=2)pts.push(xy(v[j],v[j+1]))
   const ys=pts.map(a=>a[1])
   for(let y=Math.min(...ys);y<Math.max(...ys);y++){
     let xs=[]
     for(let j=0;j<pts.length;j++) {
       const [a,b]=pts[j],[d,e]=pts[(j+1)%pts.length]
       if((b<=y&&e>y)||(e<=y&&b>y))xs.push(round(a+(d-a)*(y+.5-b)/(e-b)))
     }
     xs.sort((a,b)=>a-b)
     for(let j=0;j<xs.length;j+=2)for(let x=xs[j];x<xs[j+1];x++)dot(x,y,c)
   }
 }
 function box(c,x,y,w,h){p(c,x,y,x+w,y,x+w,y+h,x,y+h)}
 function oval(c,x,y,rx,ry){
   const [cx,cy]=xy(x,y)
   for(let j=-ry;j<=ry;j++){
     const w=round(rx*Math.sqrt(1-j*j/((ry+.22)**2)))
     for(let k=-w;k<=w;k++)dot(cx+k,cy+j,c)
   }
 }
 function line(c,x1,y1,x2,y2,width=1){
   const n=Math.max(1,Math.ceil(Math.hypot(x2-x1,y2-y1)))
   for(let j=0;j<=n;j++){
     const [x,y]=xy(x1+(x2-x1)*j/n,y1+(y2-y1)*j/n)
     for(let v=0;v<width;v++)for(let u=0;u<width;u++)dot(x+u-(width>>1),y+v-(width>>1),c)
   }
 }
 function star(x,y,size,c=white){line(c,x-size,y,x+size,y);line(c,x,y-size-1,x,y+size+1);if(size>2)box(c,x-1,y-1,3,3)}
 const t=i/count,a=t*TAU,wave=Math.sin(a),run=kind==='Run',air=kind==='Rise'||kind==='Fall'
 const gesture=ease(i/9)*ease((count-1-i)/9)
 const nap=kind==='Nap'?gesture:0,hat=kind==='Hat'?gesture:0,check=kind==='Polish'?gesture:0
 const float=air?(kind==='Rise'?ease(i/7):1-ease(i/7)):0
 const bounce=run?-Math.abs(Math.sin(a))*3:air?-float:Math.sin(a*2)*.95
 const sway=run?Math.sin(a*2)*2.4:air?Math.sin(a*.5)*2:Math.sin(a)*1.5
 const x=64+(run?4:0)+nap*2, y=59+bounce+nap*13
 const wind=run?1:air?.65:0
 // Flowing cloak with double hem and split tails
 const tail=19-wind*7+nap*3, hem=91-wind*17+sway+nap*3
 origin()
 p(ink,x-7,y-5,x+6,y+5,52,hem+3,tail+12,hem+3,tail+14,hem-1,tail-7,hem-6,tail+4,hem-10,42,y+6)
 p(navy,x-6,y-3,x+1,y+7,51,hem+1,tail+16,hem+1,tail+19,hem-2,tail-1,hem-6,tail+8,hem-10,44,y+7)
 p(blue,x-9,y,45,hem-3,tail+6,hem-6,tail+11,hem-10,42,y+7)
 p(sky,51,y+5,37,hem-8,tail+5,hem-6,39,hem-6)
 line(honey,tail+2,hem-5,tail+16,hem-2)
 line(ice,tail+19,hem,45,hem-2)
 p(blue,49,y+6,44,hem-2,tail+17,hem+4,tail+24,hem,tail+10,hem-1,35,hem-6)
 line(ice,tail+21,hem+2,42,hem-2)
 line(honey,tail+7,hem-3,tail+15,hem-1)
 // Pale bell-shaped hair falls behind the armour in two large locks.
 const faceX=x+1+wind+nap*2, faceY=y-22+nap*(3+1.4*Math.sin(2*a))
 origin(faceX,faceY)
 const left=-34+sway-8*wind,right=31+sway-3*wind
 const endY=44-8*wind+nap*1
 p(black,-30,-9,26,-10,31,0,32,16,right+5,endY-7,right+4,endY-2,right,endY,12,endY-1,-8,endY-4,left+5,endY+2,left,endY+1,left-3,endY-2,left-4,endY-7,-32,14)
 p(cream,-28,-9,25,-9,29,0,30,17,right+3,endY-7,right+2,endY-3,right,endY-2,11,endY-3,-8,endY-6,left+4,endY,left+1,endY-1,left-2,endY-6,-30,15)
 p(lemon,-25,-6,20,-5,right,endY-5,5,endY-4,-7,endY-8,left+3,endY-2,-24,21)
 p(honey,-16,7,19,7,25,endY-5,2,endY-6,-16,endY-10,-28,endY-5)
 p(cream,-28,0,-17,11,-21,31,left+5,endY-3,left+3,endY-5,-28,20)
 line(white,left+3,endY-9,-26,17,2)
 p(cream,21,0,26,4,right+1,endY-6,22,endY-8)
 origin()
 // Plated greaves and articulated knees
 function leg(side){
   const s=run?side*Math.cos(a):0
   const lift=run?Math.max(0,-side*Math.sin(a))*10:air?(side<0?8+float*4:1+float*2):0
   const hip=x+side*5, foot=64+side*(run?1:7)+s*14-lift*.55+nap*7+(air?side*5:0)
   const end=98-lift, knee=(foot+hip)/2+lift*.82+nap*5
   const ky=Math.min(88,y+25-lift*.54)
   line(ink,hip,y+16,knee,ky,10);line(edge,hip,y+16,knee,ky,7)
   line(ink,knee,ky,foot,end-4,9);line(side<0?metal:steel,knee,ky,foot,end-4,6)
   line(frost,knee+1,ky+1,foot+1,end-5,2)
   p(ink,foot-5,end-6,foot+3,end-7,foot+9,end-3,foot+9,end,foot-5,end)
   p(steel,foot-3,end-5,foot+2,end-6,foot+7,end-3,foot+7,end-2,foot-3,end-2)
   box(frost,foot+2,end-4,4,2)
   oval(edge,knee,ky,5,4);oval(side>0?frost:steel,knee,ky-1,4,2)
   line(honey,knee-3,ky,knee+3,ky+1)
 }
 if(nap<.8){leg(-1);leg(1)}
 else {for(const X of [62,75]){oval(ink,X,94,8,3);oval(steel,X+1,93,5,2);box(frost,X+1,92,4,1)}}
 // Armour, tabard and blue collar
 origin(x,y)
 p(ink,-12,-6,11,-6,12,9,18,21,5,25,-16,22,-10,10)
 p(navy,-10,-4,9,-5,10,9,16,20,6,23,-13,21,-8,9)
 p(frost,-8,10,8,10,12,19,4,23,-2,20,-12,20)
 p(white,3,12,8,12,10,19,5,21)
 p(steel,-6,10,0,12,-2,20,-10,19)
 p(edge,-9,-3,11,-3,12,6,6,12,-5,11,-10,4)
 p(steel,-7,-1,10,-1,10,6,6,10,-4,9)
 p(white,2,1,9,0,10,5,5,8,0,5)
 p(blue,-14,-4,11,-5,12,-1,4,4,-4,1,-11,2)
 p(ice,-9,-3,8,-3,3,1)
 box(ink,-9,10,19,4);box(oak,-8,11,17,1);box(honey,3,10,5,4);box(edge,4,11,3,2)
 p(lemon,4,-2,8,1,4,5,0,1)
 box(blue,3,0,3,3);box(white,4,0,1,1)
 // Forward arm and sword
 origin()
 const handX=x+14+check*7+(run?wave*1.5:0)-nap*3, handY=y+12+nap*2-check*2+wave*.7
 line(ink,x+9,y,handX,handY,9);line(steel,x+10,y,handX,handY,6)
 line(frost,x+11,y,handX+1,handY-1,2)
 origin(handX,handY,.46+nap*(-.29)-check*(1.37+.1*wave)+(run?.22*wave:0)+float*.15)
 p(ink,3,-4,31,-3,39,0,31,4,3,4)
 p(steel,4,-2,30,-2,37,0,30,2,5,3)
 p(white,5,-2,30,-2,36,0,5,0)
 line(ice,11,0,34,0)
 line(ink,-7,0,8,0,5);line(oak,-6,0,6,0,3)
 oval(ink,-7,0,3,3);oval(lemon,-7,0,2,2)
 p(ink,0,-9,6,-8,10,-3,10,4,6,9,0,10,4,4,4,-4)
 p(honey,3,-8,6,-6,8,-3,8,4,4,8,5,1)
 line(cream,4,-7,8,-3);oval(ink,6,0,3,3);oval(sky,6,0,2,2);box(white,6,-1,1,1)
 if(check>.9&&i>12&&i<31)star(10+round((i-13)*1.65),-1,round(3*Math.sin((i-12)*Math.PI/19)))
 oval(ink,0,0,4,5);oval(edge,0,0,3,4);box(steel,-2,-3,4,2)
 // Rounded epaulet
 origin(x,y)
 oval(ink,-10,3,8,7);oval(steel,-10,3,7,5)
 p(frost,-17,3,-15,-1,-10,-3,-6,-1,-5,2,-12,1)
 box(white,-14,0,5,2);line(lemon,-16,5,-6,6,2)
 // Feet swing forward and rest on the ground as she dozes off.
 if(nap>.5){
   const fold=ease((nap-.5)*2)
   origin()
   for(const side of [-1,1]){
     const toe=x+side*10+fold*3
     const heel=93-fold
     line(ink,x+side*4,y+12,toe,heel,9)
     line(frost,x+side*4,y+12,toe,heel,6)
     oval(ink,toe,heel,6,5);oval(0x473145ff,toe,heel+1,5,4)
     line(steel,toe-4,heel-3,toe+3,heel-4,2)
     line(white,toe-3,heel-3,toe-1,heel-3)
   }
 }
 // Rounded plum contour, wide white brim and dark scalloped crown.
 origin(faceX,faceY,nap*.075+hat*.045-check*.03)
 oval(black,-1,-17,23,15);oval(ink,-1,-17,21,13)
 p(iris,-19,-24,-10,-27,10,-27,18,-24,11,-21,-6,-22)
 p(white,-14,-27,-9,-29,8,-29,14,-26,9,-26,7,-27,3,-25,0,-27,-5,-25,-8,-27,-11,-25)
 oval(black,-1,-12,40,13);oval(white,-1,-12,38,11)
 p(frost,-37,-9,-21,-10,29,-12,36,-7,29,-3,-28,-3)
 // Hair cap, ear ribbon and soft chin
 oval(black,0,2,32,21);oval(cream,0,2,30,19)
 oval(black,5,11,24,14);oval(blush,5,11,22,12)
 oval(skin,5,12,22,11)
 p(black,-26,-13,-31,-16,-35,-14,-37,-4,-39,0,-33,-1,-28,-5)
 p(cream,-28,-12,-32,-14,-34,-12,-36,-3,-32,-5)
 // Front fringe with paired cowlicks
 p(honey,-27,-3,22,-7,25,6,16,4,8,5,5,3,2,5,-5,5,-7,3,-10,6,-19,6,-21,12,-26,8)
 p(cream,-29,-1,-24,-8,-17,-13,-6,-16,8,-16,22,-9,24,4,17,2,9,3,5,1,2,3,-5,3,-7,1,-11,4,-21,4,-22,9,-26,6)
 p(white,-21,-10,-16,-13,-5,-15,4,-15,-10,-12)
 const strand=0xb99a60ff
 line(strand,-18,-5,-21,4);line(strand,-12,-7,-15,3)
 line(strand,-3,-9,-6,2);line(strand,9,-8,11,2)
 p(lemon,25,-6,30,0,30,10,27,19,21,25,17,24,23,15,24,6)
 p(cream,23,-7,29,-1,29,9,26,18,20,23,24,14)
 line(strand,24,0,23,14);line(strand,23,14,20,20)
 // Glossy lilac eyes and tiny expression, inspired by the seated reference.
 const closed=nap>.48||hat>.95||((kind==='Idle'||kind==='Polish')&&i===6)
 const half=(kind==='Idle'||kind==='Polish')&&(i===5||i===7)
 for(const [ex,w] of [[-6,7],[15,6]]){
   oval(cheek,ex+(ex<0?-5:4),18,4,1)
   if(closed){
     line(black,ex-5,11,ex-2,14,2);line(black,ex-2,14,ex+2,14,2);line(black,ex+2,14,ex+5,11,2)
     line(strand,ex-4,6,ex+3,6)
   }else{
     const h=half?3:6,cy=half?15:12
     oval(black,ex,cy,w,h)
     oval(0x4b294fff,ex,cy,w-1,h-1)
     oval(0x8862b5ff,ex,cy+2,w-1,half?1:3)
     oval(0xb697efff,ex,cy+3,w-2,half?1:2)
     if(!half){
       oval(white,ex-1,cy-3,3,1);box(white,ex-1,cy-4,3,2)
       oval(0xe8cfffff,ex-1,cy+4,2,1);box(white,ex+3,cy,1,1)
     }
     const brow=half?10:5
     line(black,ex-w-1,brow+2,ex-3,brow-1,2);line(black,ex-3,brow-1,ex+3,brow-1,2)
     line(black,ex+3,brow-1,ex+w+1,brow+2,2)
   }
 }
 if(nap>.5)oval(oak,5,19,1,1)
 else {box(0xb36575ff,3,18,4,1);box(0xb36575ff,4,19,2,1)}
 // Paired blue hair clip
 line(ink,19,-10,23,-3,4)
 for(const y of [-8,-5]){
   line(black,18,y+1,24,y-2,4);line(sky,18,y+1,23,y-2,2)
 }
 box(ice,20,-9,2,1)
 line(cream,-17,-8,-15,-2)
 oval(oak,-15,-1,2,3);oval(ice,-15,-1,1,2);box(white,-15,-2,1,1)
 // Free gauntlet moves up to adjust the brim or folds for sleep.
 origin()
 const wx=x-12-hat*15+(run?-wave*7:0)+check*11
 const wy=y+15-hat*46-nap*3+check*(-3)
 const elbowX=x-14-hat*10,elbowY=y+9-hat*20
 line(ink,x-12,y+6,elbowX,elbowY,8);line(ink,elbowX,elbowY,wx,wy,9)
 line(steel,elbowX,elbowY,wx,wy,6);line(frost,elbowX-1,elbowY,wx-1,wy,2)
 oval(ink,wx,wy,4,4);oval(edge,wx,wy,3,3);box(steel,wx-2,wy-2,4,1)
 if(nap>.85){
   for(let j=0;j<2;j++){
     const t=((i+j*10)%20)/20, xx=102+round(10*t), yy=53-round(24*t), size=t>.5?3:2
     for(const [color,weight] of [[navy,3],[white,1]]){
       line(color,xx-size,yy-size,xx+size,yy-size,weight)
       line(color,xx+size,yy-size,xx-size,yy+size,weight)
       line(color,xx-size,yy+size,xx+size,yy+size,weight)
     }
   }
 }
 // One-pixel silhouette outline closes isolated diagonal edges.
 const fill=out.slice()
 for(let j=0;j<out.length;j++)if(fill[j]){
   if(j<W||j>=W*(H-1)||j%W===0||j%W===W-1)throw Error(kind+' frame touches edge: '+i)
   for(const n of [j+1,j-1,j+W,j-W])if(!fill[n])out[n]=ink
 }
 return out
}
const thumbs=[]
for(const [kind,[count,fps]] of Object.entries(clips)){
 const sheet=new Uint32Array(W*8*H*count/8)
 const keys={Idle:1,Run:1,Rise:5,Fall:4,Nap:20,Hat:19,Polish:22}
 const distinct=new Set()
 for(let i=0;i<count;i++){
   const img=frame(kind,i,count)
   distinct.add(crc32(Buffer.from(img.buffer)))
   for(let y=0;y<H;y++)sheet.set(img.subarray(y*W,(y+1)*W),((i>>3)*H+y)*8*W+(i%8)*W)
   if(i===keys[kind])thumbs.push(img)
 }
 png(dir+'/T_Knight_'+kind+'.png',W*8,H*count/8,sheet)
 console.log(kind,count,fps,'unique',distinct.size)
}
const w=W*3,h=H*2,board=new Uint32Array(w*h)
for(const [j,id] of [0,1,2,4,5,6].entries()){
 for(let y=0;y<H;y++)for(let x=0;x<W;x++){
   const tx=(j%3)*W+x,ty=Math.floor(j/3)*H+y
   const bg=y===99?0x706388ff:y>99?0x28233eff:0x363251ff
   board[ty*w+tx]=thumbs[id][y*W+x]||bg
 }
}
const scale=3, preview=new Uint32Array(w*h*scale*scale)
for(let y=0;y<h*scale;y++)for(let x=0;x<w*scale;x++)preview[y*w*scale+x]=board[Math.floor(y/scale)*w+Math.floor(x/scale)]
png('docs/Knight.png',w*scale,h*scale,preview)

// Optional 4-second contact sheet, using the same timing as the flipbooks.
// node Tools/draw_knight.cjs --preview  (requires ffmpeg on PATH)
if(process.argv.includes('--preview')){
 const {spawnSync}=require('node:child_process')
 const data=Buffer.alloc(w*h*3*96)
 for(let tick=0;tick<96;tick++){
   const jump=tick%32
   const jumping=jump<16
   const kinds=['Idle','Run',!jumping?'Idle':jump<8?'Rise':'Fall','Nap','Hat','Polish']
   for(const [cell,kind] of kinds.entries()){
     const [count,fps]=clips[kind]
     const elapsed=tick/24
     const index=cell===2&&jumping?jump%8:Math.floor(elapsed*fps)%count
     const img=frame(kind,index,count)
     const lift=cell===2&&jumping?round(Math.sin(jump*Math.PI/16)*6):0
     for(let y=0;y<H;y++)for(let x=0;x<W;x++){
       const tx=(cell%3)*W+x,ty=Math.floor(cell/3)*H+y
       const bg=y===99?0x706388ff:y>99?0x28233eff:0x363251ff
       const rgb=(img[(y+lift)*W+x]||bg)>>>8
       data.writeUIntBE(rgb,((tick*h+ty)*w+tx)*3,3)
     }
   }
 }
 const args=['-v','error','-f','rawvideo','-pix_fmt','rgb24','-s',w+'x'+h,'-r','24','-i','pipe:0',
   '-filter_complex','scale=iw*2:ih*2:flags=neighbor,split[x][y];[x]palettegen[p];[y][p]paletteuse=dither=none',
   '-loop','0','-y','docs/Knight.gif']
 const result=spawnSync('ffmpeg',args,{input:data,windowsHide:true})
 if(result.status!==0) throw result.error||Error(result.stderr.toString())
}
