"""Blender -b --factory-startup -P rider.py"""
import sys, os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from meshlib import *

def wheel():
    # Both pieces turn about Y. Their seam is modelled, but the rolling radius
    # stays 70 cm. The golden rind curls round onto a lighter cut face.
    m=Mesh()
    ca,sa=cos(.31),sin(.31)
    def slice_line(x,z):
        return abs(z*ca-x*sa)*.889 - (x*ca+z*sa)*.458
    def rounded_max(a,b,k):
        return np.maximum(a,b)+np.maximum(k-abs(a-b),0)**2/(4*k)
    for piece in (1,-1):
        f=Sculpt((-74,-28,-74),(74,28,74),.65)
        half=21 if piece>0 else 19.8
        def edge(x,y,z):
            r=np.hypot(x,z)-62
            h=abs(y)-half+8
            rim=np.hypot(np.maximum(r,0),np.maximum(h,0))+np.minimum(np.maximum(r,h),0)-8
            return rounded_max(rim,.74-piece*slice_line(x,z),6.)
        f.apply((-71,-23,-71),(71,23,71),edge)
        for side in (-1,1):
            for x,z,r in [(-36,29,7.7),(-19,40,3.4),(-37,-21,4.4),(5,-36,8.7),
                          (22,-44,3.2),(12,44,4.5),(45,7,5.0),(33,16,2.4)]:
                f.oval((x,side*(half+.32*r),z),(r,.85*r,r),min(1.8,.28*r),True)
        for a,y,r in [(17,-5,4.6),(78,4,6.2),(91,-6,2.9),(166,-3,5.8),
                      (222,7,3.9),(280,-4,7.),(293,2,2.6),(328,5,3.8)]:
            a=math.radians(a)
            f.oval(((70+.32*r)*cos(a),y,(70+.32*r)*sin(a)),(r,r,r),r*.28,True)
        def paint(x,y,z):
            d=np.hypot(x,z)
            line=piece*slice_line(x,z)
            depth=np.minimum(70-d,half-np.abs(y))
            face=mix(rgb("FFB41B",.43),rgb("FFE46A" if piece>0 else "FFEE8B",.47),smooth((68-d)/13)[:,None])
            face=mix(face,rgb("FF9C12",.43),(.35*smooth((abs(y)-9)/6)*smooth((d-64)/5))[:,None])
            cavity=smooth((depth-.65)/4)*smooth((line-3)/4)
            face=mix(face,rgb("E8780A",.55),cavity[:,None])
            cut=mix(rgb("DD710E"),rgb("FFCC42"),smooth((line-1)/2.6)[:,None])
            return mix(face,cut,smooth((4.3-line)/3.7)[:,None])
        f.surface(m,paint)
    m.save('SM_Butterwheel',.25)

def brush_coat(obj,eye_c=(9,12,88.5)):
    """Short combed locks, sharing the existing UV, material and skeletal draw.
    A tuft inherits the influences of the skin under its root, even at joints.
    """
    import random
    rng=random.Random(115)
    rr=rng.uniform
    me=obj.data
    bm=bmesh.new()
    bm.from_mesh(me)
    bm.normal_update()
    # Keep the hair out of the eye sockets, nose, whiskers, paw pads and ear cups.
    color=bm.verts.layers.float_color['Paint']
    uv=bm.loops.layers.uv.active
    anchors=bm.verts.layers.int.new('CoatRoot')
    roots=[]
    for v in bm.verts:
        x,y,z=v.co*100
        a=abs(y)
        if v[color][3]<.87 or (z<61 and a>24) or (z>74 and x>13 and z<96 and a<20):
            continue
        # Fur stops at the lid ring, so white fur reaches the eyelid.
        if (x-eye_c[0])**2+(a-eye_c[1])**2+(z-eye_c[2])**2<22: continue
        # The broadest naps are on the cheek silhouette, brow tuft and nape.
        cheek=z>64 and z<84 and a>19
        tuft=z>106 and abs(x-4)<8 and a<7
        ear=z>88 and a>24
        area=sum(face.calc_area() for face in v.link_faces)*1.e4/3
        density=.96 if cheek or tuft else .8 if ear else .70
        if rng.random() < min(.93,density*area): roots.append((v,cheek,tuft,ear))
    bm.verts.index_update()
    for v,cheek,tuft,ear in roots:
        x,y,z=v.co*100
        n=v.normal.copy()
        if n.length_squared < .96: continue
        sign=1 if y>0 else -1
        if tuft:
            direction=(-.85,.47,.2)
        elif ear:
            direction=(-.32,sign*.8,.27)
        elif z>62:
            direction=(-1,.67*sign,(z-93)*.064)
        elif z<10:
            direction=(-.5,sign*.12,-.5)
        elif abs(y)>14:
            direction=(.13,sign*.77,-1)
        else:
            direction=(-.25,sign*.13,-1)
        comb=Vector(direction)+Vector((rr(-.23,.23),rr(-.23,.23),rr(-.19,.19)))
        across=comb.cross(n)
        if across.length_squared<.001: continue
        across.normalize()
        along=n.cross(across)
        k=rr(.76,1.24)*(1.23 if tuft else .96 if cheek else .5 if ear else .72)
        k=min(k,.74) if z<61 and abs(y)>11 else k
        half=across*rr(.19,.43)
        sweep=along*rr(1.03,1.58)+across*rr(-.26,.26)
        # Four points, two triangles, outward-facing. The heel disappears into the
        # base coat. Each tip continues the line of the fur past the silhouette.
        base=-n*.23
        mid=sweep*.49+n*.59
        tip=sweep+n*rr(.5,.95)
        shade=rr(.97,1.09)
        verts=[]
        for j,offset in enumerate([base-half,base+half,mid+half*.47,tip]):
            h=bm.verts.new(v.co+offset*(k*.01))
            h[anchors]=v.index+1
            c=v[color]
            gain=shade*(.99 if j<2 else 1.05 if j==2 else 1.12)
            h[color]=(min(1,c[0]*gain),min(1,c[1]*gain),min(1,c[2]*gain),.99)
            verts.append(h)
        for indices in ((0,1,2),(0,2,3)):
            face=bm.faces.new([verts[j] for j in indices])
            face.smooth=True
            for loop,j in zip(face.loops,indices):
                loop[uv].uv=((0,0),(1,0),(.70,.49),(.44,1))[j]
    bm.to_mesh(me)
    bm.free()
    me.update()
    # Blend the shading of each lock into the coat. A normal following each
    # individual triangle would sparkle whenever the character turns.
    anchors=me.attributes['CoatRoot'].data
    normals=[v.normal.copy() for v in me.vertices]
    for i,entry in enumerate(anchors):
        if entry.value:
            normals[i]=normals[entry.value-1].lerp(normals[i],.11).normalized()
    me.normals_split_custom_set_from_vertices(normals)
    print('Fur:',len(roots),'locks,',len(me.vertices),'total skinned vertices')

def mouse(white=False):
    m=Mesh()
    fur=rgb("FBF7EE" if white else "797B86",.99)
    light=rgb("FFFFFF" if white else "EFE6DB",.98)
    pink=rgb("F7C0B5",.78)
    palms=rgb("F7C9B8",.75)
    ivory=rgb("FFF8DC",.45)
    f=Sculpt((-25,-37,-3),(38,37,113),.52)
    # Tapered muzzle and shallow sloped forehead, with the orbit on the
    # side of the skull. Find the skin at eye height before carving the rim.
    f.oval((-3.5,0,87.5),(15.5,14.5,17.5),3)
    f.oval((1.5,0,82.0),(13.5,13.0,12.5),4.3)
    f.oval((9.5,0,83.0),(11.0,9.6,8.2),4.4)
    f.oval((17.5,0,80.6),(10.5,6.4,5.2),3.7)
    # Plump barrel torso: no neck, round belly, heavy rump; widest at mid-chest.
    f.oval((4,0,61),(13.4,13,10),7)
    f.oval((7,0,66),(12.5,11,9),7)
    f.oval((3,0,51),(16.2,15.8,12.5),8)
    f.oval((1,0,38),(15.6,15.2,11.5),7)
    f.oval((-3,0,24),(13.4,12.6,11.5),7)
    f.oval((-9,0,25.5),(10,9,11.5),6)
    r=np.arange(12,23,.04)
    ray=np.column_stack((2+r*cos(.73),r*sin(.73),np.full(len(r),88.35)))
    grid=np.rint((ray-np.array([a[0] for a in f.axes]))/f.step).astype(int)
    skin=np.flatnonzero(f.d[tuple(grid.T)]>=0)[0]
    ex,ey,ez=ray[skin]
    ijk=grid[skin]
    normal=np.array([f.d[tuple(ijk+d)]-f.d[tuple(ijk-d)] for d in np.eye(3,dtype=int)])
    normal/=np.linalg.norm(normal)
    for s in [-1,1]:
        f.oval((23.5,2.6*s,79.6),(5.0,3.8,3.6),2.5)
        f.oval((ex,ey*s,ez),(2.8,2.8,2.7),.85,True)
        f.oval((-7,7.5*s,27),(8,7,10),5.5)
        # Thigh: big rounded mass aimed forward-down, knee hidden in the body
        # silhouette. Shin sweeps back-down to a slight heel; a narrow flat
        # foot lies forward along the floor. No knee ball, no pinched ankle.
        f.limb((-6,10.5*s,30),(7,11*s,15),9.5,5,5.5)
        f.limb((7,11*s,15),(-3.5,10*s,4),4.6,3.0,4.5)
        f.oval((-4.8,10*s,3.0),(3.2,2.8,2.7),3)
        f.limb((-4.8,10*s,1.8),(9.6,10*s,1.6),1.8,1.5,2.0)
        f.oval((2.5,12.5*s,55.5),(4.4,3.8,4.0),3.0)
        f.limb((2,12.5*s,56),(5,17*s,50.5),3.6,2.6,3.0)
        f.oval((5,16.5*s,50.8),(3.0,2.7,2.8),2.4)
        f.limb((5,17*s,50.5),(13,12*s,45.5),2.5,1.7,2.2)
        f.oval((16.5,10*s,44.5),(3.0,2.4,2.6),1.4)
    def paint(x,y,z):
        a=np.abs(y)
        belly=smooth((1-(y/14)**2-((z-36)/15)**2)*2.2)*smooth((x-5)/6)
        chin=smooth((83-z)/6)*smooth((x-9)/12)*smooth((z-62)/9)
        cheeks=smooth((x-16)/9)*smooth((86-z)/7)
        color=mix(fur,light,np.maximum.reduce([belly,chin*.75,cheeks])[:,None])
        # Pink skin only on the sole; white fur reaches the heel and the foot top.
        color=mix(color,palms,smooth((2.4-z)/1.2)[:,None])
        paw=smooth((1.15-((x-16.5)/3.8)**2-((a-10)/3.2)**2-((z-44.5)/3.2)**2)*2.0)
        color=mix(color,palms,(.95*paw)[:,None])
        orbit=np.sqrt((x-ex)**2+(a-ey)**2+(z-ez)**2)
        # Thin pink lid ring instead of the old dark socket circle.
        lid=smooth((orbit-2.9)/.5)*smooth((4.3-orbit)/.7)
        color=mix(color,rgb('F2B4AA',.85),(.85*lid)[:,None])
        ao=1-.06*np.exp(-((z-63)/7)**2)-.02*np.exp(-((z-89)/8)**2-((a-16)/5)**2)
        nap=.975+.03*np.sin(3.47*y+.24*z+np.sin(x*.3))*np.sin(x*1.87+z*.41)
        color[:,:3]*=(ao*nap)[:,None]
        return color
    f.surface(m,paint)
    m.curve([(-14,0,30),(-20,1,25.5),(-26,2.8,21),(-32,5,16.5),(-38,7.6,12),(-44,10.6,8),(-50,14,5.5),(-56,17.5,4.2),(-61,21,3.9),(-66,24,3.8)],[1.7,1.62,1.65,1.5,1.52,1.35,1.1,.85,.5,.3],pink,14)
    for s in (-1,1):
        # A thin pinna with a warm translucent-looking lining.
        rings=[]
        # Pinna a quarter smaller and thinner; flat thin edge instead of a roll,
        # pale pink lining reads as slightly translucent.
        for radius,depth,col in [(.01,-2.4,fur),(.4,-2.3,fur),(.72,-1.9,fur),(.92,-1.1,mix(light,pink,.3)),
                                 (1,-.15,mix(light,pink,.5)),(.96,.45,mix(light,pink,.6)),
                                 (.81,.5,pink),(.61,.2,rgb('F6BBB3')),(.32,-.25,rgb('EDA99F')),
                                 (.01,-.65,rgb('E9A69F'))]:
            ring=[]
            for j in range(56):
                a=j*pi/28
                u=.78*radius*cos(a); v=.78*radius*sin(a)
                p=(-6.6+depth*.6-.5*v-3.1*u,s*(18.6+12.7*u*(1+.12*v)+3.5*v),102.8+15.7*v)
                ring.append(m.vert(p,col))
            rings.append(ring)
        m.bands(rings)
        # Most of the dark globe is behind the skin. Keep a single reflected point.
        n=Vector((normal[0],normal[1]*s,normal[2]))
        eye=Vector((ex,ey*s,ez))-n*2.4
        m.oval(eye,(3.0,3.0,2.9),rgb('A81717',.28),36,22)
        h=(n+Vector((.13,-.22,.31))).normalized()
        m.oval(eye+2.9*h,(.32,.33,.35),rgb('FFF6E6',.48),16,10)
        # Five thin separated toes with a joint, a light claw and a soft pad.
        # The middle three are long; the outer pair is shorter and splayed.
        pads=rgb('EFA99C',.7)
        for j in range(5):
            off=j-2
            y=10*s+off*.7*s
            m.curve([(8.6,y,1.8),(11.4,y+off*.35*s,1.6),
                     (13.8-abs(off)*.7,y+off*1.1*s,1.3)],[.58,.42,.26],palms,8,3)
            m.oval((14.2-abs(off)*.7,y+off*1.2*s,1.05),(.34,.19,.15),ivory,10,6)
            m.oval((10.2,y+off*.2*s,.95),(1.0,.65,.5),pads,10,6)
        m.oval((-4,10*s,1.0),(2.4,1.9,.9),pads,12,8)
        for j in range(4):
            t=j-1.5
            y=10*s+1.2*t
            m.curve([(17.3+.3*abs(t),y,44.2),(18.4+.45*abs(t),y+.45*t,43.0),
                     (19.1+.55*abs(t),y+.7*t,41.9),(19.5+.6*abs(t),y+.8*t,41.1+.15*abs(t))],
                    [.6,.48,.34,.16],palms,10,4)
        m.oval((14.2,8.6*s,46.0),(.55,.45,.5),palms,10,8)
        # Whiskers grow from the paired muzzle pads. Their tips turn gently back.
        for j in range(5):
            m.curve([(26.5,5.5*s,80.6-j*.8),(30.5,(10-j*.9)*s,81.6-j*1.5),
                     (34.5,(16-j*1.6)*s,83.0-j*2.6),(37.5,(23-j*2.2)*s,84.2-j*3.9)],
                    [.09,.075,.05,.018],rgb("D9D0C3",.82),6,4)
        for y,z in [(6.8,80.6),(7.0,79.5),(6.4,78.7)]:
            m.oval((28.2,y*s,z),(.23,.15,.15),rgb("B68C7B",.77),8,5)
    m.oval((27.6,0,80.9),(1.6,2.4,1.6),rgb("EDA399",.64),26,16)
    for s in [-1,1]:
        m.oval((29.2,s*1.0,81.0),(.22,.34,.24),rgb('A56D68',.73),14,8)
    skin=m.save('SM_Pearl' if white else 'SM_Pip',.38 if white else .58)
    if white: brush_coat(skin,(ex,ey,ez))

def wardrobe():
    red=rgb('C93134'); cream=rgb('FFF6DF')
    for name in ['Cap','Coat','Breeches']:
        m=Mesh()
        if name=='Cap':
            m.curve([(0,0,105),(0,0,112),(-2,4,119),(-5,9,120),(-9,13,115)],[14,10.6,6.7,4.2,.9],red,32)
            m.oval((-9,13,115),(4.5,4.5,4.5),cream)
            m.oval((0,0,105),(16,16,5),cream)
        elif name=='Coat':
            m.oval((0,0,46),(12.35,12.32,17.6),red)
            m.oval((0,0,57.4),(11.5,11,3.5),cream)
            m.oval((.6,0,36.2),(15.1,14.7,3.8),cream)
            for s in (-1,1):
                m.tube([(0,7*s,55),(1,19*s,50.4),(3,23*s,48)],[6.5,4.1,3.6],red,22)
                m.oval((3,23*s,48),(4,3.7,4.1),cream)
            for h in (43,48,53): m.oval((12.1,0,h),(1.4,1.4,1.4),rgb('FFBF25'))
        else:
            m.oval((.7,0,27),(15.3,15.4,12.5),red)
            for s in (-1,1):
                m.oval((0,9.65*s,23),(8.6,8.1,10.8),red)
                m.oval((0,9.65*s,15),(6.65,6.45,3),cream)
        m.save('SM_'+name)

if __name__ == '__main__':
    wheel()
    picnic='--picnic' in sys.argv
    mouse(True)
    if not picnic:
        mouse()
        wardrobe()
    from rig_rider import export_rig
    export_rig(OUT, picnic)

