// The wordmark is drawn as outlines. All the motion curves are concentric
// sweeps, inspired by the markings around the bend of a running track.
const { Resvg } = require('@resvg/resvg-js')
const fs = require('node:fs')
function write(name,width,height,body) {
 const root='<svg xmlns="http://www.w3.org/2000/svg" width="'+width+'" height="'+height+'" viewBox="0 0 '+width+' '+height+'">'+body+'</svg>'
 fs.writeFileSync('assets/art/'+name+'.png',new Resvg(root).render().asPng())
}
const seq=(n,f)=>Array.from({length:n},(_,i)=>f(i)).join('')
const path=(d,fill,opacity=1)=>'<path d="'+d+'" fill="'+fill+'" opacity="'+opacity+'" fill-rule="evenodd"/>'
const line=(d,c,w=1,opacity=1)=>'<path d="'+d+'" fill="none" stroke="'+c+'" stroke-width="'+w+'" opacity="'+opacity+'"/>'
const circle=(x,y,r,fill,a=1)=>'<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+fill+'" opacity="'+a+'"/>'
const mat=(t,body)=>'<g transform="'+t+'">'+body+'</g>'
const stops=(colors)=>colors.map((color,i)=>'<stop offset="'+i/(colors.length-1)+'" stop-color="'+color.split(' ')[0]+'" stop-opacity="'+(color.split(' ')[1]||1)+'"/>').join('')
const radial=(id,...c)=>'<radialGradient id="'+id+'">'+stops(c)+'</radialGradient>'
const grad=(id,x,y,...c)=>'<linearGradient id="'+id+'" x2="'+x+'" y2="'+y+'">'+stops(c)+'</linearGradient>'
const lime='#d1ff38',ice='#eaf3ff',white='#fdfdfd'
// Custom two-line stencil, both lines cover the same measure.
const S='M123 0H37C11 0 1 11 1 34C1 51 9 60 30 62L78 66Q85 66 85 71Q85 76 77 76H1V102H83C111 102 123 92 123 68C123 49 114 43 94 41L46 36Q39 36 39 31Q39 26 46 26H123Z'
const T='M0 0H116V29H77V102H39V29H0Z'
const E='M0 0H108V26H37V39H101V62H37V76H108V102H0Z'
const M='M0 0H48L73 50L98 0H146V102H110V49L85 97H61L36 49V102H0Z'
const O='M52 0H74Q126 0 126 46V56Q126 102 74 102H52Q0 102 0 56V46Q0 0 52 0ZM55 28Q38 28 38 46V56Q38 74 55 74H71Q88 74 88 56V46Q88 28 71 28Z'
const V='M0 0H42L67 69L92 0H134L90 102H44Z'
function word(chars,color){return chars.map(([x,d])=>mat('translate('+x+' 0)',path(d,color))).join('')}
let mark=word([[0,S],[129,T],[251,E],[367,M]],white)
mark+=mat('translate(0 111) scale(.9643 1)',word([[0,M],[154,O],[281,V],[424,E]],lime))
write('wordmark',1450,555,mat('translate(111 10) scale(2.5) skewX(-11)',mark))
const defs='<defs>'+grad('ground',1,.3,'#070b16','#0a1023','#111b47')+
 radial('blue','#5469ff','#284bfe .85','#2e40ff .45','#1627bb 0')+
 radial('shade','#070b18','#070b18 .98','#070b18 .77','#070b18 0')+
 grad('rail',.6,.8,'#0a185d','#173ad8','#4c5fff','#4a52ff','#182388')+
 grad('surface',.95,.1,'#060d21','#122065','#343ed6','#1a34a3')+
 grad('spark',1,0,'#82a3ff 0','#96bfff','#c2e1ff')+
 grad('track',.5,.7,'#293df0','#3848fe','#1129b4')+
 grad('bottom',0,1,'#030815 0','#04091c .78')+
 grad('glints',.6,.4,'#caff4a','#b3fd12','#71f331')+'</defs>'
let base=defs+path('M0 0H1600V900H0Z','url(#ground)')
base+=circle(1282,391,774,'url(#blue)')
// A banked bend, continuing past the edge of the illustration.
base+=path('M1417 -20H1830V926H72Q1095 544 1417 -20','url(#surface)')
const bend=(s)=>'M'+(-120+s*136)+' 996 Q'+(976+s*77)+' '+(580+s*22)+' '+(1354+s*87)+' -38'
base+=line(bend(1.25),'url(#rail)',118)
base+=line(bend(3.33),'url(#track)',272)
for(let i=0;i<11;i++)base+=line(bend(.1+i*.72),ice,i%3==1?2:1,i%3==1?.36:.21)
base+=line(bend(7.50),'#5777ff',8,.76)
base+=line(bend(8.60),'#3947e2',173,.66)
base+=line(bend(10.1),'#7084ff',6,.53)
base+=path('M0 686H1600V904H0Z','url(#bottom)')
base+=mat('translate(-465 -76) scale(1.57 1.3)',circle(390,366,448,'url(#shade)'))
// Screen print on the high side of the bend.
for(let j=0;j<46;j++)for(let i=0;i<76;i++){
 const x=763+i*12+j*2.9,y=j*12+3,r=Math.min(2.4,2.9- Math.abs((x-1360)+y*.84)*.006-y*.002)
 if(r>.4)base+=circle(x,y,r,'#9fc3ff',.23)
}
write('court',1600,900,base)
let arena=defs+path('M0 0H1600V900H0Z','url(#ground)')
arena+=mat('translate(800 445) scale(1.85 1)',circle(0,0,656,'url(#blue)'))
arena+=path('M0 638 Q800 576 1600 638V900H0Z','url(#bottom)')
for(let side=0;side<2;side++){
 let a=path('M-5 275L311 458L-5 634Z','#5b72ff',.055)
 for(let i=-8;i<12;i++)a+=line('M-9 '+(221-i*19)+' Q'+(506-i*13)+' 435 -9 '+(692+i*17),'#9cb7fd',i===6?16:1.6,i===6?.18:.15)
 for(let i=0;i<20;i++)for(let j=0;j<37;j++){
    const r=2.4-i*.08-Math.abs(j-18)*.095
    if(r>.3)a+=circle(i*12+5,j*12+225,r,'#8191ff',.4)
 }
 arena+=side?mat('translate(1600) scale(-1 1)',a):a
}
write('venue',1600,900,arena)
