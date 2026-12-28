// Pixel silhouettes for held weapons and guardian effigies. All coordinates
// in a 192 x 256 cell, grip at (96,160). No external artwork or fonts.
const fs=require('node:fs'),z=require('node:zlib')
const file='source_art/Phoebe/T_Reliquary.png'
const W=192*11,H=512,b=Buffer.alloc((W*4+1)*H)
const {round,sin,cos,hypot,PI}=Math
const ink=0x161328,shadow=0x483454,metal=0xa56b48,gold=0xffc461,hi=0xfff4cb,white=0xf7ffff
const tones=[0x93b2ff,0xffbf47,0x5cf4b5,0xff672d,0x52c6ff,0x96faff,0xdd8cff,0xff9adf,0xff163d,0x9652ff,0xffdc86]
let k=0,dy=0,C,L,D
function mix(a,f){return ((a>>16)*f<<16)|(((a>>8)&255)*f<<8)|((a&255)*f|0)}
function dot(x,y,c,r=0,alpha=255){
 for(let i=-r;i<=r;i++)for(let j=-r;j<=r;j++){
   const u=96+round(x)+i,v=round(y)+j
   if(i*i+j*j>r*r+r*.42||u<0||u>=192||v<0||v>=256)continue
   b.writeUInt32BE((c*256+alpha)>>>0,1+(v+dy)*(4*W+1)+4*(u+192*k))
 }
}
function l(x,y,a,h,c,r=0){
 const n=Math.ceil(hypot(x-a,y-h))||1
 for(let i=0;i<=n;i++)dot(x+(a-x)*i/n,y+(h-y)*i/n,c,r)
}
function ring(x,y,r,c,w=0,a=0,end=2*PI){
 for(let i=a;i<=end;i+=.45/r)dot(x+r*cos(i),y+r*sin(i),c,w)
}
function poly(c,...v){
 for(let y=0;y<256;y++){
   let hits=[]
   for(let i=0;i<v.length;i+=2){
     let j=(i+2)%v.length
     if((v[i+1]>y)!=(v[j+1]>y))hits.push(v[i]+(y-v[i+1])*(v[j]-v[i])/(v[j+1]-v[i+1]))
   }
   hits.sort((a,b)=>a-b)
   for(let i=0;i<hits.length;i+=2)l(hits[i],y,hits[i+1],y,c)
 }
}
function gem(x,y,r,t=C){
 for(const [w,c] of [[r+3,ink],[r+2,gold],[r,mix(t,.53)],[r*.73,t]])poly(c,x,y-w*1.4,x+w,y,x,y+w*1.4,x-w,y)
 poly(white,x-r*.6,y,x,y-r,x,y)
 l(x,y+r*.5,x+r*.55,y,hi)
}
function star(x,y,r,c=hi){
 for(const s of [-1,1])poly(c,x,y-r*s,x+r*.22,y-2*s,x+r*.76,y,x-r*.76,y,x-r*.22,y-2*s)
 dot(x,y,white,1)
}
function bar(x,y,a,h,w=3){
 for(const [r,c] of [[w+1,ink],[w,metal],[w-1,gold],[0,hi]])l(x,y,a,h,c,r)
}
function pinion(x,y,s,h,f=1){
 for(let i=4;i>=0;i--){
   let u=x+s*(h-5*i),v=y-f*(h-i*8)
   poly(ink,x,y+8,x+s*7,y-14,u,v,u-s*4,v+16,x+s*9,y+10)
   poly(i%2?L:gold,x,y+4,x+s*8,y-12,u-s,v+3,u-s*6,v+15,x+s*8,y+8)
   poly(i%2?white:hi,x+s*5,y-6,u-s,v+2,x+s*9,y-4)
   l(x,y+6,u-s*6,v+14,D)
 }
}
for(k=0;k<11;k++){
 dy=0;C=tones[k];L=mix(C,.72);D=mix(C,.31)
 const dark=k===8||k===9
 const sides=[-1,1]
 if([0,5,8].includes(k)){
   let w=k===0?8:k===5?14:19
   poly(ink,0,5,w,47,w-2,105,w+4,131,0,150,-w-4,131,-w+2,105,-w,47)
   for(const s of sides){
     poly(s<0?white:L,0,9,(w-2)*s,49,(w-4)*s,110,(w+1)*s,130,0,142)
     poly(dark?ink:s>0?D:C,0,21,(w-5)*s,55,(w-6)*s,109,0,137)
     l(0,22,0,144,white)
     if(k)for(let j=0;j<3;j++){
       let y=65+j*20
       poly(dark?shadow:white,s*3,y+24,s*(w+7),y-9,s*w,y+16,s*4,y+27)
       l(s*3,y+24,s*(w+7),y-9,C,1)
     }
     if(k)pinion(4*s,135,s,38)
     bar(0,138,s*29,132,3)
     bar(s*29,132,s*35,122,2)
   }
   bar(0,139,0,184,4)
   l(0,150,0,175,shadow,3)
   for(let i=0;i<5;i++)l(-3,152+i*5,3,155+i*5,metal)
   gem(0,137,7);gem(0,185,4)
   if(k===5)for(let j=0;j<3;j++)gem(0,75+j*16,3)
   if(k===8){ring(0,113,14,metal,1);gem(0,113,10);star(0,113,8)}
 }else if(k===2){
   for(const s of sides){
     for(let i=1;i<=76;i++){
       const x=round(14*sin(i*.061)-i*.28)
       dot(x,160+s*i,ink,5);dot(x+1,160+s*i,metal,4);dot(x+2,160+s*i,gold,3);dot(x+3,160+s*i,white)
     }
     for(let j=0;j<4;j++){
       const y=160+s*(33+j*8)
       poly(D,6,y,37-j*3,y-28*s,24-j*3,y-7*s,10,y+7*s)
       l(8,y,34-j*3,y-25*s,C,1)
     }
     l(-35,160+s*75,-51,160,C)
     gem(-35,160+s*75,3);gem(7,160+s*24,5)
   }
   bar(0,141,0,179,3);l(-50,160,75,160,hi,1);gem(74,160,5)
 }else if(k===6){
   for(const r of [34,43,47,62])ring(0,114,r,r===43?C:gold,1)
   for(let j=0;j<8;j++){
     const a=j*PI/4
     const p=(r,b)=>[r*cos(a+b),114+r*sin(a+b)]
     poly(ink,...p(45,0),...p(80,.65),...p(53,.54),...p(38,.7))
     poly(L,...p(47,.03),...p(77,.62),...p(52,.5),...p(41,.63))
     l(...p(47,0),...p(77,.62),white,1)
     gem(...p(43,0),4)
   }
   star(0,114,21,C)
 }else{
   bar(0,60,0,226,4);l(0,62,0,224,D,2);l(-1,60,-1,224,C)
   for(const y of [91,126,136,182,192,211])bar(-4,y,4,y,2)
   gem(0,226,4)
   if(k===1){
     for(const s of sides){pinion(8*s,71,s,41);gem(34*s,66,3)}
     for(const r of [20,25,31])ring(0,48,r,r===25?hi:gold,1)
     for(let j=0;j<12;j++)star(cos(j*PI/6)*31,48+sin(j*PI/6)*31,j%3?4:10)
     dot(0,48,D,16);gem(0,48,12);star(0,48,12);gem(0,89,5)
   }
   if(k===3){
     for(const s of sides){
       poly(s<0?white:C,0,2,s*13,57,s*6,50,s*14,74,0,96)
       poly(D,0,19,s*5,60,0,78)
       bar(0,81,s*22,57,2);bar(s*22,57,s*19,37,2)
       poly(s>0?L:C,0,89,s*31,105,s*29,126,s*45,141,s*19,130,s*18,112)
     }
     gem(0,78,6)
   }
   if(k===4){
     for(const s of sides){
       ring(0,51,39,gold,1)
       poly(D,0,28,s*19,42,s*21,65,s*32,78,0,80)
       poly(L,0,31,s*15,43,s*18,66,s*24,74,0,74)
       l(s*5,34,s*9,69,white,1)
       pinion(17*s,51,s,34)
       bar(0,77,s*31,77,3)
       gem(s*30,88,4)
     }
     gem(0,24,7);gem(0,86,6);star(0,57,11)
   }
   if(k===7){
     for(const s of sides){
       for(let j=0;j<4;j++)l(s*(4+j*6),45-j*3,s*(4+j*6),92-j*6,hi)
       bar(0,100,s*33,66);bar(s*33,66,s*32,22);bar(s*32,22,0,48)
       pinion(30*s,48,s,38)
       gem(32*s,22,6)
     }
     gem(0,48,6);gem(0,99,7)
   }
   if(k===9){
     poly(ink,-27,20,9,16,49,37,77,72,86,124,64,84,39,66,9,57,-33,74)
     poly(L,-22,24,10,20,49,42,74,73,84,117,63,80,35,60,7,53,-29,70)
     poly(ink,-22,24,8,26,43,43,70,72,77,95,58,72,33,55,7,49,-29,70)
     for(let i=0;i<5;i++)star(8+i*12,35+i*i*1.6,5,C)
     ring(0,44,23,gold,1);gem(0,44,11)
   }
   if(k===10){
     for(const s of sides){
       poly(ink,0,26,52*s,17,64*s,30,64*s,75,52*s,87,0,72)
       poly(metal,0,32,50*s,22,59*s,33,59*s,72,51*s,82,0,67)
       poly(D,0,38,42*s,32,42*s,71,0,62)
       for(let i=0;i<3;i++)bar(s*(24+i*12),31-i*3,s*(24+i*12),67+i*3,2)
       star(58*s,52,7)
     }
     ring(0,52,22,hi,2);gem(0,52,14);star(0,52,16)
   }
 }
 // Guardian masks, mantles and segmented plate.
 dy=256
 if(!k){
   for(let y=0;y<192;y++)for(let x=-96;x<96;x++){
     const d=hypot(x,y-96)/96
     if(d<1)dot(x,y,white,0,round(255*(1-d)**3))
   }
   continue
 }
 const trim=dark?0xb178a6:gold
 for(const s of sides){
   for(let j=0;j<5;j++){
     const a=s*(18+16*j),v=238-5*j-10*((j+k)%3)
     poly(ink,0,74,s*41,70,a,v,0,212)
     poly(D,0,80,s*35,74,a-s*4,v-9,0,201)
     l(s*26,76,a,v,metal,1)
     l(s*24,89,a-s*4,v-9,C)
   }
   for(let j=0;j<5;j++){
     let x=(87-j*5)*s,y=16+j*10+10*(k%3)
     poly(ink,0,136,s*31,80,x,y,x-s*4,y+33,s*49,119)
     poly(j%2?D:shadow,s*26,111,s*33,82,x-s*3,y+6,x-s*7,y+29,s*47,116)
     l(s*27,109,x-s*3,y+6,trim)
   }
   for(let j=0;j<6;j++){
     const y=174-j*13
     poly(ink,0,y-20,s*(22+j*3),y-29,s*15,y+2,0,y+18)
     poly(shadow,0,y-17,s*(19+j*3),y-25,s*12,y,0,y+14)
     l(0,y+14,s*(21+j*2),y-21,j%2?metal:trim,1)
   }
   for(let j=0;j<4;j++){
     dot(s*(40+j*5),99+j*10,ink,14)
     ring(s*(40+j*5),99+j*10,11,metal,1)
   }
   for(let j=2;j>=0;j--){
     const y=76+12*j
     poly(ink,s*14,y-9,s*45,y-12,s*(68-j*3),y+14,s*24,y+7)
     poly(j%2?D:shadow,s*23,y-8,s*43,y-10,s*(65-j*3),y+11,s*24,y+5)
     l(s*24,y+5,s*(65-j*3),y+11,trim,1)
   }
   gem(s*43,84,6);gem(s*57,139,7)
   if(k%2)pinion(15*s,56,s,39)
   else for(let j=0;j<3;j++)bar(s*14,56,s*(25+j*10),8+j*7,2)
   poly(ink,0,26,s*22,39,s*18,68,0,86)
   poly(s<0?shadow:D,0,28,s*20,42,s*14,66,0,81)
   l(0,80,17*s,62,trim,1)
   l(s*4,57,s*17,50,C,2)
   l(s*6,57,s*15,52,white)
   bar(0,50,s*24,28,2)
 }
 gem(0,31,7);gem(0,110,12);star(0,110,12)
 for(let j=0;j<3;j++)star(0,144+j*13,6,C)
}
function word(v){const buf=Buffer.alloc(4);buf.writeUInt32BE(v);return buf}
function chunk(tag,data){
 const body=Buffer.concat([Buffer.from(tag),data])
 return Buffer.concat([word(data.length),body,word(z.crc32(body))])
}
fs.writeFileSync(file,Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',Buffer.concat([word(W),word(H),Buffer.from([8,6,0,0,0])])),chunk('IDAT',z.deflateSync(b)),chunk('IEND',Buffer.alloc(0))]))
