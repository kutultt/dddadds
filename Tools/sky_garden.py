"""SkySpiral scenery. Run from Blender with -b --factory-startup -P Tools/sky_garden.py."""
import sys, os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from valley import *

random.seed(937)
tau = 2*pi
rad = lambda a,r,h: (r*cos(a),r*sin(a),h)
turn = lambda a: Matrix.Rotation(a,3,'Z')
rich = rgb('207555')
mint = rgb('74C941')
petal = rgb('FFCE32')
coral = rgb('FA6850')
violet = rgb('A688DE')

def blossom(m,p,k,rot,col):
    for j in range(8):
        a=tau*j/8
        m.oval(Vector(p)+rot@Vector(rad(a,k*.6,0)),(k*.48,k*.23,k*.16),
               col,9,5,rot@turn(a))
    m.oval(p,(k*.48,k*.48,k*.34),gold if col is cream else wood,14,8,rot)
    m.oval(Vector(p)+rot@Vector((0,0,.26*k)),(.24*k,.24*k,.1*k),timber,9,5,rot)

def island():
    m=Mesh()
    layers=[(-710,3740,edge),(-565,4390,wood),(-245,4950,rgb('D7914F')),
            (-120,5110,leaf),(-48,5200,mint),(0,5130,grass)]
    m.bands([[m.vert(rad(tau*i/144,r,z),c) for i in range(144)] for z,r,c in layers],True)
    for i in range(96):
        a=tau*i/96
        post(m,*rad(a,5110,-42),312,22,teal,10)
        m.oval(rad(a,5110,273),(28,28,28),gold,9,5)
        mid=a+pi/96
        for h in (55,157):
            m.box(rad(mid,5110,h),(22,345,28),wood,turn(mid))
        for j in range(1,5):
            az=a+tau*j/480
            h=205+16*cos(j*1.25)
            m.box(rad(az,5080,h/2),(17,53,h),cream,turn(az))
            rings=[]
            for level,b in [(h*.49,26),(h*.49+38,1)]:
                rings.append([m.vert(Vector(rad(az,5080,h/2+level))+turn(az)@Vector((x,y*b,0)),cream) for x,y in [(-8,-1),(8,-1),(8,1),(-8,1)]])
            m.bands(rings,True)
        if i%4==0:
            post(m,*rad(a,5110,180),305,10,red)
            m.oval(rad(a,5110,492),(21,21,21),gold,10,6)
            def flag(t):
                return Vector(rad(a+t*tau/24,5100,468-88*sin(t*pi)))
            m.tube([flag(t) for t in np.arange(13)/12],[4]*13,wood,6)
            for j in range(12):
                h,l=flag((j+.08)/12),flag((j+.92)/12)
                v=(h+l)/2-Vector((0,0,91))
                c=[red,gold,cream,teal][j%4]
                vs=[m.vert(pt,c) for pt in [h,l,v,v+Vector(rad(a,11,0))]]
                for f in [(0,1,2),(1,0,3),(0,2,3),(2,1,3)]: m.face([vs[n] for n in f],True)
    for j in range(220):
        a=rr(0,tau)
        r=pick([rr(4630,4990),rr(2150,2590)])
        k=rr(33,116)
        m.oval(rad(a,r,k*.33),(k*1.38,k,k),pick([rich,mint,leaf]),9,5,sharp=True)
        if j%4==0:
            h=rr(175,324)
            post(m,*rad(a,r,0),h,8,rich,7)
            blossom(m,rad(a,r,h),rr(43,85),turn(a)@Matrix.Rotation(-1.14 if r>3000 else 1.14,3,'Y'),pick([petal,cream,coral]))
    for i in range(550):
        a=rr(0,tau)
        p=rad(a,pick([rr(2720,3270),rr(4290,4870)]),0)
        if i%3==0: flower(m,*p,rr(1.7,3.6))
        tufts(m,*p,rr(1.,2.2))
    m.save('SM_Fairground')

def stalk():
    m=Mesh()
    # Intertwined vines, ridged leaves and oversized blooms.
    for j in range(4):
        pts=[]; radii=[]
        for i in range(147):
            t=i/146
            r=780*(1.-t*.80)
            pts.append(rad(5*pi*t+j*pi/2,r*.69,t*9900-300))
            radii.append(r*.69)
        m.tube(pts,radii,[rich,leaf,rgb('459944'),rgb('83BE35')][j],24)
    for i in range(42):
        a=i*2.4
        h=280+209*i
        size=1.-i*.007
        r0=280*size
        shift=rr(0,4)
        back=rad(a,r0,h)
        m.curve([back,rad(a+shift*.02,890*size,h+270),rad(a,1260*size,h+315)],
                [67,43,26],rich,10)
        rings=[]
        for j in range(13):
            t=j/12
            ring=[]
            for u,z,col in [(-1,0,rich),(-.55,75,mint),(0,132,rgb('AADE54')),(.55,74,mint),(1,0,rich),(0,-22,rich)]:
                k=.02+sin(t*pi)**.67
                pos=Vector(rad(a,(900+1660*t)*size,h+183+sin(t*3.4)*190+z*k))
                pos+=turn(a)@Vector((0,540*u*k*size,0))
                ring.append(m.vert(pos,col))
            rings.append(ring)
        m.bands(rings,True)
        if i%3==1:
            stem=[rad(a,r0,h+211),rad(a,1260*size,h+488),rad(a,1630*size,h+754)]
            m.curve(stem,[47,25,14],leaf,10)
            blossom(m,stem[-1],330*size,turn(a)@Matrix.Rotation(1.17,3,'Y'),[coral,cream,petal][i%3 if i%2 else 2])
    for j in range(5):
        a=tau*j/5
        blossom(m,rad(a,194,9540),487,turn(a)@Matrix.Rotation(1.08,3,'Y'),petal)
    m.save('SM_Skyvine')

def islands():
    for name,col,top in [('Berry',coral,rgb('FFAC91')),('Mint',teal,rgb('8FEBD2')),('Lilac',violet,rgb('D4C2F9'))]:
        m=Mesh()
        # Rounded floating cakes with sugar piping, a flat playing surface and jam filling.
        for z,h,b,c in [(-124,88,38,col),(-68,37,12,cream),(-36,72,22,top)]:
            bevel(m,(0,0,z),(1000,700,h),b,c)
        for s in [-1,1]:
            for i in range(13):
                m.oval((s*493,(i-6)*49,-33),(15,28,26),cream,9,5)
            for i in range(19):
                m.oval(((i-9)*49,s*342,-33),(28,14,26),cream,9,5)
                m.box(((i-9)*49,s*287,1.5),(10,27,5),pick([red,cream,gold,teal]),turn(rr(0,pi)))
        m.save('SM_'+name)
    m=Mesh()
    for i in range(9):
        x=rr(-670,670); y=rr(-340,340); k=rr(245,478)
        m.oval((x,y,rr(-108,110)),(1.39*k,k,k*.75),rgb('FFF7EB'),16,9)
    m.save('SM_CloudTuft')

island()
stalk()
islands()
