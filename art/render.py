# Draws the 3D objects of the app with Blender (pip install bpy). Usage: python render.py name size samples out.png
# Then pack.py makes the files in app/art.
import bpy,sys,math,random
from mathutils import Vector
name,size,spp,out=sys.argv[-4],int(sys.argv[-3]),int(sys.argv[-2]),sys.argv[-1]
bpy.ops.wm.read_factory_settings(use_empty=True); S=bpy.context.scene
S.render.engine='CYCLES'; S.cycles.samples=spp; S.cycles.use_denoising=True; S.render.film_transparent=True
S.render.resolution_x=S.render.resolution_y=size; S.render.image_settings.file_format='PNG'; S.render.image_settings.color_mode='RGBA'
S.view_settings.view_transform='Standard'; S.cycles.max_bounces=10; S.render.threads_mode='AUTO'
def lin(h): 
    c=[int(h[i:i+2],16)/255 for i in (0,2,4)]; return [x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4 for x in c]+[1]
def mat(h,rough=.35,metal=0,sss=.0,coat=.4,trans=0,ior=1.45,emit=0):
    m=bpy.data.materials.new('m'); m.use_nodes=True; b=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'); I=b.inputs
    I['Base Color'].default_value=lin(h); I['Roughness'].default_value=rough; I['Metallic'].default_value=metal; I['IOR'].default_value=ior
    for k,v in (('Coat Weight',coat),('Coat Roughness',.12),('Transmission Weight',trans),('Subsurface Weight',sss),('Emission Strength',emit)):
        if k in I: I[k].default_value=v
    if 'Emission Color' in I: I['Emission Color'].default_value=lin(h)
    return m
def fin(o,m,sub=0,bev=0):
    o.data.materials.append(m)
    if bev: b=o.modifiers.new('b','BEVEL'); b.width=bev; b.segments=8
    if sub: s=o.modifiers.new('s','SUBSURF'); s.levels=s.render_levels=sub
    if hasattr(o.data,'polygons'):
        for p in o.data.polygons: p.use_smooth=True
    return o
def add(op,m,sub=0,bev=0,rot=(0,0,0),scale=(1,1,1),loc=(0,0,0),**k):
    op(location=loc,rotation=rot,**k); o=bpy.context.object; o.scale=scale; bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); return fin(o,m,sub,bev)
P=bpy.ops.mesh
def tube(pts,r,m,closed=False):
    c=bpy.data.curves.new('c','CURVE'); c.dimensions='3D'; c.bevel_depth=r; c.bevel_resolution=12; c.resolution_u=32; c.use_fill_caps=True
    s=c.splines.new('BEZIER'); s.bezier_points.add(len(pts)-1); s.use_cyclic_u=closed
    for p,q in zip(s.bezier_points,pts): p.co=q; p.handle_left_type=p.handle_right_type='AUTO'
    o=bpy.data.objects.new('c',c); S.collection.objects.link(o); c.materials.append(m)
    if not closed:
        for q in (pts[0],pts[-1]): add(P.primitive_uv_sphere_add,m,radius=r,loc=q,segments=48,ring_count=24)
    return o
def light(loc,e,s,c='ffffff'):
    d=bpy.data.lights.new('l','AREA'); d.energy=e; d.size=s; d.color=lin(c)[:3]; o=bpy.data.objects.new('l',d); o.location=loc; S.collection.objects.link(o)
    o.rotation_euler=(-Vector(loc)).to_track_quat('-Z','Y').to_euler()
exec(open(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'shapes.py')).read()); SH[name]()
w=bpy.data.worlds.new('w'); S.world=w; w.use_nodes=True; bg=next(n for n in w.node_tree.nodes if n.type=='BACKGROUND'); bg.inputs[0].default_value=lin('dfe6f5'); bg.inputs[1].default_value=.42
light((-4,-3.5,5),360,2.2,'fff4e6'); light((4.5,-2,1.5),120,3,'ffd9ec'); light((1,4,4),230,2.5,'dfeaff'); light((0,-6,-3),40,4,'ffe2c4')
c=bpy.data.cameras.new('c'); c.lens=98; o=bpy.data.objects.new('c',c); o.location=(0,-10.5,3.2); o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler(); S.collection.objects.link(o); S.camera=o
S.render.filepath=out; bpy.ops.render.render(write_still=True)
