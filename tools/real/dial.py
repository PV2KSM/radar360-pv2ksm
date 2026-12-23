from common import *
q='hi' in sys.argv;N=720 if q else 480;s=reset(N,N,160 if q else 48);world((.32,.35,.4),.35)
# mostrador escovado em raios de sol (tangente radial)
def brushed(col,rough=.32,an=.85,center=(0,0)):
    m=mat('b',col,rough,1);n,L,p=nodes(m);t=n.new('ShaderNodeTangent');t.direction_type='RADIAL';t.axis='Z';L.new(t.outputs[0],p.inputs['Tangent']);p.inputs['Anisotropic'].default_value=an
    g=n.new('ShaderNodeNewGeometry');sx=n.new('ShaderNodeSeparateXYZ');at=n.new('ShaderNodeMath');at.operation='ARCTAN2';no=n.new('ShaderNodeTexNoise');no.noise_dimensions='1D';no.inputs['Scale'].default_value=90;no.inputs['Detail'].default_value=8;L.new(g.outputs['Position'],sx.inputs[0]);L.new(sx.outputs[1],at.inputs[0]);L.new(sx.outputs[0],at.inputs[1]);L.new(at.outputs[0],no.inputs['W']);mr=n.new('ShaderNodeMapRange');mr.inputs[1].default_value=.3;mr.inputs[2].default_value=.7;mr.inputs[3].default_value=rough-.07;mr.inputs[4].default_value=rough+.1;L.new(no.outputs[0],mr.inputs[0]);L.new(mr.outputs[0],p.inputs['Roughness']);return m
navy=brushed((.035,.075,.16));lathe([(0,0),(.86,0),(.885,-.012),(1.0,-.012)],navy,256,'Z')
st=mat('steel',(.86,.87,.9),.14,1);dark=mat('dk',(.012,.016,.026),.5)
lathe([(1.02,-.02),(1.02,.1),(.99,.1),(.965,.02),(.965,-.02)],mat('rehaut',(.02,.028,.045),.35),256,'Z')
for i in range(12):
    if i in(3,): continue
    a=math.radians(90-30*i);sub=i in(6,9)
    r0,r1=(.8,.87) if sub else (.66,.87);w=.05 if i else .036
    for off in((-.034,.034) if i==0 else (0,)):
        me=bpy.data.meshes.new('i');h=.035;W=w/2;b=.62
        v=[(r0,-W,0),(r1,-W,0),(r1,W,0),(r0,W,0),(r0+.012,-W*b,h*.8),(r1-.012,-W*b,h*.8),(r1-.012,W*b,h*.8),(r0+.012,W*b,h*.8),(r0+.03,0,h),(r1-.03,0,h)]
        me.from_pydata(v,[],[(0,1,5,4),(2,3,7,6),(1,2,6,5),(3,0,4,7),(4,5,9,8),(6,7,8,9),(5,6,9),(7,4,8)]);o=bpy.data.objects.new('i',me);bpy.context.collection.objects.link(o);me.materials.append(st);o.rotation_euler[2]=a;o.location=(-math.sin(a)*off,math.cos(a)*off,.001)
# submostradores com sulcos concentricos
for cx,cy in((0,-.42),(-.42,0)):
    pr=[(.0,.003)];
    k=26
    for j in range(k): r=.02+.22*j/k; pr+=[(r,.003),(r+.22/k/2,.0055)]
    pr+=[(.245,.003),(.25,.012),(.262,.012),(.267,.001)]
    o=lathe(pr[:-4],mat('sub',(.02,.04,.085),.3,.9),128,'Z');o.location=(cx,cy,.002);o=lathe(pr[-4:],st,128,'Z');o.location=(cx,cy,.002)
# janela da data
o=box((.665,0,.004),(.25,.15,.012),st,.012);box((.665,0,.0085),(.215,.115,.008),mat('w',(.86,.86,.84),.6),.002)
area((-2.4,2.6,3.4),(0,0,0),1.5,120,(1,.98,.95));area((2.8,1.0,2.6),(0,0,0),1.0,34,(.8,.9,1),2.6);area((0,-3.2,2.2),(0,0,0),2.4,34,(1,.93,.85),.6)
cam((0,0,6),(0,0,0),50,ortho=2.0);go(('build/real/' if q else 'build/real/draft-')+'dial.png')
