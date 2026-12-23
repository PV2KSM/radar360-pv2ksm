from common import *
q='hi' in sys.argv;N=720 if q else 420;s=reset(N,N,260 if q else 60);s.view_settings.look='AgX - Medium High Contrast';random.seed(7)
world((.012,.022,.06),1.0)
snow=mat('snow',(.82,.87,.95),.55,0,Subsurface_Weight=.25,Subsurface_Scale=.03);n,L,p=nodes(snow);t=n.new('ShaderNodeTexNoise');t.inputs['Scale'].default_value=28;t.inputs['Detail'].default_value=8;b=n.new('ShaderNodeBump');b.inputs['Strength'].default_value=.22;b.inputs['Distance'].default_value=.02;L.new(t.outputs[0],b.inputs['Height']);L.new(b.outputs[0],p.inputs['Normal'])
from mathutils import noise
def gz(x,y): return .22*noise.noise(Vector((x*.45,y*.45,0)))+.05*noise.noise(Vector((x*1.6,y*1.6,3)))+(.10*max(0,y-3)**1.5)
bpy.ops.mesh.primitive_grid_add(x_subdivisions=260,y_subdivisions=260,size=26,location=(0,6,0));g=bpy.context.object;g.data.materials.append(snow)
for v in g.data.vertices:
    v.co.z=gz(v.co.x,v.co.y+6)
    d=abs(v.co.x-.35-.5*math.sin((v.co.y+6)*.7));
    if v.co.y+6<4.6: v.co.z-=.07*math.exp(-(d/.34)**4)
for p_ in g.data.polygons:p_.use_smooth=True
br=[mat('r',c,.8) for c in((.23,.055,.035),(.34,.22,.11),(.10,.14,.17),(.27,.09,.05))]
for m in br:
    n,L,p=nodes(m);t=n.new('ShaderNodeTexBrick');t.inputs['Scale'].default_value=9;c=p.inputs['Base Color'].default_value[:];t.inputs['Color1'].default_value=c;t.inputs['Color2'].default_value=(c[0]*.6,c[1]*.6,c[2]*.6,1);t.inputs['Mortar'].default_value=(c[0]*.35+.04,c[1]*.35+.04,c[2]*.35+.04,1);t.inputs['Mortar Size'].default_value=.03;tc=n.new('ShaderNodeTexCoord');mp=n.new('ShaderNodeMapping');mp.inputs['Rotation'].default_value=(math.radians(90),0,0);L.new(tc.outputs['Object'],mp.inputs[0]);L.new(mp.outputs[0],t.inputs[0]);L.new(t.outputs[0],p.inputs['Base Color'])
wood=mat('wd',(.05,.025,.013),.7);win=emit((1,.56,.2),7);roof=mat('rf',(.05,.045,.045),.9);cols=[emit(c,28) for c in((1,.08,.05),(1,.62,.15),(.1,.9,.25),(.12,.35,1))]
def bulb(x,y,z,i,r=.02): bpy.ops.mesh.primitive_uv_sphere_add(radius=r,location=(x,y,z),segments=10,ring_count=6);bpy.context.object.data.materials.append(cols[i%4])
def house(x,y,w,d,h,rh,ry,m,ch=1):
    z=gz(x,y)-.05;E=bpy.data.objects.new('e',None);bpy.context.collection.objects.link(E);E.location=(x,y,z);E.rotation_euler[2]=ry;P=[]
    P.append(box((0,0,h/2),(w,d,h),m))
    me=bpy.data.meshes.new('g');me.from_pydata([(-w/2,-d/2,h),(w/2,-d/2,h),(0,-d/2,h+rh),(-w/2,d/2,h),(w/2,d/2,h),(0,d/2,h+rh)],[],[(0,1,2),(4,3,5)]);o=bpy.data.objects.new('g',me);bpy.context.collection.objects.link(o);me.materials.append(m);P.append(o)
    L=math.hypot(w/2,rh)+.16;an=math.atan2(rh,w/2)
    for k in(-1,1):
        cx=k*(w/4+.05);cz=h+rh/2-.03;P.append(box((cx,0,cz),(L,d+.3,.05),roof,.01,(0,k*an,0)));o=box((cx,0,cz+.085),(L+.03,d+.36,.13),snow,.06,(0,k*an,0),6);P.append(o)
    for wx,wz in((-w*.27,h*.52),(w*.27,h*.52)):
        P.append(box((wx,-d/2-.012,wz),(.24,.03,.3),win));P.append(box((wx,-d/2-.03,wz),(.02,.03,.3),wood));P.append(box((wx,-d/2-.03,wz),(.24,.03,.02),wood))
        for a,b,c,e in((0,.165,.3,.04),(0,-.165,.32,.04),(-.135,0,.035,.34),(.135,0,.035,.34)): P.append(box((wx+a,-d/2-.03,wz+b),(c,.05,e),wood,.005))
        P.append(box((wx,-d/2-.06,wz-.14),(.32,.09,.05),snow,.02))
    P.append(box((0,-d/2-.02,.27),(.27,.05,.54),wood,.01));P.append(box((0,-d/2-.012,h+rh*.36),(.15,.03,.17),win))
    for sy in(-.25*d,.2*d): P.append(box((w/2+.012,sy,h*.52),(.03,.22,.28),win))
    c=box((ch*w*.27,d*.12,h+rh*.78),(.2,.2,.62),m);P.append(c);P.append(box((ch*w*.27,d*.12,h+rh*.78+.33),(.25,.25,.09),snow,.035))
    for o in P: o.parent=E
    n0=len(bpy.data.objects);k=15
    R=E.matrix_basis
    from mathutils import Matrix
    M=Matrix.Translation((x,y,z))@Matrix.Rotation(ry,4,'Z')
    for i in range(k+1):
        f=i/k*2-1;px=f*(w/2+.13);pz=h+rh*(1-abs(px)/(w/2))-.05-.02*(i%2);v=M@Vector((px,-d/2-.19,pz));bulb(*v,i)
house(-1.45,2.9,1.25,1.3,.85,.72,.3,br[0],1);house(1.5,3.3,1.35,1.3,.9,.78,-.28,br[1],-1);house(.05,5.6,1.3,1.3,.95,.8,.04,br[3],1);house(-2.9,6.0,1.3,1.2,.9,.7,.35,br[2],1);house(3.1,6.6,1.3,1.2,.9,.75,-.3,br[0],-1)
gr=mat('gr',(.012,.035,.022),.9)
def tree(x,y,k):
    z=gz(x,y)
    for i in range(11):
        r=(.56-.047*i)*k;zz=z+(.1+.15*i)*k;V=[];F=[];s_=34
        for j in range(s_): a=2*math.pi*j/s_;rr=r*(1 if j%2 else .7)*(1+random.uniform(-.2,.14));V.append((x+rr*math.cos(a),y+rr*math.sin(a),zz-(.10*k if j%2 else 0)+random.uniform(-.03,.03)*k))
        V.append((x,y,zz+.34*k));F=[(j,(j+1)%s_,s_) for j in range(s_)];me=bpy.data.meshes.new('t');me.from_pydata(V,[],F);o=bpy.data.objects.new('t',me);bpy.context.collection.objects.link(o);me.materials.append(gr)
        V2=[(x+(a-x)*.86,y+(b-y)*.86,c+.05*k) for a,b,c in V[:-1]]+[(x,y,zz+.36*k)];me=bpy.data.meshes.new('t');me.from_pydata(V2,[],F);o=bpy.data.objects.new('t',me);bpy.context.collection.objects.link(o);me.materials.append(snow)
for x,y,k in((-2.55,3.6,1.05),(2.75,4.2,1.2),(-.95,4.7,1.1),(1.25,5.0,1.0),(-3.6,4.8,1.3),(4.0,5.4,1.4),(-1.6,7.6,1.6),(1.7,8.0,1.7),(-4.6,8,1.8),(4.9,8.6,1.8),(.2,9,1.6),(-3,9.4,1.8),(3.2,9.8,1.9)): tree(x,y,k)
for x,y in((-.42,1.9),(1.05,2.5)):
    z=gz(x,y);box((x,y,z+.45),(.035,.035,.95),wood);box((x,y,z+.97),(.11,.11,.16),emit((1,.6,.25),22),.01);box((x,y,z+1.07),(.16,.16,.05),snow,.02);l=bpy.data.lights.new('p','POINT');l.energy=9;l.color=(1,.58,.25);l.shadow_soft_size=.06;o=bpy.data.objects.new('p',l);bpy.context.collection.objects.link(o);o.location=(x,y-.14,z+.97)
for x,y in((-1.3,1.95),(1.35,2.3),(.05,4.7)): 
    l=bpy.data.lights.new('p','POINT');l.energy=5;l.color=(1,.5,.18);l.shadow_soft_size=.3;o=bpy.data.objects.new('p',l);bpy.context.collection.objects.link(o);o.location=(x,y,gz(x,y)+.55)
sun=bpy.data.lights.new('s','SUN');sun.energy=.32;sun.color=(.45,.6,1);sun.angle=.05;o=bpy.data.objects.new('s',sun);bpy.context.collection.objects.link(o);o.rotation_euler=(math.radians(52),math.radians(-28),0)
cam((.1,-4.6,2.0),(math.radians(83),0,0),46,shift=(0,-.03),dof=7.6,f=.5);s.render.film_transparent=True
go(('build/real/' if q else 'build/real/draft-')+'vila.png')
