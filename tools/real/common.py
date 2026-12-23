import bpy,math,random,sys
from mathutils import Vector
def reset(w,h,samples,transp=False):
    bpy.ops.wm.read_factory_settings(use_empty=True);s=bpy.context.scene;s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=samples;s.cycles.use_denoising=True
    try: s.cycles.denoiser='OPENIMAGEDENOISE'
    except Exception as e: print(e)
    s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_threshold=.02;s.cycles.max_bounces=8;s.render.resolution_x=w;s.render.resolution_y=h;s.render.film_transparent=transp;s.view_settings.view_transform='AgX';s.render.image_settings.file_format='PNG';s.render.threads_mode='AUTO'
    s.world=bpy.data.worlds.new('w');return s
def world(col,st,hdr=None,rot=0):
    w=bpy.context.scene.world;w.use_nodes=True;n=w.node_tree.nodes;b=n.get('Background') or n.new('ShaderNodeBackground');b.inputs[0].default_value=(*col,1);b.inputs[1].default_value=st
    if not n.get('World Output'):
        o=n.new('ShaderNodeOutputWorld');w.node_tree.links.new(b.outputs[0],o.inputs[0])
    if hdr:
        t=n.new('ShaderNodeTexEnvironment');t.image=bpy.data.images.load(hdr);m=n.new('ShaderNodeMapping');c=n.new('ShaderNodeTexCoord');m.inputs['Rotation'].default_value[2]=rot;L=w.node_tree.links;L.new(c.outputs['Generated'],m.inputs[0]);L.new(m.outputs[0],t.inputs[0]);L.new(t.outputs[0],b.inputs[0])
def mat(name,col,rough=.5,metal=0,**k):
    m=bpy.data.materials.new(name);m.use_nodes=True;p=m.node_tree.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=(*col,1);p.inputs['Roughness'].default_value=rough;p.inputs['Metallic'].default_value=metal
    for a,b in k.items(): p.inputs[a.replace('_',' ')].default_value=b
    return m
def nodes(m): return m.node_tree.nodes,m.node_tree.links,m.node_tree.nodes['Principled BSDF']
def emit(col,st): return mat('e',(0,0,0),1,0,Emission_Color=(*col,1),Emission_Strength=st)
def lathe(prof,mt,seg=192,axis='Y',close=False):
    v=[];f=[];n=len(prof)
    for i in range(seg):
        a=2*math.pi*i/seg
        for r,d in prof: v.append((r*math.cos(a),d,r*math.sin(a)) if axis=='Y' else (r*math.cos(a),r*math.sin(a),d))
    for i in range(seg):
        for j in range(n if close else n-1): f.append((i*n+j,i*n+(j+1)%n,((i+1)%seg)*n+(j+1)%n,((i+1)%seg)*n+j))
    me=bpy.data.meshes.new('l');me.from_pydata(v,[],f);me.update();o=bpy.data.objects.new('l',me);bpy.context.collection.objects.link(o);me.materials.append(mt)
    for p in me.polygons:p.use_smooth=True
    return o
def box(loc,size,mt,bev=.0,rot=(0,0,0),seg=4):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc,rotation=rot);o=bpy.context.object;o.scale=size;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.data.materials.append(mt)
    if bev: b=o.modifiers.new('b','BEVEL');b.width=bev;b.segments=seg;[setattr(p,'use_smooth',True) for p in o.data.polygons]
    return o
def area(loc,target,size,power,col=(1,1,1),sy=None):
    l=bpy.data.lights.new('a','AREA');l.energy=power;l.size=size;l.color=col
    if sy: l.shape='RECTANGLE';l.size_y=sy
    o=bpy.data.objects.new('a',l);bpy.context.collection.objects.link(o);o.location=loc;o.rotation_euler=(Vector(target)-Vector(loc)).to_track_quat('-Z','Y').to_euler();return o
def cam(loc,rot,lens=50,ortho=None,shift=(0,0),dof=None,f=2.8):
    c=bpy.data.cameras.new('c');o=bpy.data.objects.new('c',c);bpy.context.collection.objects.link(o);o.location=loc;o.rotation_euler=rot;c.lens=lens;c.shift_x,c.shift_y=shift
    if ortho:c.type='ORTHO';c.ortho_scale=ortho
    if dof:c.dof.use_dof=True;c.dof.focus_distance=dof;c.dof.aperture_fstop=f
    bpy.context.scene.camera=o;return o
def go(path):
    bpy.context.scene.render.filepath=path;bpy.ops.render.render(write_still=True)
