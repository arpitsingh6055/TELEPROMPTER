# one function for each object; render.py runs this file
def mic():      # a hand microphone, tilted
    from mathutils import Matrix
    y=mat('ffb21a',.3); p=mat('ff8fae',.36); g=mat('ffcf5c',.26); d=mat('4a2a7a',.3)
    n0=set(bpy.data.objects)
    add(P.primitive_uv_sphere_add,g,radius=.86,loc=(0,0,1.0),segments=96,ring_count=48)
    for k in range(-3,4): 
        z=k*.235; q=math.sqrt(max(.01,.87**2-z*z)); add(P.primitive_torus_add,y,major_radius=q,minor_radius=.045,loc=(0,0,1.0+z),major_segments=128,minor_segments=24)
    add(P.primitive_cylinder_add,d,bev=.1,radius=.74,depth=.34,loc=(0,0,.32),vertices=128)
    add(P.primitive_cone_add,p,bev=.14,radius1=.40,radius2=.64,depth=2.1,loc=(0,0,-.85),vertices=128)
    add(P.primitive_cylinder_add,d,bev=.05,radius=.2,depth=.12,loc=(0,-.585,-.35),rot=(math.pi/2-.1,0,0),vertices=64)
    M=Matrix.Rotation(-.62,4,'Y')@Matrix.Rotation(.25,4,'X')
    for o in set(bpy.data.objects)-n0: o.matrix_world=Matrix.Translation((-.1,0,.0))@M@o.matrix_world
def stack():      # soft slabs, growing
    cs=['4a5bff','8c9bff','ffd23f']
    for i,(x,h) in enumerate([(-.95,.9),(0,1.65),(.95,2.5)]): add(P.primitive_cube_add,mat(cs[2-i],.33),bev=.26,size=1,scale=(.82,.95,h),loc=(x,0,-1.3+h/2),rot=(0,0,.0))
    add(P.primitive_uv_sphere_add,mat('fff3e6',.2),radius=.44,loc=(-.95,-.05,.08),segments=96,ring_count=48); add(P.primitive_torus_add,mat('ff8fae',.3),major_radius=.36,minor_radius=.16,loc=(0,-.1,.72),rot=(1.1,.3,0),major_segments=96,minor_segments=48)
def bubble():      # speech bubble with three beads
    t=mat('ff7a45',.3); w_=mat('ffffff',.25); y=mat('5b2a86',.28)
    add(P.primitive_cube_add,t,bev=.52,size=1,scale=(2.7,1.15,1.9),loc=(0,0,.25),rot=(0,0,.22)); tube([(-.85,-.1,-.45),(-.95,-.15,-.95),(-1.25,-.2,-1.2)],.22,t)
    for i,m in enumerate((w_,y,w_)): add(P.primitive_uv_sphere_add,m,radius=.25,loc=(-.68+i*.68,-.72+(i-1)*.15,.28),segments=64,ring_count=32)
def group(fn,rx,ry,rz,d=(0,0,0)):
    from mathutils import Matrix
    n0=set(bpy.data.objects); fn(); M=Matrix.Translation(d)@Matrix.Rotation(rz,4,'Y')@Matrix.Rotation(rx,4,'X')@Matrix.Rotation(ry,4,'Z')
    for o in set(bpy.data.objects)-n0: o.matrix_world=M@o.matrix_world
def box(m,s,l,bev=.14): return add(P.primitive_cube_add,m,bev=bev,size=1,scale=s,loc=l)
def coil():
    a=mat('ffb21a',.3); b=mat('fff4ee',.36); w_=mat('ff5f8f',.3)
    add(P.primitive_cylinder_add,a,bev=.32,radius=1.02,depth=1.5,loc=(0,.1,-.55),rot=(.12,.1,0),vertices=160)
    n=26; tube([((1.05+.1*math.sin(3*t))*math.cos(t),.95*math.sin(t),.62+.42*math.sin(2*t+.4)) for t in [i*2*math.pi/n for i in range(n)]],.43,b,True)
    add(P.primitive_uv_sphere_add,w_,radius=.42,loc=(.1,-.1,.95),segments=96,ring_count=48)
def flag():
    r=mat('17b3a0',.3); w_=mat('f4fffc',.35); y=mat('ffc42e',.3)
    for i,(q,m) in enumerate(((1.35,r),(.98,w_),(.6,r),(.25,w_))): add(P.primitive_cylinder_add,m,bev=.09,radius=q,depth=.42,loc=(0,-.17*i,0),rot=(math.pi/2-.18,0,.35),vertices=160)
    tube([(.1,-.75,.05),(.95,-1.35,.95)],.07,y); add(P.primitive_uv_sphere_add,y,radius=.26,loc=(1.0,-1.38,1.0),segments=64,ring_count=32)
def page():
    def f():
        box(mat('4f8dff',.32),(1.9,.34,2.5),(0,0,0),.16); w_=mat('ffffff',.3)
        for i,l in enumerate((1.2,1.2,.7)): box(w_,(l,.16,.2),(-(1.2-l)/2,-.2,.45-i*.45),.07)
        box(mat('ffd23f',.3),(.5,.18,.5),(-.35,-.2,.92),.12)
    group(f,-.08,.45,.14)
def clip():
    def f():
        box(mat('8a63f2',.32),(2.0,.34,2.5),(0,0,-.05),.17); box(mat('fff6ff',.35),(1.55,.2,1.95),(0,-.16,-.15),.1); box(mat('ffb21a',.28),(.95,.36,.42),(0,-.2,1.12),.15)
        for i,l in enumerate((1.05,1.05,.6)): box(mat('c9b6ff',.3),(l,.12,.17),(-(1.05-l)/2,-.28,.3-i*.42),.06)
    group(f,-.08,-.4,-.12)
def pencil():
    def f():
        add(P.primitive_cylinder_add,mat('24b47e',.3),bev=.1,radius=.46,depth=1.9,loc=(0,0,.25),vertices=128); add(P.primitive_cylinder_add,mat('fff1da',.35),bev=.05,radius=.47,depth=.22,loc=(0,0,1.28),vertices=128); add(P.primitive_cylinder_add,mat('ff6f8f',.35),bev=.2,radius=.46,depth=.55,loc=(0,0,1.62),vertices=128)
        add(P.primitive_cone_add,mat('ffdca6',.4),bev=.03,radius1=.12,radius2=.45,depth=.8,loc=(0,0,-1.1),vertices=128); add(P.primitive_uv_sphere_add,mat('2b2540',.3),radius=.155,loc=(0,0,-1.5),segments=48,ring_count=24)
    group(f,.1,0,.68)
def deck():
    def f():
        box(mat('ff7a45',.32),(2.7,.32,1.85),(0,0,.25),.17); box(mat('fff5ec',.32),(2.3,.2,1.45),(0,-.12,.25),.1)
        for i,h in enumerate((.35,.62,.95)): box(mat(('ffd23f','ff8fae','5b6cff')[i],.3),(.34,.2,h),(-.55+i*.55,-.26,-.28+h/2),.09)
        tube([(0,.05,-.7),(0,.05,-1.25)],.1,mat('4a2a7a',.3)); box(mat('4a2a7a',.3),(1.2,.6,.2),(0,.05,-1.35),.09)
    group(f,-.04,.35,-.05)
SH=dict(mic=mic,coil=coil,stack=stack,bubble=bubble,flag=flag,page=page,clip=clip,pencil=pencil,deck=deck)
