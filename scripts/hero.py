# blender -b -t 3 -P scripts/hero.py
# Set STEM_HERO_PREVIEW to an absolute PNG path for a 520 px test render.
import os, re
from pathlib import Path
from math import sin, cos, pi, copysign
import bpy
from mathutils import Vector

root=Path(__file__).resolve().parent
preview=os.getenv('STEM_HERO_PREVIEW')
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.render.threads_mode='FIXED'
scene.render.threads=3
scene.cycles.samples=14 if preview else 108
scene.cycles.max_bounces=3
scene.cycles.sample_clamp_indirect=2.4
scene.cycles.use_adaptive_sampling=True
scene.cycles.adaptive_threshold=.014
scene.cycles.use_denoising=False
scene.render.resolution_percentage=100
scene.render.resolution_x=scene.render.resolution_y=520 if preview else 1152
scene.render.film_transparent=True
scene.render.image_settings.color_mode='RGBA'
scene.render.filepath=preview or str(root.parent/'assets/art/hero.png')
scene.view_settings.view_transform='Khronos PBR Neutral'
scene.view_settings.exposure=-.31
scene.world=bpy.data.worlds.new('Studio')
scene.world.use_nodes=True
scene.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.31,.39,.75,1)
scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.26
V=Vector
def mat(name,c,metal=.08,rough=.22,coat=.36,glow=0):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    bsdf=m.node_tree.nodes['Principled BSDF']
    for slot,value in [('Base Color',(*c,1)),('Metallic',metal),('Roughness',rough),
        ('Coat Weight',coat),('Coat Roughness',.1),('Emission Color',(*c,1)),('Emission Strength',glow)]:
        bsdf.inputs[slot].default_value=value
    return m
white=mat('Ceramic',(.88,.932,1))
blue=mat('Racing blue',(.007,.051,.74),.26,.235,.41)
trim=mat('Deep blue',(.005,.02,.21),.4,.22)
navy=mat('Socket',(.006,.011,.031),.23,.29,.1)
visor=mat('Optical black',(.0006,.001,.006),.18,.23,.34)
silver=mat('Satin alloy',(.44,.56,.71),.8,.24)
cyan=mat('Emission',(.001,.62,.98),.02,.22,.09,2.72)
aqua=mat('Indicator',(.0,.53,1),.26,.2,.23,1.45)
lime=mat('Volt',(.62,.983,.012),.06,.23,.16,.16)
rubber=mat('Soles',(.01,.02,.075),0,.45,.08)
badge=mat('PY blue',(.004,.031,.174),.18,.33,.07)
def place(o,m,parent=None,p=None,rot=None,smooth=True):
    o.parent=parent
    if p is not None: o.location=p
    if rot is not None: o.rotation_euler=rot
    if m:
        o.data.materials.append(m)
        o.name=m.name
        if smooth:
            for f in o.data.polygons: f.use_smooth=True
    return o
def group(name,p,r,parent=None):
    g=bpy.data.objects.new(name,None)
    scene.collection.objects.link(g)
    return place(g,None,parent,p,r)
def mesh(g,vertices,faces,m,smooth=True):
    me=bpy.data.meshes.new(m.name)
    me.from_pydata(vertices,[],faces)
    me.update()
    o=bpy.data.objects.new(m.name,me)
    scene.collection.objects.link(o)
    return place(o,m,g,smooth=smooth)
def rounded(o,r):
    be=o.modifiers.new('Fillet','BEVEL')
    be.width=r; be.segments=6
    o.modifiers.new('Shading','WEIGHTED_NORMAL')
    return o
def box(g,p,d,r,m,rot=None):
    bpy.ops.mesh.primitive_cube_add(size=1)
    o=bpy.context.object
    for v in o.data.vertices:
        v.co=V(tuple(x*y for x,y in zip(v.co,d)))
    return rounded(place(o,m,g,p,rot),r)
def ball(g,p,d,m):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=56,ring_count=32)
    o=bpy.context.object
    o.scale=(d,d,d) if isinstance(d,(float,int)) else d
    return place(o,m,g,p)
def pipe(g,a,b,r,m,bevel=.012,top=None):
    v=V(b)-V(a)
    bpy.ops.mesh.primitive_cone_add(vertices=64,radius1=r,radius2=top or r,depth=v.length)
    rot=v.to_track_quat('Z','Y').to_euler()
    o=place(bpy.context.object,m,g,(V(a)+V(b))*.5,rot)
    return rounded(o,bevel)
def stroke(g,pts,r,m,tips=False):
    line=bpy.data.curves.new('Channel','CURVE')
    line.dimensions='3D'
    line.bevel_depth=r
    line.bevel_resolution=5
    spline=line.splines.new('POLY')
    spline.points.add(len(pts)-1)
    for point,pos in zip(spline.points,pts): point.co=(*pos,1)
    o=bpy.data.objects.new('Light',line)
    scene.collection.objects.link(o)
    o.parent=g
    o.data.materials.append(m)
    if tips:
        for x in [pts[0],pts[-1]]: ball(g,x,r,m)
    return o
def signed(x,e): return copysign(abs(x)**e,x)
# Revolve rounded rectangular sections perpendicular to the face axis.
def shell(g,sections,m,power=.74):
    n=128
    vertices=[]; faces=[]
    for w,h,y in sections:
        for j in range(n):
            a=2*pi*j/n
            vertices.append((w*signed(cos(a),power),y,h*signed(sin(a),power)))
    for i in range(len(sections)-1):
        for j in range(n):
            a=i*n+j; b=i*n+(j+1)%n
            faces.append((a,a+n,b+n,b))
    return mesh(g,vertices,faces,m)
head=group('Helmet',(-.394,-.09,1.17),(.11,-.143,-.234))
shell(head,[(.01,.01,-.91),(1.2,.79,-.88),(1.5,1.02,-.87),(1.56,1.11,-.79),
 (1.65,1.2,-.60),(1.71,1.25,-.39),(1.72,1.265,-.22),(1.72,1.265,.15),
 (1.67,1.23,.46),(1.52,1.15,.74),(1.24,.89,.96),(.72,.54,1.12),(.01,.01,1.19)],white)
visorGroup=group('Display',(0,0,-.025),(0,0,0),head)
shell(visorGroup,[(1.3,.81,-1.018),(1.432,.882,-1.009),(1.49,.946,-.943),(1.519,.978,-.837)],silver,.68)
shell(visorGroup,[(1.32,.8,-1.04),(1.401,.866,-1.045),(1.448,.91,-.998),(1.465,.925,-.94)],trim,.68)
shell(visorGroup,[(1.411*t, .89*t,-1.05-.244*(1-t*t)) for t in [i/30 for i in range(31)]]+
      [(1.43,.9,-1.019),(1.44,.91,-.968)],visor,.68)
def led(x,z):
    t=(abs(x/1.411)**(2/.68)+abs(z/.89)**(2/.68))**(.68/2)
    return x,-1.06-.244*(1-t*t),z
for side in [-1,1]:
    stroke(visorGroup,[led(side*.659+.215*cos(t*pi/36),.024+.302*sin(t*pi/36)) for t in range(37)],.087,cyan,True)
    for i in range(3):
        x=(.84+.083*i)*side
        stroke(visorGroup,[led(x,-.209),led(x+.035*side,-.14)],.016,aqua,True)
    def ear(a,b,r,m):
        pipe(head,(side*a,.023,-.026),(side*b,.023,-.026),r,m,min(.042,abs(b-a)*.3))
    ear(1.53,1.79,.59,navy)
    ear(1.68,1.94,.556,white)
    ear(1.91,2.01,.477,blue)
    ear(1.975,2.043,.385,navy)
    ear(2.02,2.058,.33,cyan)
    ear(2.039,2.085,.297,blue)
    ear(2.069,2.104,.182,trim)
    ear(2.082,2.115,.149,lime)
stroke(visorGroup,[led(x*.012,-.368+.135*(x/20)**2) for x in range(-20,21)],.059,cyan,True)
for x,w,m in [(0,.39,blue),(-.28,.055,aqua),(.28,.055,aqua)]:
    profile=[(-.878,1.01),(-.799,1.13),(-.61,1.218),(-.39,1.267),(-.22,1.28),(.15,1.28),(.46,1.24),(.74,1.15)]
    mesh(head,[(x+j*w*.5,y,z) for y,z in profile for j in (-1,1)],
        [(i,i+1,i+3,i+2) for i in range(0,len(profile)*2-2,2)],m)
pipe(head,(0,0,1.2),(0,0,1.367),.206,blue,.038,.152)
pipe(head,(0,0,1.357),(0,0,1.72),.055,silver)
ball(head,(0,0,1.754),.182,lime)
body=group('Torso',(.086,.02,-.72),(.045,-.18,-.106))
ball(body,(0,0,.65),.48,navy)
ball(body,(0,.03,-.14),(.96,.714,1.017),blue)
box(body,(0,-.182,0),(1.817,1.227,1.461),.493,white)
chest=mat('Chest porcelain',(.88,.932,1),.04,.24,.26,.24)
box(body,(0,-.598,-.055),(1.65,.409,1.147),.176,chest)
pipe(body,(0,0,-.965),(0,0,-.64),.704,navy,.052)
pipe(body,(0,0,-.867),(0,0,-.808),.716,aqua,.017)
box(body,(0,-.665,-.818),(.665,.215,.33),.096,blue)
box(body,(0,-.78,-.822),(.302,.03,.06),.014,lime)
# Arrange all the original outlines in two rows, including the repeated t.
def brand(paths,ink,origin,scale,z):
    shape=bpy.data.curves.new('PY Talents','CURVE')
    shape.dimensions='2D';shape.fill_mode='BOTH';shape.extrude=.001
    for data,dx in paths:
        for contour in re.findall('M(.*?)Z',data):
            pts=[]; p=None
            for op,args in re.findall('([MLHVQTC])([^MLHVQTC]*)','M'+contour):
                a=list(map(float,args.split()))
                if op in ['M','L']: p=V(a)
                if op=='H': p=V((a[0],p.y))
                if op=='V': p=V((p.x,a[0]))
                if op=="C":
                    left,right,end=V(a[:2]),V(a[2:4]),V(a[-2:])
                    for i in range(1,15):
                        t=i/15
                        pts.append(p*(1-t)**3+3*left*t*(1-t)**2+3*right*t*t*(1-t)+end*t**3)
                    p=end
                if op in ['Q','T']:
                    control=V(a[:2]) if op=='Q' else 2*p-control
                    end=V(a[-2:])
                    for i in range(1,9):
                        t=i/9
                        pts.append(p*(1-t)**2+control*2*t*(1-t)+end*t**2)
                    p=end
                pts.append(p)
            s=shape.splines.new('POLY'); s.points.add(len(pts)-1); s.use_cyclic_u=True
            for v,p in zip(s.points,pts): v.co=((p.x+dx-origin[0])*scale,(origin[1]-p.y)*scale,0,1)
    o=bpy.data.objects.new('Chest',shape)
    scene.collection.objects.link(o)
    o.parent=body
    o.rotation_euler=(pi/2,0,0)
    o.location=(0,-.807,z)
    shape.materials.append(ink)
svg=(root/'brand.svg').read_text()
paths=[(d,0) for d in re.findall(r'<path [^>]*?\bd="([^"]+)"',svg)]
repeat=int(re.search(r'<use href="#t" x="([0-9]+)"',svg)[1])
red=mat('PY vermilion',(1,.003,.001),.01,.34,.03,.74)
gold=mat('PY yellow',(1,.61,.001),.01,.34,.03,.98)
brand(paths[:2],badge,(376,605),.00159,.098)
for contours,ink in [(paths[2:6]+[(paths[2][0],repeat),paths[8]],badge),
                     ([paths[6]],red),([paths[7]],gold)]:
    brand(contours,ink,(1116,665),.00142,-.337)
def limb(a,b,width,armour):
    a=V(a); b=V(b); v=b-a
    def piece(x,y,r,m,c=.02): pipe(None,a+x*v,a+y*v,width*r,m,c)
    piece(0,1,.72,navy)
    piece(.106,.88,1,armour,.076)
    piece(.655,.781,1.018,blue if armour==white else white)
    piece(.803,.854,1,aqua,.008)
def arm(s,e,w,fist,sign):
    limb(s,e,.254,blue)
    limb(e,w,.302,white)
    ball(None,s,.389,blue)
    ball(None,e,.268,navy)
    pipe(None,V(s),V(s)+V((0,-.31,0)),.318,white,.075)
    pipe(None,V(s)+V((0,-.29,0)),V(s)+V((0,-.35,0)),.248,blue,.019)
    pipe(None,V(s)+V((0,-.341,0)),V(s)+V((0,-.36,0)),.164,aqua,.008)
    v=V(fist)-V(w)
    pipe(None,V(w)-.25*v,V(fist),.222,navy)
    pipe(None,V(w)-.25*v,V(w)+.43*v,.259,blue,.035)
    pipe(None,V(w)+.01*v,V(w)+.125*v,.264,lime,.008)
    g=group('Glove',fist,(-.35,.32*sign,-.36*sign))
    ball(g,(0,.077,-.26),(.324,.24,.196),blue)
    box(g,(0,0,0),(.89,.621,.646),.251,blue)
    for j in range(4):
        box(g,((j-1.5)*.218,-.115,.172-.015*(j-1.45)**2),(.228,.53,.448),.106,blue)
    box(g,(0,.304,-.04),(.614,.088,.258),.041,white)
    box(g,(-sign*.259,-.344,-.087),(.467,.3,.275),.133,blue,(0,-.32*sign,0))
    for j in range(4):
        box(g,((j-1.5)*.218,-.368,.204-.015*(j-1.45)**2),(.136,.031,.042),.015,trim)

arm((-.736,0,-.65),(-1.813,.319,-.901),(-2.883,.721,-.493),(-3.182,.749,-.288),-1)
arm((.867,.02,-.4),(1.725,-.535,-.565),(2.182,-1.08,.505),(2.225,-1.666,.948),1)
def leg(upper,knee,ankle,rot):
    limb(upper,knee,.302,blue)
    limb(knee,ankle,.321,white)
    ball(None,knee,.39,navy)
    ball(None,V(knee)+V((0,-.098,0)),.329,blue)
    ball(None,V(knee)+V((0,-.177,0)),.278,white)
    g=group('Sneaker',ankle,rot)
    box(g,(0,-.112,-.087),(.836,1.318,.637),.27,blue)
    box(g,(0,-.491,-.126),(.868,.837,.538),.208,white)
    box(g,(0,-.168,-.331),(.926,1.466,.202),.091,blue)
    box(g,(0,-.168,-.421),(.902,1.437,.085),.04,lime)
    box(g,(0,-.168,-.485),(.898,1.432,.147),.072,rubber)
    for j in range(6):
        y=.386-j*.21
        for i in [-1,1]:
            box(g,(i*.193,y,-.56),(.384,.142,.048),.022,blue if j not in [1,4] else aqua,(0,0,.27*i))
    for j in range(3):
        box(g,(0,-.28-j*.145,.136),(.628,.077,.09),.035,blue)
leg((-.326,.153,-1.604),(-.693,-1.06,-1.594),(-1.073,-1.79,-1.853),(-.822,.21,-.56))
leg((.435,.21,-1.577),(.946,.217,-2.447),(1.96,1.292,-2.601),(.752,-.26,1.026))
def lamp(name,p,c,energy,width,height):
    light=bpy.data.lights.new(name,'AREA')
    light.energy=energy; light.color=c
    light.shape='RECTANGLE'; light.size=width; light.size_y=height
    o=bpy.data.objects.new(name,light); scene.collection.objects.link(o)
    o.location=p; o.rotation_euler=(-V(p)).to_track_quat('-Z','Y').to_euler()
lamp('Key',(-5,-3,5),(1,.97,.94),530,2.45,3.6)
lamp('Soft fill',(4,-6,2),(.75,.87,1),308,2.5,4)
lamp('Strip',(-4,3,2),(.12,.67,1),970,1.5,6)
lamp('Edge',(4,2,4),(.16,.47,1),885,1.4,5)
lamp('Hair',(0,1,7),(.91,.98,1),420,3,2)
lamp('Bounce',(1,-2,-5),(.29,.42,1),145,4,1)
bpy.ops.object.camera_add(location=(0,-10,.18))
cam=scene.camera=bpy.context.object
cam.rotation_euler=(V((0,0,-.086))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.lens=49.65
# Lens bloom only for the emissive pixels in the display.
scene.use_nodes=True
tree=scene.node_tree
tree.nodes.clear()
rl=tree.nodes.new("CompositorNodeRLayers")
gl=tree.nodes.new("CompositorNodeGlare")
gl.glare_type='FOG_GLOW'
gl.quality='HIGH'
gl.threshold=1.56
gl.size=6 if preview else 7
gl.mix=-.13
output=tree.nodes.new("CompositorNodeComposite")
tree.links.new(rl.outputs[0],gl.inputs[0])
tree.links.new(gl.outputs[0],output.inputs[0])
bpy.ops.render.render(write_still=True)
