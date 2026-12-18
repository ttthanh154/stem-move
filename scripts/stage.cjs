// Fixed vector materials for the game. Run from the project directory.
const { Resvg }=require('@resvg/resvg-js')
const fs=require('fs')
function draw(name,w,h,body,zoom=1){
 const svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+w+'" height="'+h+'" viewBox="0 0 '+w+' '+h+'">'+body+'</svg>'
 const image=new Resvg(svg,{fitTo:{mode:'zoom',value:zoom},font:{loadSystemFonts:false,fontFiles:['scripts/Fast.ttf','assets/fonts/Heavy.ttf']}})
 fs.writeFileSync('assets/art/'+name+'.png',image.render().asPng())
}
const repeat=(n,f)=>Array.from({length:n},(_,i)=>f(i)).join('')
let seed=623
const rnd=()=>((seed=Math.imul(1664525,seed)+1013904223>>>0)/4294967296)
const rect=(x,y,w,h,c,a=1)=>'<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" fill="'+c+'" opacity="'+a+'"/>'
const path=(d,c,a=1)=>'<path d="'+d+'" fill="'+c+'" opacity="'+a+'"/>'
const line=(d,c,w,a=1)=>'<path d="'+d+'" fill="none" stroke="'+c+'" stroke-width="'+w+'" opacity="'+a+'"/>'
const oval=(x,y,w,h,c,a=1)=>'<ellipse cx="'+x+'" cy="'+y+'" rx="'+w+'" ry="'+h+'" fill="'+c+'" opacity="'+a+'"/>'
const grad=(id,colors,hor=false)=>'<linearGradient id="'+id+'" x2="'+(hor?1:0)+'" y2="'+(hor?0:1)+'">'+colors.map((c,i)=>'<stop offset="'+i/(colors.length-1)+'" stop-color="'+c+'"/>').join('')+'</linearGradient>'
const glow=(id,c)=>'<radialGradient id="'+id+'"><stop stop-color="'+c+'"/><stop offset=".39" stop-color="'+c+'" stop-opacity=".54"/><stop offset="1" stop-color="'+c+'" stop-opacity="0"/></radialGradient>'
const star=(x,y,r)=>'<g transform="translate('+x+' '+y+') scale('+r+')">'+path('M0 -20Q1 -1 27 0Q1 1 0 20Q-1 1 -27 0Q-1 -1 0 -20','white')+'</g>'
let title='<defs>'+grad('ice',['#fff','#f5ffff','#c2f8ff','#60daff'])+grad('gold',['#fffeab','#ffec40','#ffc211','#ff8c00'])+'</defs>'
title+='<g transform="rotate(-5 300 154)">'+path('M14 80 H231 L166 134 H1 L85 107 H8 L74 88','#16e5ff')+
 path('M380 174 L597 154 L544 275 H285Z','#096bff')
for(let i=0;i<2;i++)title+='<g transform="translate('+(461+49*i)+' 55) skewX(-9)">'+path('M0 0 L44 0 L76 48 L44 96 H0 L32 48Z','#062075')+path('M4 3 H32 L62 46 L32 89 H4 L34 46Z',i?'#30e6ff':'#fff')+'</g>'
for(const [text,x,y,size,fill,edge] of [['XE ĐUA',72,131,121,'ice','#058aff'],['“THÔNG THÁI”',18,265,90,'gold','#dc5500']]){
 title+='<g font-family="Exo 2" font-style="italic" font-weight="900" font-size="'+size+'" letter-spacing="-4" stroke-linejoin="round">'+
 [[16,28,'#01082c'],[5,27,'#032a83'],[0,23,'#03205d'],[0,8,edge],[0,1,'url(#'+fill+')']].map(([dy,w,c])=>'<text x="'+x+'" y="'+(y+dy)+'" fill="'+c+'" stroke="'+c+'" stroke-width="'+w+'">'+text+'</text>').join('')+'</g>'
}
title+=star(172,36,.95)+star(407,143,.72)+'</g>'
draw('move',612,322,title,1.7)
let defs=grad('sky',['#030c33','#07277a','#1643c0','#020e37'])+grad('deck',['#135de8','#0d3197','#050e39','#010724'])+
 grad('night',['#03082b','#071652','#0d3bc7'],true)+glow('blue','#008aff')+glow('ice','#16fcff')+glow('pink','#bc28ff')+glow('light','#fff')
let bg=rect(0,0,1600,900,'url(#night)')+oval(1373,513,692,791,'url(#pink)',.89)+oval(991,375,644,536,'url(#blue)')+oval(1085,393,405,439,'url(#ice)',.65)
bg+=repeat(470,()=>oval(rnd()*1600,rnd()*601,rnd()*1.8,.34+rnd()*1.4,'#bdebff',rnd()*.63))
for(let i=0;i<39;i++){
 const x=rnd()*1700,y=550+rnd()*490
 bg+=line('M'+x+' '+y+' l'+(x-1120)*1.93+' -1020',i%2?'#aafbff':'#c0b2ff',rnd()*5,rnd()*.073)
}
for(let j=0;j<2;j++){
 let x=0
 while(x<1600){
   let w=20+rnd()*70,h=35+rnd()*157*(1+Math.abs(x-1170)/750),y=651-h-j*49
   let towers=rect(x,y,w,660-y,'#05124c')+rect(x,y,w*.18,660-y,'#1049ac')+rect(x,y,w,2,'#2adcff')
   if(rnd()>.49)towers+=rect(x+w*.48,y-30,2,30,'#679dea')+oval(x+w*.48,y-31,2,2,'#fa65fa')
   for(let a=x+6;a<x+w-5;a+=9) for(let b=y+8;b<640;b+=11)
     if(rnd()>.47)towers+=rect(a,b,4,3,rnd()>.4?'#00e3ff':'#bc84ff',.25+.75*rnd())
   bg+='<g opacity="'+(j?.18:.52)+'">'+towers+'</g>';x+=w+2
 }
}
bg+=rect(0,626,1600,274,'url(#deck)')+oval(1130,632,794,175,'url(#pink)',.62)+oval(916,660,420,135,'url(#ice)',.48)
for(let i=-15;i<11;i++)bg+=line('M'+(1120+i*59)+' 626 L'+(1120+i*247)+' 913','#70caff',1.7,.37)
for(let i=0;i<14;i++)bg+=rect(0,627+i*i*2.2,1600,1.6,'#6adaff',.21)
for(let i=0;i<5;i++){
 let d='M-6 '+(302+27*i)+' Q1210 '+(940+i*13)+' 1610 '+(332+26*i)
 bg+=line(d,'#177fff',18,.24)+line(d,i%2?'#b466ff':'#04fbff',4,.71)+line(d,'#fff',1,.8)
}
bg+=oval(1123,627,810,16,'url(#ice)',.85)+oval(1123,628,715,3,'url(#light)')
defs+='<linearGradient id="shade"><stop stop-color="#030827" stop-opacity=".99"/><stop offset=".35" stop-color="#031040" stop-opacity=".9"/><stop offset=".64" stop-color="#071453" stop-opacity="0"/></linearGradient>'
bg+=rect(0,0,1600,900,'url(#shade)')+oval(313,189,488,360,'url(#blue)',.32)
draw('arena',1600,900,'<defs>'+defs+'</defs>'+bg)
