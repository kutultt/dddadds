"""Baked sets for the flooded service galleries. Survey Y is negated on FBX import."""
import os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from depth_town import *
from depth_plan import *
from math import sin,cos,pi,atan2
random.seed(339)
oil=rgb('354455')
bog=rgb('716044')
sand=rgb('98704C')
brack=rgb('232D34')
stone=rgb('51404A')
patina=rgb('326468')
mossy=rgb('486543')
rusty=rgb('904330')
tunnel=rgb('455565')
blueglass=rgb('8FEBF4',.016)
ochre=rgb('FAA628',.055)
ivory=rgb('E0C792')
coal=rgb('20212A')
pick=random.choice
def length(a,b):return (Vector(a)-Vector(b)).length
def beam(m,a,b,w,h,c):
    p,q=Vector(a),Vector(b)
    d=q-p
    m.box((p+q)/2,(d.length+5,w,h),c,turn(atan2(d.y,d.x)))
def rope(m,a,b,drop,d,c):
    p,q=Vector(a),Vector(b)
    pts=[p.lerp(q,t)-Vector((0,0,drop*4*t*(1-t))) for t in np.linspace(0,1,15)]
    m.tube(pts,[d]*15,c,7)
    return pts
def gallery(m,ch,data,base):
    i,x,y,w,xx,yy,ww,ang,mode=data
    x-=base[0]; y-=base[1];xx-=base[0];yy-=base[1]
    town=ch==2
    gap=mode=='span'
    rounded=mode in ('burrow','pipe','shaft','drain')
    circuit=mode in ('duct','case')
    earth=mode in ('yard','tangle','burrow')
    ceiling=1730 if town else (925 if rounded else 1280)
    col=pick([patina,tunnel,oil]) if not earth else pick([bog,stone,rusty])
    if town:col=pick([stone,oak,bronze])
    def p(t,r,z,offset=0):
        width=w*(1-t)+ww*t
        return (x+LENGTH*t,-(y*(1-t)+yy*t+r*width+offset),z)
    thickness=360 if gap else 0
    m.box(p(.5,0,-41-thickness),(LENGTH+1,2*max(w,ww)+abs(y-yy)+318,80),brack if gap else pick([bog,sand]) if earth else oak if town else oil)
    if town and not gap:
        for j in range(14):
            t=(j+.5)/14
            m.box(p(t,0,-12),(115,2*(w*(1-t)+ww*t),24),tint(oak,rr(.68,1.26)))
    # Ceiling and shadow-line hide the vertical seams where widths change.
    m.box(p(.5,0,ceiling+103),(LENGTH+90,2*max(w,ww)+abs(y-yy)+505,206),brack)
    for side in [-1,1]:
        a,b=p(0,side,ceiling*.41,side*82),p(1,side,ceiling*.41,side*82)
        beam(m,a,b,180,ceiling*1.3+890,col)
        for h in [73,454,ceiling-116]:
            beam(m,p(0,side,h),p(1,side,h),48,25,tint(col,.6))
        for j in range(3):
            edge=.96-j*.025
            h=555+j*59
            m.tube([p(0,side*edge,h),p(1,side*edge,h)],[22,22],[rusty,carbon,copper][j],10)
        for j in range(8):
            t=(j+.5)/8
            k=rr(.65,1.32)
            if earth:
                m.oval(p(t,side,rr(73,422)),(154*k,88*k,rr(110,434)),tint(col,rr(.61,1.6)),7,5,None,True)
                if j%2:
                    for l in range(4):
                        m.tube([p(t,side*.85,0),p(t+rr(-.029,.029),side*rr(.76,.92),rr(46,134))],[9,1],mossy,4)
                    m.oval(p(t,side*.78,54*k),(43*k,43*k,31*k),pick([clay,ochre,bronze]),9,4)
                    m.tube([p(t,side*.78,0),p(t,side*.78,56*k)],[17*k,9*k],cream,7)
            elif circuit:
                d=pick([164,225,316])
                m.box(p(t,side,d/2+171),(166,74,d),pick([carbon,seafoam,oil]),turn(-ang*pi/180))
                for n in range(4):
                    a=t+(n-1.5)*.019
                    m.tube([p(a,side*.965,176),p(a,side*.95,110),p(a,side*.86,110)],[7]*3,brass,6)
                if j%3==1:m.box(p(t,side*.93,285),(88,31,18),pick([blueglass,ochre]))
            if not town:
                m.box(p(t,side*.91,266),(26,34,575),tint(col,.58))
        if not gap:
            for j in range(12):
                t=rr(0,1)
                m.box(p(t,side*rr(.65,.95),rr(4,23)),(rr(24,98),rr(8,48),rr(3,41)),pick([oak,steel,tile,bronze]),turn(rr(0,3.14)))
    if rounded:
        for j in range(3):
            t=j/3
            arc=[p(t,.96*cos(a),176+710*sin(a)) for a in np.linspace(-.18,pi+.18,25)]
            m.tube(arc,[27]*len(arc),bronze if i%2 else oil,8)
            for j in (3,7,11,15,19,23):m.oval(arc[j],(32,32,32),brass,7,4)
    if town or i%2:
        for j in range(2):
            L=1090 if town else ceiling-97
            pts=rope(m,p(.12+j*.47,-1,L),p(.3+j*.48,1,L-62),355 if town else 217,8,coal)
            for k in range(2,14,2 if town else 6):
                a,b,h=pts[k]
                lantern(m,a,b,h-46,rr(.81,1.5))
                if town:
                    m.tube([(a,b,h),(a,b,h-128)],[6,3],oak,6)
                    m.box((a,b+54,h-96),(7,89,106),pick([tile,seafoam,bronze]))
    if not town:
        for j in range(4):
            t=(j+.25)/4
            side=(-1 if (i//3)%2 else 1)
            a=p(t,side*.72,0);b=p(t,side*.72,216)
            m.tube([a,b],[9,9],bronze,8)
            lantern(m,*b,1.)
    if mode=='duct':
        for j in range(5):
            a=(j+1)/6
            beam(m,p(a,-1,ceiling-95),p(a,1,ceiling-95),32,48,steel)

def lanes():
    from foundry_art import district
    for ch in COUNTS:
        data=list(segments(ch))
        for offset in range(0,len(data),12):
            base=data[offset][1:3]
            m=Mesh()
            for row in data[offset:offset+12]:
                if ch==1:district(m,row,base)
                else:gallery(m,ch,row,base)
            m.save('SM_Cinder%d_%02d'%(ch,offset))
def extra():
    m=Mesh()
    for j in range(57):
        x=39*j
        for s in [-1,1]:m.box((x,s*21,1),(42,12,3),coal)
        if j%3==0:
            for l in range(6):
                m.oval((x+rr(-21,21),rr(-79,79),5),(rr(4,16),rr(5,17),rr(3,10)),pick([ochre,brass,butter]),6,4,None,True)
    m.save('SM_Furrow')
    m=Mesh()
    # Pipe carried across the rim, cast collar and a split support bracket.
    m.tube([(-344,0,-183),(344,0,-183)],[183,183],patina,28)
    for x in [-312,310]:
        m.tube([(x-17,0,-183),(x+17,0,-183)],[190,190],bronze,28)
        for a in np.linspace(.28,6,15):
            m.oval((x,189*sin(a),-183+189*cos(a)),(16,9,10),steel,6,4,None,True)
    for y in [-74,0,74]:m.box((0,y,-10),(546,63,15),tint(oak,rr(.8,1.2)))
    m.save('SM_PipeBridge')
    m=Mesh()
    for y in [-1,1]:
        rope(m,(-213,y*137,-18),(125,y*960,1064),92,8,carbon)
        m.tube([(0,y*133,-34),(0,y*184,-34)],[24,24],bronze,10)
    m.save('SM_CableBrace')
    m=Mesh()
    for j in range(31):
        u=rr(-1130,1130);v=rr(-410,410);h=rr(0,115)
        m.oval((u,v,h-133),(rr(120,300),rr(140,310),167),pick([coal,stone,oil]),7,5,None,True)
        for l in range(6):
            m.oval((u+rr(-103,103),v+rr(-84,84),h+38),(20,20,37),glow,8,5)
    m.save('SM_GlowHarbor')
if __name__=='__main__':
    lanes()
