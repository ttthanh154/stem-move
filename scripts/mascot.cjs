// Regenerate the hero illustration and the app icon from the same helmet.
// Run with node scripts/mascot.cjs (requires @resvg/resvg-js).
const {Resvg}=require('@resvg/resvg-js')
const fs=require('node:fs')
const path=require('node:path')
const asset=name=>path.join(__dirname,name)
// The small chest badge must retain the red and yellow detail. Only
// change line placement, leaving the supplied glyph outlines intact.
const brand=fs.readFileSync(asset('brand.svg'),'utf8')
const paths=brand.match(/<(?:path|use) [^>]+\/>/g)
const py=paths.slice(0,2).join('')
const talents=paths.slice(2).join('')
const each=(n,fn)=>Array.from({length:n},(_,i)=>fn(i)).join('')
const group=(transform,body)=>'<g transform="'+transform+'">'+body+'</g>'
const mirror=body=>body+group('scale(-1 1)',body)
const stops=s=>s.split(' ').map(stop=>{
  const [x,c,a=1]=stop.split(':')
  return '<stop offset="'+x+'%" stop-color="#'+c+'" stop-opacity="'+a+'"/>'
}).join('')
const radial=(id,s,cx=.3,cy=.13,r=.92)=>
  '<radialGradient id="'+id+'" cx="'+cx+'" cy="'+cy+'" r="'+r+'">'+stops(s)+'</radialGradient>'
const linear=(id,s,x=1,y=0)=>'<linearGradient id="'+id+'" x2="'+x+'" y2="'+y+'">'+stops(s)+'</linearGradient>'
const defs=`<defs>
  ${radial('porcelain','0:ffffff 34:ffffff 55:dfecff 68:a3baef 83:535baa 94:4373d7 100:91ebff')}
  ${radial('enamel','0:ffffff 19:eff9ff 50:ccddff 73:718dd2 87:384697 94:426bd8 100:77d9ff')}
  ${radial('azure','0:63dcff 13:2594ff 28:1671ff 52:0b3cde 72:081b94 85:11155f 94:1363ff 100:75dfff')}
  ${radial('sapphire','0:39acff 23:0868f8 51:083ade 71:081a8c 87:090f5f 94:264dcb 100:6dcaff',.28,.08,1)}
  ${radial('rubber','0:7eabde 17:384887 46:161f58 76:070726 94:122a67 100:3688d3')}
  ${radial('amber','0:ffffe1 22:fffa72 47:ffce00 69:ff9900 85:d4560a 96:ff9739 100:ffeda1')}
  ${radial('lens','0:2f77d7 13:1e498e 30:0b2258 55:040c26 70:030821 86:081943 100:286bd7',.31,-.08,1.15)}
  ${radial('light','0:ffffff 46:afffff 67:38ffff 86:00f5ff 100:008def')}
  ${linear('cheek','0:dcfafd 18:a5ffff 70:00ffff 100:00a1ff',0,1)}
  ${linear('trim','0:3f67b1 8:93ceff 23:ffffff 34:95cdff 60:4971aa 83:16205a 93:628dd8 100:dcfcff')}
  ${linear('white','0:8faaf2 9:bfdaff 22:ffffff 43:ffffff 57:e4edff 79:9fb4e4 93:6079c2 100:9dfaff')}
  ${linear('blue','0:184cca 11:2196ff 19:64c7ff 27:2672fe 54:064be8 76:0d25a7 90:080b6b 99:0f69e0')}
  ${linear('dark','0:102665 14:516ea9 22:39497b 45:0e1c46 70:040923 88:091641 100:284686')}
  ${linear('shine','0:ffffff:.92 35:c3f0ff:.36 100:8cc7ff:0',.26,1)}
  ${linear('ice','0:1886ea 18:5affff 34:ffffff 59:05ffff 85:07caff 100:73ffff')}
  ${linear('edge','0:ffffff 38:ffffff 56:b9e4ff 81:6980d5 100:40e5ff',.22,1)}
  ${linear('rim','0:0b214f 32:1f46a4 67:447ad9 100:bfecff',0,1)}
  <filter id="bloom" x="-60%" y="-70%" width="220%" height="240%"><feGaussianBlur stdDeviation="9"/></filter>
  <filter id="soft" x="-60%" y="-70%" width="220%" height="240%"><feGaussianBlur stdDeviation="3"/></filter>
</defs>`
const color=c=>c.startsWith('#')?c:'url(#'+c+')'
const p=(d,c,border,w=1,attrs='')=>'<path d="'+d+'" fill="'+color(c)+'" '+(border?'stroke="'+color(border)+'" stroke-width="'+w+'"':'')+' '+attrs+'/>'
const line=(d,c,w=2,attrs='')=>'<path d="'+d+'" stroke="'+color(c)+'" stroke-width="'+w+'" fill="none" '+attrs+'/>'
const orb=(x,y,rx,ry,c,attrs='')=>'<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'" fill="'+color(c)+'" '+attrs+'/>'
const ball=(x,y,r,c)=>orb(x,y,r,r,c)
const gleam=(x,y,w,h,rot=0,opacity=.85)=>orb(x,y,w,h,'#fff','transform="rotate('+rot+' '+x+' '+y+')" opacity="'+opacity+'"')
const visor='M-153 0C-150-72-105-79-6-79C100-79 144-71 146 6C147 88 97 99-7 99C-106 99-157 93-153 0Z'
// Each optical assembly sits behind the dark mask. A curved reflection
// also spans the visor's clear coat, not just the luminous pixels.
const faceLEDs=mirror(
    line('M-96 10C-96-27-55-29-51 10','cheek',18)+
    line('M-98 8C-96-28-56-29-52 8','cheek',10)+
    each(3,i=>line('M'+(-112+i*10)+' 36l4 -7','#29ddff',4,'opacity=".7"'))
  )+line('M-24 36C-11 54 11 54 24 36','cheek',12)
const visorGlass=`
  ${group('translate(0,1) scale(1.055 1.098)',p(visor,'rim'))}
  ${group('scale(1.023 1.035)',p(visor,'#050b2e','#051135',3))}
  ${p(visor,'lens','#163473',2)}
  ${p('M-138 15Q-143-42-98-58Q-29-79 68-64C-28-45-36 0-138 15','shine',null,1,'opacity=".38"')}
  ${line('M-144-5Q-139-65-70-67','#91ddff',2,'opacity=".6"')}
  ${line('M47 93Q132 96 135 41','#527ddd',2,'opacity=".67"')}
  ${gleam(-105,-52,19,4,-23,.78)}
  ${gleam(-80,-61,5,2,-12,.7)}
  ${gleam(110,-41,10,2,42,.65)}
  ${group('translate(-7,4)','<g filter="url(#bloom)" opacity=".96">'+faceLEDs+'</g><g filter="url(#soft)" opacity=".82">'+faceLEDs+'</g>'+faceLEDs)}
`
const antenna=`
  ${p('M-11-143L-7-197H7L11-143Z','trim','#315cb5',2)}
  ${orb(0,-191,12,6,'blue')}
  ${ball(0,-208,23,'amber')}
  ${gleam(-7,-219,8,6,-31)}
  ${orb(0,-217,42,2,'#fff0b0','opacity=".58" filter="url(#soft)"')}
  ${p('M-28-136Q-28-166 0-166Q28-166 28-136Z','blue','#10245f',3)}
  ${p('M-25-155Q-3-161 24-155L28-147Q0-151-28-147Z','ice')}
`
const earpiece=`
  ${orb(161,5,47,69,'rubber')}
  ${orb(176,3,43,67,'porcelain')}
  ${orb(186,4,34,55,'azure')}
  ${orb(193,5,28,47,'rubber')}
  ${orb(194,4,25,42,'ice')}
  ${orb(195,4,21,35,'sapphire')}
  ${orb(200,3,13,25,'azure')}
  ${gleam(194,-23,4,9,17)}
`
const head=`
  ${antenna}
  ${group('translate(-16,0) scale(-.9 .92)',earpiece)}
  ${p('M-177-10C-171-104-126-147 0-147C126-147 181-94 181 4C181 106 123 143 5 143C-119 143-185 117-177-10Z','porcelain','edge',3)}
  ${p('M-72-142Q-43-148-8-146C-44-137-43-95-47-68L-98-58Q-99-122-72-142','shine')}
  ${p('M-14-147Q9-151 47-144Q7-126 12-77L-33-77Q-38-134-14-147','blue')}
  ${line('M-32-146Q-43-133-44-80M57-141Q19-121 23-80','#1250c6',4)}
  ${line('M-28-139Q-41-109-39-80M54-142Q9-115 18-81','ice',3)}
  ${gleam(-96,-118,35,9,-23,.98)}
  ${gleam(99,-112,32,6,24,.64)}
  ${p('M-170 56Q-169 129-23 131Q-135 117-170 56','shine')}
  ${line('M-154-54Q-126-92-67-93M144 71Q140 83 124 97','#8092bb',2,'opacity=".46"')}
  ${group('translate(-4,3)',visorGlass)}
  ${line('M-26 124H9','#21336c',6)}
  ${line('M-24 123H6','ice',3)}
  ${earpiece}
`
// Build the articulated limbs in local coordinates. The length follows
// joint placement, while the radii of the bearings are constant.
const angle=(a,b)=>Math.atan2(b[1]-a[1],b[0]-a[0])*180/Math.PI-90
const section=(a,b,body)=>group('translate('+a+') rotate('+angle(a,b)+') scale(1 '+Math.hypot(a[0]-b[0],a[1]-b[1])/120+')',body)
const bearing=(a,r)=>ball(...a,r,'rubber')+ball(a[0]-5,a[1]-6,r*.76,'sapphire')+ball(a[0]-6,a[1]-6,r*.53,'trim')
const upper=`
  ${p('M-27-3H27V124H-27Z','dark')}
  ${p('M-31 16Q-4 23 31 16L31 94Q0 103-31 94Z','blue','#052765',2)}
  ${p('M-32 74Q0 83 32 74V86Q0 93-32 86Z','white')}
  ${p('M-32 90Q1 97 32 90V94Q0 102-32 94Z','ice')}
  ${p('M-35 0Q-38 20-32 44Q-4 58 32 44Q38 20 35 0Z','white','#899bc2',2)}
  ${line('M-30 35Q-5 44 30 35','#b2c7eb',2)}
`
const forearm=`
  ${p('M-24-10Q0-19 24-10V133H-24Z','dark')}
  ${p('M-31 7Q-48 47-36 99Q4 115 36 99Q48 47 31 7Q0-4-31 7','white','#123591',2)}
  ${p('M-39 74Q-1 84 39 74L36 100Q4 115-36 100Z','blue')}
  ${p('M-39 74Q-1 84 39 74L39 80Q0 90-39 80Z','ice')}
  ${line('M-33 31Q-1 25 36 31','#697ebf',2)}
  ${line('M-33 33Q-3 27 36 33','#e8f2ff',2)}
  ${line('M-16 49V61M-8 49V61M0 49V61','#364f8c',4)}
  ${line('M-31 83Q-9 89 30 86','#86bfff',1.5)}
`
const glove=`
  ${p('M-34 5L-54-54Q-64-89-20-98L28-88Q62-85 52-39L28 6Z','sapphire','#071952',4)}
  ${p('M-29-24Q-7-8 28-25L32-2Q2 13-32 0Z','blue')}
  ${each(4,i=>group('translate('+(-41+i*26)+','+[-79,-88,-88,-80][i]+') rotate('+[-10,-1,5,11][i]+')',`
     ${p('M-14 24Q-20 4-14-12Q-8-26 10-19Q20-12 15 21Q5 30-14 24','azure','#0c206c',2)}
     ${p('M-10 12L-10-9Q-5-17 8-14L11 0Q4-10-10 12','shine')}
     ${line('M-12 7Q-1 3 13 7','#0a3ca1',1.7)}
  `))}
  ${p('M-52-56Q-57-40-36-24Q-19-14 1-34Q18-53 3-66Q-8-74-25-63Q-45-72-52-56','azure','#0a216c',3)}
  ${line('M-47-53Q-43-62-26-58L-15-61','#89ccff',3)}
  ${line('M-23-62Q-19-52-13-42','#1148ba',3)}
  ${gleam(-41,-56,5,2,-22)}
  ${gleam(25,-95,6,2,-30)}
  ${p('M-41-5Q1 0 41-9L38 9Q-1 19-38 12Z','blue','#07216a',2)}
  ${line('M-36 0Q1 6 38-4','ice',5)}
`
const arm=(shoulder,elbow,wrist,direction)=>
  section(shoulder,elbow,upper)+bearing(elbow,35)+section(elbow,wrist,forearm)+
  group('translate('+wrist+') rotate('+(angle(elbow,wrist)+180)+') scale('+direction+' 1)',glove)+
  ball(...shoulder,52,'sapphire')+ball(shoulder[0]-5,shoulder[1]-4,45,'enamel')
const arms=arm([315,440],[181,419],[110,344],1)+arm([508,414],[628,292],[693,167],-1)
const suit=`
  ${p('M-99-57Q-119-2-87 47L-68 90Q-19 116 76 83L97 34Q116-13 99-57Z','rubber')}
  ${p('M-81 47L84 44Q73 95 57 114Q0 131-57 114Q-77 93-81 47','blue','#122f83',4)}
  ${p('M-91 49Q-5 81 84 41L88 69Q0 101-86 69Z','dark')}
  ${p('M-85 56Q-11 81 84 51L86 59Q-5 91-84 65Z','ice')}
  ${p('M-42 70L41 68L32 102H-27Z','trim','#0b2267',3)}
  ${p('M-31 77H30L24 95H-23Z','blue')}
  ${line('M-14 85H11','ice',6)}
  ${p('M-110-32Q-109-96-52-102L39-102Q106-97 110-37Q109 24 74 64Q9 89-75 67Q-108 36-110-32','sapphire','#0a1b54',4)}
  ${p('M-95-76Q-133 17-78 70L73 72Q128 25 94-83Q38-38-95-76','enamel')}
  ${p('M-99-79Q-41-117 70-89Q111-73 93 8L70 49Q19 77-64 56Q-119 28-99-79','porcelain','edge',2)}
  ${p('M-99-72Q-90-24-6-34Q70-36 97-72Q-42-115-99-72Z','rim',null,1,'opacity=".55"')}
  ${p('M-101-28Q-98 5-78 17L-73 54Q-98 37-101-28M99-20Q90 11 80 15L77 50Q101 20 99-20','blue')}
  <g fill="#073572" fill-rule="evenodd">
    ${group('translate(-4 -12) scale(.170) translate(-376 -604)',py)}
    ${group('translate(-4 33) scale(.146) translate(-1116 -660)',talents)}
  </g>
  ${p('M-92-2Q-76 44-43 49Q-85 22-92-2','shine')}
  ${line('M-73 42Q-41 71 60 44','#ffffff',1.5,'opacity=".5"')}
  ${orb(0,-92,65,43,'trim')}
  ${orb(0,-97,60,44,'rubber')}
`
const shoe=`
  ${p('M-52-27Q-48-41-34-38Q-9-31 25-43Q41-46 48-32L70 0Q106 48 41 59L-51 58Q-76 48-66 14Z','sapphire','#112355',3)}
  ${p('M-58-4Q-42-24-33-31Q-11-12 21-23L50-16L62 32L-47 27Z','white')}
  ${p('M-56 22Q-43-13-9-12Q22-17 58 0L66 35Z','blue')}
  ${p('M-23 7Q11-27 58-8Q89 0 91 32L82 55H-2Z','porcelain')}
  ${p('M-21 3Q3-28 31-22L52-12Q13-20-4 9Z','azure')}
  ${line('M-8-11L12-5M5-17L24-10','#9ad7fb',4)}
  ${p('M-67 15Q-26 27 17 23Q67 19 91 30L91 51Q70 64-26 62Q-61 63-69 44Z','blue','#091944',4)}
  ${p('M-67 16Q-26 26 17 23Q67 19 90 30L89 38Q60 30 23 35Q-38 38-67 26Z','ice')}
  ${p('M-65 40Q-8 48 16 44Q79 38 89 45L89 52Q75 70-30 64Q-63 62-65 40Z','rubber')}
  ${each(5,i=>line('M'+(-34+i*23)+' 52l4 11','#27356c',3))}
`
const legs=`
  ${section([389,565],[339,643],upper)}
  ${section([339,643],[271,705],forearm)}
  ${bearing([339,644],39)}
  ${ball(348,637,29,'porcelain')}
  ${group('translate(258 704) rotate(-19) scale(-1 1)',shoe)}
`
const raisedKnee=`
  ${section([479,561],[581,541],upper)}
  ${section([581,541],[638,649],forearm)}
  ${bearing([579,542],54)}
  ${ball(573,541,47,'sapphire')}
  ${ball(569,539,40,'porcelain')}
  ${p('M539 538Q568 563 599 536L596 552Q569 578 540 553Z','blue')}
  ${line('M542 544Q567 564 595 542','ice',3)}
  ${group('translate(645 661) rotate(-39) scale(1.14)',shoe)}
`
const scene=legs+arms+group('translate(415,474) rotate(-9)',suit)+raisedKnee+group('translate(371 239) rotate(-10)',head)
const render=(w,scene)=>new Resvg(`<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${w}" viewBox="0 0 800 800" stroke-linecap="round" stroke-linejoin="round">${defs}${scene}</svg>`).render().asPng()
fs.writeFileSync(asset('../assets/art/mascot.png'),render(800,scene))
// Modern ICO images carry embedded PNG data, including true alpha edges.
// The window and installer use the same helmet and vector monogram.
const badge=`<path d="M-63-141H55L45-89H-53Z" fill="white" stroke="#07409e" stroke-width="2"/>
  <g transform="translate(-46 -137) scale(.14) translate(-74 -448)" fill="#073572" fill-rule="evenodd">${py}</g>`
const icon=group('translate(396,472) scale(1.80) rotate(-7)',head+badge)
fs.writeFileSync(asset('../assets/art/appIcon.png'),render(96,icon))
const sizes=[16,24,32,48,64,128,256]
const header=Buffer.alloc(6+16*sizes.length)
header.writeUInt16LE(1,2)
header.writeUInt16LE(sizes.length,4)
let offset=header.length
const layers=sizes.map((w,i)=>{
  const png=render(w,icon)
  const at=6+16*i
  header[at]=header[at+1]=w&255
  header.writeUInt16LE(1,at+4)
  header.writeUInt16LE(32,at+6)
  header.writeUInt32LE(png.length,at+8)
  header.writeUInt32LE(offset,at+12)
  offset+=png.length
  return png
})
fs.writeFileSync(asset('move.ico'),Buffer.concat([header,...layers]))

// A separate native-size asset keeps small HUD lettering crisp on SDL.
for(const [name,width] of [['brand',824],['brandLight',364],['brandSmall',250]]){
  const source=name==='brandLight'?brand.replace('#073572','#f5fcff'):brand
  const png=new Resvg(source,{fitTo:{mode:'width',value:width}}).render().asPng()
  fs.writeFileSync(asset('../assets/art/'+name+'.png'),png)
}
