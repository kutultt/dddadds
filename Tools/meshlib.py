"""Mesh builders in centimetres. Run from Blender in background mode."""
import os, math, bpy, bmesh
import numpy as np
from math import pi, sin, cos, sqrt
from mathutils import Vector, Matrix
from pathlib import Path

OUT = Path(os.environ.get('CHEESE_OUTPUT', Path(__file__).resolve().parent.parent/'Saved'/'MeadowArt'))
OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)

def rgb(code,rough=.74):
    v = np.array(list(bytes.fromhex(code)))/255.
    return np.array([*np.where(v>.04045, ((v+.055)/1.055)**2.4,v/12.92),rough])
def mix(a,b,t):
    return a+(b-a)*np.clip(t,0.,1.)
def tint(c,t):
    return c*np.array([t,t,t,1.])
def smooth(t):
    t=np.clip(t,0.,1.)
    return t*t*(3.-2.*t)

class Mesh:
    def __init__(self):
        self.v=[]; self.f=[]; self.c=[]; self.sharp=[]
    def vert(self,v,c):
        self.v.append(v); self.c.append(c)
        return len(self.v)-1
    def face(self,vs,sharp=False):
        if sharp: self.sharp.append(len(self.f))
        self.f.append(vs)
    def bands(self,rings,sharp=False,cap=True):
        for low,high in zip(rings,rings[1:]):
            for j in range(len(low)):
                self.face((low[j-1],low[j],high[j],high[j-1]),sharp)
        if cap:
            self.face(rings[0][::-1],sharp); self.face(rings[-1],sharp)
    def oval(self,center,r,c,n=24,m=14,rot=None,sharp=False):
        rings=[]
        for i in range(m+1):
            a=pi*(i/m-.5)*.997
            ring=[]
            for j in range(n):
                b=j*2*pi/n
                p=Vector((r[0]*cos(b)*cos(a),r[1]*sin(b)*cos(a),r[2]*sin(a)))
                if rot is not None: p=rot@p
                pos=Vector(center)+p
                ring.append(self.vert(tuple(pos),c(*pos) if callable(c) else c))
            rings.append(ring)
        self.bands(rings,sharp)
    def tube(self,pts,radii,col,n=12,sharp=False):
        rings=[]
        ref=Vector((0,1,0))
        for i,point in enumerate(pts):
            d=(Vector(pts[min(i+1,len(pts)-1)])-Vector(pts[max(0,i-1)])).normalized()
            if abs(ref.dot(d))>.99: ref=d.orthogonal()
            u=ref.cross(d).normalized()
            ref=d.cross(u)
            ring=[]
            for j in range(n):
                a=2*pi*j/n
                p=Vector(point)+float(radii[i])*(cos(a)*u+sin(a)*ref)
                ring.append(self.vert(tuple(p),col[i] if isinstance(col,list) else col))
            rings.append(ring)
        self.bands(rings,sharp)
    def curve(self,pts,rs,col,n=12,steps=5):
        data=np.array([(*p,r) for p,r in zip(pts,rs)])
        path=[]
        for i in range(len(pts)-1):
            a,b,c,d=data[max(i-1,0)],data[i],data[i+1],data[min(i+2,len(pts)-1)]
            for u in np.arange(steps)/steps:
                path.append(.5*(2*b+(c-a)*u+(2*a-5*b+4*c-d)*u**2+(-a+3*b-3*c+d)*u**3))
        path.append(data[-1])
        self.tube([v[:3] for v in path],[v[3] for v in path],col,n)
    def box(self,ctr,dims,c,rot=None):
        rings=[]
        for h in (-1,1):
            ring=[]
            for x,y in ((-1,-1),(1,-1),(1,1),(-1,1)):
                p=Vector((x*dims[0]*.5,y*dims[1]*.5,h*dims[2]*.5))
                if rot is not None: p=rot@p
                ring.append(self.vert(tuple(Vector(ctr)+p),c))
            rings.append(ring)
        self.bands(rings,True)
    def save(self,name,ratio=1.):
        me=bpy.data.meshes.new(name)
        me.from_pydata((np.array(self.v)*.01).tolist(),[],self.f)
        me.update()
        shade=np.ones(len(me.polygons),dtype=bool)
        shade[self.sharp]=False
        me.polygons.foreach_set('use_smooth',shade)
        ca=me.color_attributes.new(name="Paint",type='FLOAT_COLOR',domain='POINT')
        ca.data.foreach_set('color',np.array(self.c,dtype=np.float32).ravel())
        me.color_attributes.active_color=ca
        me.color_attributes.render_color_index=0
        bm=bmesh.new()
        bm.from_mesh(me)
        if name != 'SM_Valley':
            bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
        bm.to_mesh(me); bm.free()
        ob=bpy.data.objects.new(name,me)
        bpy.context.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT')
        ob.select_set(True)
        bpy.context.view_layer.objects.active=ob
        if ratio<1:
            mod=ob.modifiers.new('Adaptive triangles','DECIMATE')
            mod.ratio=ratio
            bpy.ops.object.modifier_apply(modifier=mod.name)
        # Project each face on its dominant plane. This supplies non-degenerate
        # UV derivatives to the engine even though the pigment is vertex paint.
        me=ob.data
        uv=me.uv_layers.new(name='Local')
        coords=np.array([tuple(v.co) for v in me.vertices])
        corners=np.empty(len(me.loops),dtype=np.int32)
        me.loops.foreach_get('vertex_index',corners)
        axes=np.repeat([max(range(3),key=lambda i: abs(f.normal[i])) for f in me.polygons],
                       [f.loop_total for f in me.polygons])
        result=np.column_stack([coords[corners,(axes+offset)%3] for offset in [1,2]])
        uv.data.foreach_set('uv',result.astype(np.float32).ravel())
        bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,apply_unit_scale=True,
            apply_scale_options='FBX_SCALE_NONE',path_mode='STRIP',axis_forward='-Z',axis_up='Y',
            mesh_smooth_type='FACE',colors_type='LINEAR',prioritize_active_color=True,bake_anim=False)
        print("Export",name,len(ob.data.vertices),tuple(round(x*100,2) for x in ob.dimensions))
        return ob

class Sculpt:
    """Smooth distance-field sculpt. Extract one vertex per boundary cell."""
    def __init__(self,lo,hi,step):
        self.step=step
        self.axes=[np.arange(a,b,step,dtype=np.float32) for a,b in zip(lo,hi)]
        self.d=np.full(tuple(map(len,self.axes)),1000,dtype=np.float32)
    def apply(self,lo,hi,fn,k=0,cut=False):
        region=tuple(slice(*a.searchsorted([l-k-2*self.step,h+k+2*self.step])) for a,l,h in zip(self.axes,lo,hi))
        old=self.d[region]
        new=fn(*np.ix_(*(a[s] for a,s in zip(self.axes,region))))
        if cut: old*=-1
        v=np.minimum(old,new)
        if k: v-=np.maximum(k-np.abs(old-new),0)**2/(4*k)
        old[:]=-v if cut else v
    def oval(self,p,r,k,cut=False):
        self.apply(np.subtract(p,r),np.add(p,r),lambda x,y,z: (np.sqrt(((x-p[0])/r[0])**2+((y-p[1])/r[1])**2+((z-p[2])/r[2])**2)-1)*min(r),k,cut)
    def limb(self,a,b,r,s,k):
        delta=np.subtract(b,a); length=delta@delta
        def line(x,y,z):
            x,y,z=x-a[0],y-a[1],z-a[2]
            u,v,w=delta
            t=np.clip((x*u+y*v+z*w)/length,0,1)
            return np.sqrt((x-u*t)**2+(y-v*t)**2+(z-w*t)**2)-r-(s-r)*t
        self.apply(np.minimum(a,b)-max(r,s),np.maximum(a,b)+max(r,s),line,k)
    def surface(self,mesh,paint):
        neg=self.d<0
        verts=np.zeros((*self.d.shape,4),dtype=np.float32)
        edges=[]
        for i in range(3):
            ix=np.where(np.diff(neg,axis=i))
            e=np.eye(3,dtype=int)
            a=self.d[ix]
            start=np.column_stack(ix)
            b=self.d[tuple((start+e[i]).T)]
            pos=start+(a/(a-b))[:,None]*e[i]
            quads=np.stack([start,start-e[i-2],start-e[i-2]-e[i-1],start-e[i-1]],axis=1)
            for q in quads.transpose(1,0,2):
                verts[tuple(q.T)]+=np.column_stack((pos,np.ones(len(a))))
            edges.append(quads)
        used=verts[:,:,:,3]>0
        points=verts[used]
        ids=np.empty_like(self.d,dtype=np.int32)
        ids[used]=np.arange(len(points))+len(mesh.v)
        points=points[:,:3]/points[:,3:]*self.step+np.array([a[0] for a in self.axes])
        mesh.v.extend(points.tolist())
        mesh.c.extend(paint(*points.T).tolist())
        for q in edges:
            mesh.f.extend(ids[tuple(q.transpose(2,0,1))].tolist())



