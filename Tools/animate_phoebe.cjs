// Bake the supplied right-facing character into Paper2D clips. Node 24 + FFmpeg.
// Coordinates in the rig refer to the original 1415 x 1111 canvas.
const fs = require('node:fs')
const path = require('node:path')
const {spawnSync} = require('node:child_process')
const {deflateSync, crc32} = require('node:zlib')
process.chdir(path.resolve(__dirname, '..'))
const art = '2b4c81520b66bb2cb64d2c7a353a7b5.png'
const base = 'source_art/Phoebe'
fs.mkdirSync(base,{recursive:true})
function ffmpeg(args,input) {
  const r=spawnSync('ffmpeg',['-v','error',...args],{input,windowsHide:true,maxBuffer:16000000})
  if(r.status!==0) throw r.error||Error(r.stderr.toString())
  return r.stdout
}
const sw=1415, sh=1111, W=352, H=240, scale=.17, floor=212
const src=ffmpeg(['-i',art,'-f','rawvideo','-pix_fmt','rgba','pipe:1'])
if(src.length!==4*sw*sh) throw Error('Unexpected source canvas')
function png(file,w,h,pixels) {
  const uint=n=>{const b=Buffer.alloc(4); b.writeUInt32BE(n);return b}
  function chunk(t,b) {
    const data=Buffer.concat([Buffer.from(t),b])
    return Buffer.concat([uint(b.length),data,uint(crc32(data))])
  }
  const rows=Buffer.alloc((4*w+1)*h)
  for(let i=0;i<pixels.length;i++) rows.writeUInt32BE(pixels[i],4*i+Math.floor(i/w)+1)
  fs.writeFileSync(file,Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
    chunk('IHDR',Buffer.concat([uint(w),uint(h),Buffer.from([8,6,0,0,0])])),
    chunk('IDAT',deflateSync(rows)),chunk('IEND',Buffer.alloc(0))]))
}
const {PI,sin,cos,round,hypot,atan2,acos}=Math
const clamp=x=>Math.min(1,Math.max(0,x))
const ease=x=>clamp(x)**2*(3-2*clamp(x))
const parts={}
function segment(name,outline) {
  const mask=new Uint32Array(sw*sh)
  // Scan line cutouts, back to front. Skinning overlaps are filled below.
  for(let y=0;y<sh;y++) {
    const cuts=[]
    for(let i=0;i<outline.length;i+=2) {
      const j=(i+2)%outline.length
      const x1=outline[i], y1=outline[i+1], x2=outline[j], y2=outline[j+1]
      if((y1>y)!==(y2>y)) cuts.push(round(x1+(x2-x1)*(y-y1)/(y2-y1)))
    }
    cuts.sort((a,b)=>a-b)
    for(let k=0;k<cuts.length;k+=2) for(let x=cuts[k];x<cuts[k+1];x++) {
      const p=y*sw+x
      if(src[4*p+3]>145) {
        mask[p]=(src.readUInt32BE(4*p)|255)>>>0
        src[4*p+3]=0
      }
    }
  }
  parts[name]=mask
}
segment('blade',[788,617,818,598,855,582,898,556,1415,556,1415,897,891,897,865,738,785,676])
segment('arm',[709,503,775,466,862,517,894,588,836,648,747,619,710,559])
segment('footR',[671,1019,875,1019,875,1111,671,1111])
segment('footL',[285,1019,447,1019,447,1111,285,1111])
segment('bootR',[629,839,703,811,840,811,895,1111,596,1111])
segment('legR',[642,737,715,714,729,686,793,686,812,844,650,856,665,782])
segment('bootL',[299,889,390,857,468,882,497,1111,291,1111])
segment('legL',[369,890,417,820,449,811,473,731,529,757,541,797,456,903])
segment('glove',[423,491,452,470,469,483,511,486,527,516,510,551,466,561,422,538])
segment('head',[340,0,917,0,917,323,647,323,626,346,578,377,543,349,550,290,505,255,437,308,340,302])
segment('body',[0,0,sw,0,sw,sh,0,sh])
// Rigid poses map texture coordinates into the world relative to a joint.
function pose([a,b],[x,y],angle=0) {
  const c=cos(angle),s=sin(angle)
  const map=(i,j)=>[x+(i-a)*c-(j-b)*s,y+(i-a)*s+(j-b)*c]
  return Object.assign(map,{a,b,x,y,c,s,angle})
}
const px=x=>round((x-585)*scale+W/2)
const py=y=>round((y-1097)*scale+floor)
const clips={Idle:[24,12],Run:[16,24],Rise:[8,20],Fall:[8,20],Nap:[48,12],Hat:[48,12],Polish:[48,12]}
const sockets=[]
function render(clip,i,n,bare=false) {
  const img=new Uint32Array(W*H)
  const t=i/n, phase=2*PI*t, run=clip==='Run', up=clip==='Rise', down=clip==='Fall', air=up||down
  const action=ease(i/10)*ease((n-1-i)/10)
  const nap=clip==='Nap'?action:0, hat=clip==='Hat'?action:0, inspect=clip==='Polish'?action:0
  const wave=sin(phase*(n===48?2:1))
  const bounce=run?cos(2*phase):0
  const dy=run?1-23*bounce:air?-8:nap*40-8*wave
  const tilt=run?.136+.022*bounce:air?.065:nap*.106+inspect*.034
  const trunk=pose([587,650],[587,650+dy],tilt)
  const head=pose([621,335],trunk(621,335),tilt+nap*(.22+.054*wave)-hat*.124+inspect*.12+wave*.013)
  function draw(name,m,wind=0) {
    const tex=parts[name], {a,b,x,y,c,s}=m
    for(let j=0;j<H;j++) {
      const v=1097+(j-floor)/scale-y
      for(let k=0;k<W;k++) {
        const u=585+(k-W/2)/scale-x
        let l=round(a+u*c+v*s), r=round(b+v*c-u*s)
        if(wind && l<510) {
          const f=clamp((510-l)/460)
          r+=round(f*((run?84:up?-45:down?126:0)+(run?46:21)*sin(phase*2+l*.009+(r>586?1:0))))
          l+=round(f*((run?40:0)+15*sin(phase+l*.006)))
        }
        if(l<0||r<0||l>=sw||r>=sh)continue
        const color=tex[r*sw+l]
        if(color)img[j*W+k]=color
      }
    }
  }
  function dot(x,y,color,r=0) {
    for(let j=-r;j<=r;j++)for(let k=-r;k<=r;k++)
      if(j*j+k*k<=r*r+.3*r && x+k>=0 && x+k<W && y+j>=0 && y+j<H)
        img[(y+j)*W+x+k]=color
  }
  function line([x,y],[u,v],color,r) {
    const n=Math.ceil(hypot(u-x,v-y)*scale)+1
    for(let i=0;i<=n;i++)dot(px(x+(u-x)*i/n),py(y+(v-y)*i/n),color,r)
  }
  const ink=0x2b203cff, blue=0x323064ff, pearl=0xeee4eaff, shade=0xb9a5c3ff, gold=0xffdd93ff
  // Two-bone IK. A planted boot stays horizontal during the support phase.
  function leg(right) {
    const [hip,knee,ankle]=right?[[660,714],[754,819],[751,1024]]:[[493,740],[421,881],[361,1024]]
    const target=run?trunk(right?593:567,716):trunk(...hip)
    const [x,y]=target
    const ph=phase+(right?0:PI), lift=Math.max(0,-sin(ph))
    let foot=ankle, roll=0
    if(run) {
      foot=[569+212*cos(ph)-52*lift,1024-177*lift-28*Math.max(0,bounce)]
      roll=.85*lift*(1-.52*cos(ph))
    } else if(air) {
      const f=up?ease(t):1-ease(t)
      foot=right?[812-24*f,932-75*f]:[286+74*f,916-56*f]
      roll=right?.32-.42*f:.84-.26*f
    }
    const dx=foot[0]-x,dy=foot[1]-y,len=hypot(dx,dy)
    const l=hypot(hip[0]-knee[0],hip[1]-knee[1]), h=hypot(ankle[0]-knee[0],ankle[1]-knee[1])
    const baseAngle=atan2(dy,dx)-acos(Math.max(-1,Math.min(1,(l*l+len*len-h*h)/(2*l*len))))
    const joint=[x+cos(baseAngle)*l,y+sin(baseAngle)*l]
    const upper=pose(hip,target,baseAngle-atan2(knee[1]-hip[1],knee[0]-hip[0]))
    const lowerAngle=atan2(foot[1]-joint[1],foot[0]-joint[0])-atan2(ankle[1]-knee[1],ankle[0]-knee[0])
    const lower=pose(ankle,foot,lowerAngle)
    const side=right?'R':'L'
    const center=lower(...knee)
    for(const [color,r] of [[ink,6],[shade,5],[pearl,4]]) {
      line(target,joint,color,r)
      line(joint,center,color,r)
    }
    line(lower(ankle[0],1001),foot,ink,6)
    line(lower(ankle[0],1001),foot,shade,4)
    draw('leg'+side,upper)
    draw('boot'+side,lower)
    draw('foot'+side,pose(ankle,foot,roll))
  }
  leg(false)
  leg(true)
  draw('body',trunk,true)
  line(trunk(610,356),head(626,301),ink,4)
  draw('head',head)
  if(nap>.5||(!run&&!air&&i%24===17)) {
    const skin=0xffded4ff
    for(let j=257;j<288;j+=4) line(head(652,j),head(681,j),skin,1)
    line(head(650,268),head(661,276),ink,1)
    line(head(661,276),head(676,276),ink,1)
    line(head(676,276),head(686,270),ink,1)
  }
  const elbow=trunk(748,511)
  const swing=clip==='Slash'&&!bare
  const armAngle=swing?[-.45,-.98,-1,-.53,.04,.34,.18,.05][i]:tilt-(run?.34+.38*sin(phase):up?.59:down?.29:inspect*.91)+.03*wave
  const windup=Math.sin(Math.PI*ease(i/15))
  const reach=clip==='Slash'? -1.12*ease(i/5)+1.47*ease((i-5)/5)-.35*ease((i-10)/5):
    clip==='Invoke'?-1.42*windup:clip==='Loose'?-.83*windup:armAngle
  const arm=pose([748,511],elbow,bare?reach:armAngle)
  const grip=arm(872,635)
  const bladeAngle=swing?[-.97,-1.96,-1.75,-.94,-.29,.35,.18,.06][i]:run?-.24+.17*sin(phase):up?-.67:down?.12:nap*.41-inspect*(.98+.15*wave)+.018*wave
  const sword=pose([872,635],grip,bladeAngle)
  line(elbow,arm(779,543),ink,5)
  line(elbow,arm(779,543),0xffd7c6ff,3)
  line(arm(824,585),grip,ink,5)
  line(arm(824,585),grip,shade,3)
  draw('arm',arm)
  if(!bare) draw('blade',sword)
  else {
    sockets.push([px(grip[0])-W/2,py(grip[1])-H/2])
    for(const [color,r] of [[ink,6],[0x594360ff,4],[0x947591ff,2]]) dot(px(grip[0]),py(grip[1]),color,r)
  }
  const wrist=trunk(472,495)
  const a=run?.62*sin(phase):air?.49:0
  const hand=trunk(485-32*hat-90*a,521-248*hat-28*Math.abs(a))
  const glove=pose([485,521],hand,tilt+hat*1.86+a)
  if(hat||a) {
    const forearm=trunk(428-42*hat,508-98*hat)
    line(wrist,forearm,ink,6)
    line(forearm,hand,ink,6)
    line(wrist,forearm,blue,4)
    line(forearm,hand,shade,4)
    line(forearm,hand,pearl,2)
    if(hat>.45) {
      for(const [d,color] of [[64,ink],[56,gold],[44,pearl],[33,shade]]) {
        line([hand[0]-30,hand[1]+d-12],[hand[0]+20,hand[1]+d+11],color,1)
      }
    }
  }
  draw('glove',glove)
  if(!bare&&inspect>.95) {
    const q=clamp((i-11)/24),r=round(8*sin(PI*q)**2)
    const [x,y]=sword(954+414*q,670+160*q)
    for(let j=-r;j<=r;j++) {
      dot(px(x)+j,py(y),0xffffffff)
      dot(px(x),py(y)+j,0xfffccfff)
    }
    dot(px(x),py(y),0xffffffff,round(r*.31))
  }
  if(nap>.92)for(let j=0;j<2;j++){
    const q=(t*2+j*.5)%1,z=round(3+q*3),x=px(798+122*q),y=py(284-157*q)
    for(let k=0;k<=z;k++){
      dot(x+k,y,pearl);dot(x+k,y+z,pearl);dot(x+z-k,y+k,pearl)
    }
  }
  return img
}
// Eight hand-pixelled game icons. The thorn beast occupies slot zero.
function castleIcons() {
  const sheet=new Uint32Array(256*32)
  const ink=0x170f28ff,shade=0x503366ff,lilac=0xab86caff,vine=0x1e494fff,leaf=0x40aaa0ff
  const white=0xfff7dfff,gold=0xf1b453ff,copper=0x9c543eff,red=0xda375bff,pink=0xff8590ff,light=0xadeaf5ff
  const blue=0x3991d4ff,navy=0x2f416fff
  let slot=0
  function d(x,y,c,r=0){
    for(let a=-r;a<=r;a++)for(let b=-r;b<=r;b++) if(a*a+b*b<=r*r+r*.4&&x+a>=0&&x+a<32&&y+b>=0&&y+b<32)
      sheet[(y+b)*256+32*slot+x+a]=c
  }
  function l(x,y,u,v,c,r=0) {
    const n=Math.max(1,Math.abs(u-x),Math.abs(v-y))
    for(let i=0;i<=n;i++)d(round(x+(u-x)*i/n),round(y+(v-y)*i/n),c,r)
  }
  function gem(x,y,r,c,h) {
    for(let j=-r;j<=r;j++)for(let k=-r;k<=r;k++){
      const dist=Math.abs(j)+Math.abs(k)
      if(dist<=r)d(x+j,y+k,dist===r?ink:dist===r-1?gold:j+k<0?h:c)
    }
    d(x-1,y-1,white)
  }
  for(const [x,y] of [[1,5],[10,2],[20,2],[30,6],[2,23],[29,25],[8,30],[22,30]]){
    l(x,y,15,16,ink,1);l(round((x+15)/2),round((y+16)/2),15,16,vine,3)
    l(x,y,15,16,leaf)
  }
  for(const [x,y,r,c] of [[16,17,12,ink],[16,17,10,vine],[15,15,9,leaf],[16,16,8,ink],[16,16,6,shade]])d(x,y,c,r)
  for(const x of [10,16,22]){l(x-1,9,x,13,ink,2);l(x-1,9,x,13,lilac)}
  l(10,17,21,17,ink,3);l(11,17,21,17,red,1);d(16,17,pink,3);l(16,14,16,20,ink);d(15,16,white)
  for(const x of [6,22]){l(x,28,x+4,28,ink,2);l(x,27,x+4,27,vine)}
  slot=1
  d(16,20,ink,10);d(16,20,light,8);d(16,20,navy,7)
  for(let y=17;y<=27;y++)for(let x=9;x<=23;x++)if(hypot(x-16,y-20)<7.5)d(x,y,y<19?pink:red)
  l(16,7,16,11,ink,4);l(16,7,16,11,light,2);l(11,6,21,6,ink,2);l(11,6,21,6,gold,1)
  l(12,14,10,18,white);l(13,26,18,26,pink);l(16,18,16,24,white);l(13,21,19,21,white)
  slot=2
  for(let j=0;j<5;j++){
    l(11+j*2,8,6+j*2,22,ink,4);l(11+j*2,8,6+j*2,22,j%2?copper:gold,2)
  }
  for(const [x,y] of [[9,5],[3,22]]){l(x,y,x+14,y+5,ink,2);l(x,y,x+14,y+5,lilac)}
  l(17,22,27,14,gold);l(27,14,28,22,white)
  slot=3
  d(16,16,ink,13);d(16,16,gold,11);d(16,16,copper,9);d(16,16,navy,8);gem(16,16,7,blue,light)
  for(const x of [5,27])d(x,16,white,1)
  slot=4
  l(5,27,25,7,ink,4);l(11,21,26,6,light,2);l(12,20,27,5,white);l(13,21,26,8,blue)
  l(4,15,16,27,ink,2);l(4,15,16,27,gold,1);gem(10,21,4,blue,white);d(4,27,gold,2)
  slot=5
  gem(16,16,14,navy,blue);gem(16,16,9,blue,light)
  l(16,6,16,25,white);l(10,16,22,16,white)
  slot=6
  for(const [c,r] of [[ink,2],[gold,1]]){
    l(11,8,24,5,c,r);l(11,11,24,8,c,r);l(11,8,11,22,c,r);l(24,6,24,19,c,r)
    d(8,23,c,r+3);d(21,20,c,r+3)
  }
  d(7,22,white,1);d(20,19,white,1)
  slot=7
  for(const [c,r] of [[ink,3],[copper,1]]){l(6,28,25,24,c,r);l(6,24,25,28,c,r)}
  for(const [x,y,r] of [[13,4,2],[15,10,4],[12,17,6],[20,17,5],[23,12,2]]){
    d(x,y,red,r+1);d(x,y,gold,r)
  }
  d(16,19,white,4);l(16,18,17,12,white,1)
  png('source_art/Phoebe/T_CastleBits.png',256,32,sheet)
}
if(process.argv.includes('--combat')){
  const slash=new Uint32Array(8*W*H)
  for(let i=0;i<8;i++){
    const img=render('Slash',i,8)
    for(let j=0;j<H;j++)slash.set(img.subarray(j*W,(j+1)*W),(j*8+i)*W)
  }
  png(base+'/T_Phoebe_Slash.png',W*8,H,slash)
  castleIcons()
  process.exit(0)
}
if(process.argv.includes('--armory')){
  const atlas=new Uint32Array(16*W*16*H)
  let at=0
  for(const [clip,[n]] of Object.entries({...clips,Slash:[16],Invoke:[16],Loose:[16]})){
    console.log(clip,at,n)
    for(let i=0;i<n;i++,at++){
      const img=render(clip,i,n,true)
      for(let y=0;y<H;y++)
        atlas.set(img.subarray(y*W,(y+1)*W),((at>>4)*H+y)*16*W+(at%16)*W)
    }
  }
  if(at!==248) throw Error('Update socket table')
  png(base+'/T_ArmoryRig.png',16*W,16*H,atlas)
  fs.writeFileSync('LostScore/LostScore/Source/LostScore/Grip.inl','// Generated by animate_phoebe.cjs --armory\n'+sockets.map((v,i)=>'{'+v+'},'+(i%8===7?'\n':'')).join(''))
  process.exit(0)
}
const frames={}
for(const [name,[n]] of Object.entries(clips)) {
  const atlas=new Uint32Array(8*W*H*(n/8))
  frames[name]=[]
  let margin=H
  for(let i=0;i<n;i++){
    const img=render(name,i,n)
    frames[name].push(img)
    for(let j=0;j<H;j++) {
      atlas.set(img.subarray(j*W,(j+1)*W),((i>>3)*H+j)*8*W+(i%8)*W)
      for(let k=0;k<W;k++) if(img[j*W+k])margin=Math.min(margin,k,j,W-k-1,H-j-1)
    }
  }
  console.log(name,n,'frames, margin',margin)
  png(base+'/T_Phoebe_'+name+'.png',8*W,H*n/8,atlas)
}
const w=W*3,h=H*2
function board(tick) {
  const board=new Uint32Array(w*h)
  const jump=tick%32
  for(const [j,name] of ['Idle','Run',jump<10?'Rise':jump<20?'Fall':'Idle','Nap','Hat','Polish'].entries()){
    const [n,fps]=clips[name]
    const index=j===2&&jump<20?Math.floor((jump%10)*.8):Math.floor(tick*fps/24)%n
    const img=frames[name][index]
    const lift=j===2&&jump<20?round(16*sin(jump*PI/20)):0
    for(let y=0;y<H;y++)for(let x=0;x<W;x++){
      const bg=y===floor+1?0x837591ff:y>floor?0x272039ff:0x393453ff
      const shade=y>floor&&y<floor+6&&Math.abs(x-W/2)<54?0x1f1c32ff:bg
      board[(Math.floor(j/3)*H+y)*w+j%3*W+x]=img[(y+lift)*W+x]||shade
    }
  }
  return board
}
png('docs/Phoebe.png',w,h,board(40))
if(process.argv.includes('--preview')){
  const data=Buffer.alloc(w*h*3*96)
  for(let tick=0;tick<96;tick++) {
    const pixels=board(tick)
    for(let i=0;i<pixels.length;i++)data.writeUIntBE(pixels[i]>>>8,(tick*w*h+i)*3,3)
  }
  ffmpeg(['-f','rawvideo','-pix_fmt','rgb24','-s',w+'x'+h,'-r','24','-i','pipe:0',
    '-filter_complex','split[x][y];[x]palettegen[p];[y][p]paletteuse=dither=none','-loop','0','-y','docs/Phoebe.gif'],data)
}
