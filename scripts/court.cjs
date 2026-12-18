// The wordmark and court are typeset once. The motion curves are concentric
// sweeps, inspired by the markings around the bend of a running track.
const { Resvg } = require('@resvg/resvg-js')
const fs = require('node:fs')
function write(name,width,height,body) {
 const root='<svg xmlns="http://www.w3.org/2000/svg" width="'+width+'" height="'+height+'" viewBox="0 0 '+width+' '+height+'">'+body+'</svg>'
 fs.writeFileSync('assets/art/'+name+'.png',new Resvg(root,{font:{loadSystemFonts:false,fontFiles:['scripts/Fast.ttf']}}).render().asPng())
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
// Preserve the accents above ĐỐ and below Ự at every menu size.
const lettering=(words,x,y,size,sx,fill)=>
 mat('translate('+x+' '+y+') scale('+sx+' 1)',
  '<text font-family="Exo 2" font-style="italic" font-weight="900" font-size="'+size+'" letter-spacing="-2" fill="'+fill+'">'+words+'</text>')
let mark=lettering('GIẢI ĐỐ',70,264,237,1.26,white)
mark+=seq(3,i=>mat('translate('+(1195+i*76)+' 47) skewX(-10) scale(1 .94)',path('M0 0H55L97 115L55 230H0L42 115Z',lime,1-.31*i)))
mark+=lettering('“TRÍ LỰC”',5,501,218,1.42,lime)
write('wordmark',1450,555,mark)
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
