"""Miniature breakfast obstacle set in centimetres. Run with Blender in background mode."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from valley import *

random.seed(82)
tau=2*pi
turn=lambda a: Matrix.Rotation(a,3,'Z')
rad=lambda a,r,z:(r*cos(a),r*sin(a),z)
chalk=rgb('FFFBF0')
dark=rgb('263248',.45)
silver=rgb('B8D3EA',.28)
shine=rgb('E9FBFF',.24)
slate=rgb('537192',.34)
raspberry=rgb('EB3556',.36)
turq=rgb('13BDB6',.32)
blue=rgb('2494CF',.32)
honey=rgb('ED9837')
crumb=rgb('FFDE92')
crust=rgb('CC5E22')
choco=rgb('5F2B2D')
candy=rgb('FF7795',.39)
butter=rgb('FFE35D',.4)
syrup=rgb('DA520B',.29)
ceramic=rgb('FDF6E5',.32)
steel=rgb('899BB5',.32)
leafy=rgb('53A351')
def soft(m,p,d,r,b,c,rot=None):
    # Rounded rectangle swept along a bevelled profile. Flat tops for takeoff.
    b=min(b,d[2]*.48,r*.92)
    profile=[(-1,b, .67),(-1,b*.40,.72),(-.8,b*.1,.78),(0,0,.88),(1,0,.98),(1.65,b*.22,1.04),(1.92,b*.61,1.07),(2,b,1.)]
    rings=[]
    for j,(t,inset,f) in enumerate(profile):
        z=[-d[2]/2,-d[2]/2+b*.18,-d[2]/2+b*.51,-d[2]/2+b,d[2]/2-b,d[2]/2-b*.40,d[2]/2-b*.09,d[2]/2][j]
        ring=[]
        for i,(u,v) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]):
            for k in range(7):
                a=(i+k/6)*pi/2
                pt=Vector((u*(d[0]/2-r)+(r-inset)*cos(a),v*(d[1]/2-r)+(r-inset)*sin(a),z))
                if rot is not None: pt=rot@pt
                ring.append(m.vert(Vector(p)+pt,tint(c,f)))
        rings.append(ring)
    m.bands(rings)

def lathe(m,profile,n=56,xy=(1,1),pos=(0,0,0),loop=False,warp=None):
    rings=[]
    for r,z,c in profile:
        ring=[]
        for j in range(n):
            a=tau*j/n
            rr,zz=warp(a,r,z) if warp else (r,z)
            ring.append(m.vert((pos[0]+xy[0]*rr*cos(a),pos[1]+xy[1]*rr*sin(a),pos[2]+zz),c))
        rings.append(ring)
    if loop:rings.append(rings[0])
    m.bands(rings,cap=not loop)

def disc(m,p,r,h,b,c,xy=(1,1),n=56):
    b=min(h*.49,b)
    lathe(m,[(r-b,-h,tint(c,.65)),(r-b*.24,-h+b*.28,tint(c,.8)),(r,-h+b,tint(c,.85)),
             (r,-b,c),(r-.23*b,-.29*b,c),(r-b,0,tint(c,1.03)),(r-b-4,0,c)],n,xy,p)
def hoop(m,r,z,d,c,p=(0,0,0),xy=(1,1)):
    lathe(m,[(r+d*cos(a),z+d*sin(a),c) for a in np.arange(12)*tau/12],64,xy,p,True)
def dot(m,p,r,c):
    m.oval(p,(r,r,r),c,14,8)
def berry(m,x,y,h,k=1):
    p=(x,y,h)
    m.oval((x,y,h+22*k),(30*k,27*k,30*k),raspberry,20,16)
    for i in range(5):
        a=tau*i/5
        m.oval((x+9*k*cos(a),y+9*k*sin(a),h+51*k),(18*k,7*k,5*k),leafy,10,6,turn(a))
        for j in (0,1):
            dot(m,(x+28*cos(a+j*.60)*k,y+25*sin(a+j*.6)*k,h+(12+18*j)*k),2.2*k,cream)
def handle(m,start,stop,width,z,c):
    soft(m,((start+stop)*.5,0,z-16),(stop-start,width*.74,30),23,10,slate)
    soft(m,((start+stop)*.5+54,0,z-14),(stop-start-108,width,38),width*.465,14,c)
    for x in (start+161,stop-61):
        m.oval((x,0,z+4),(12,12,4),shine,20,8)
        dot(m,(x-3,2,z+6),3,steel)

def spoon():
    m=Mesh()
    # A shallow, continuous bowl. Graduated blue enamel and reflected arcs on the lip.
    lathe(m,[(4,-57,slate),(104,-54,slate),(172,-40,steel),(212,-17,silver),(229,15,silver),
             (232,25,shine),(230,31,shine),(222,34,chalk),(213,29,silver),(195,17,slate),
             (166,4,silver),(145,0,shine),(122,0,silver),(56,0,silver),(4,0,shine)],72,(1.27,1))
    handle(m,230,911,117,23,turq)
    for a,b,r,z in [(1.38,2.6,197,19),(3.68,4.47,202,22),(.79,1.11,197,19)]:
        pts=[(r*1.27*cos(t),r*sin(t),z) for t in np.linspace(a,b,19)]
        m.tube(pts,[1.2]+[3.8]*17+[1.2],chalk,8)
    m.save('SM_SundaeSpoon')

def cutlery():
    m=Mesh()
    soft(m,(77,0,-21),(286,367,42),63,15,silver)
    for j in range(4):
        y=(j-1.5)*98
        soft(m,(-156,y,-16),(298,69,32),33,13,silver)
        soft(m,(-171,y+12,-.6),(222,5,2.4),2,1,shine)
    handle(m,160,737,121,1,raspberry)
    m.save('SM_DinnerFork')
    m=Mesh()
    for x in [-222,222]:
        soft(m,(x,0,-18),(105,393,36),48,12,iron)
    for i in range(5):
        y=(i-2)*84
        soft(m,(0,y,-18),(422,57,36),20,9,iron)
    handle(m,210,750,124,1,gold)
    m.save('SM_Turner')
    m=Mesh()
    # Honey-coloured rolling pin with inset rings and turned handles.
    def barrel(seq):
        rings=[]
        for x,r,c in seq:
            rings.append([m.vert((x,r*cos(a),-195+r*sin(a)),c) for a in np.arange(52)*tau/52])
        m.bands(rings)
    barrel([(-338,172,wood),(-329,188,timber),(-316,195,timber),(-284,195,wood),(-278,195,wood),
            (-271,195,timber),(271,195,timber),(278,195,wood),(284,195,wood),(316,195,timber),(329,188,timber),(338,172,wood)])
    for s in [-1,1]:
        barrel([(s*x,w,c) for x,w,c in [(331,67,edge),(359,67,wood),(369,83,raspberry),(390,80,red),(417,55,red),
                                (535,65,red),(562,62,red),(582,44,raspberry),(587,10,crust)]])
    m.save('SM_RollingPin')

def toastshape(m,p,w,h,t,rot=None):
    # A bakery loaf silhouette with a pinched waist below the rounded crown.
    points=[(-.37,-.5),(.37,-.5),(.422,-.485),(.457,-.425),(.438,.143),(.5,.241),(.5,.338),
            (.47,.405),(.375,.469),(.183,.5),(-.183,.5),(-.375,.469),(-.47,.405),(-.5,.338),(-.5,.241),
            (-.438,.143),(-.457,-.425),(-.422,-.485)]
    rings=[]
    for zz,k,c in [(-.50,.82,crumb),(-.50,.935,honey),(-.49,.946,crust),(-.41,.988,wood),
                    (-.32,1,crust),(.32,1,crust),(.46,.977,honey),(.5,.927,crust),(.5,.883,honey),
                    (.5,.81,crumb),(.5,.49,rgb('FFE3A7'))]:
        ring=[]
        for x,y in points:
            pt=Vector((x*w*k,y*h*k,zz*t))
            if rot is not None: pt=rot@pt
            ring.append(m.vert(Vector(p)+pt,c))
        rings.append(ring)
    m.bands(rings)
def toast():
    m=Mesh()
    toastshape(m,(0,0,-42),565,529,84)
    soft(m,(-61,86,6),(124,94,23),19,8,butter,turn(.32))
    for j in range(63):
        x=rr(-196,196); y=rr(-184,198)
        m.oval((x,y,.05),(rr(2,7),rr(3,8),1),honey,8,4)
    m.save('SM_ButterToast')

def toaster():
    m=Mesh()
    soft(m,(0,0,-206),(443,558,337),83,59,raspberry)
    soft(m,(0,0,-354),(434,554,61),66,20,dark)
    soft(m,(0,0,-321),(443,556,17),75,6,silver)
    for s in (-1,1):
        for q in (-1,1): soft(m,(s*141,q*185,-392),(92,110,39),32,13,dark)
    soft(m,(0,0,-79),(431,543,102),70,42,silver)
    soft(m,(0,0,-50),(391,506,42),55,16,shine)
    for s in (-1,1):
        soft(m,(s*93,0,-29),(113,446,14),32,5,steel)
        soft(m,(s*93,0,-25),(95,423,10),25,4,dark)
        for k in range(-5,6):
            soft(m,(s*93,k*34,-20),(78,7,5),3,2,rgb('FF7140'))
    # Recessed lever, brushed chrome thermostat and power indicator.
    ry=Matrix.Rotation(pi/2,3,'Y')
    soft(m,(-220,-118,-193),(224,39,12),18,5,choco,ry)
    for x,r,h,c in [(-223,78,10,crust),(-231,71,12,shine),(-242,58,21,dark),(-257,47,11,steel)]:
        m.tube([(x,76,-213),(x-h,76,-213)],[r,r],c,42,True)
    for i in range(11):
        a=pi*(i/10*1.4-.2)
        dot(m,(-224,76+91*cos(a),-213+91*sin(a)),5,cream)
    soft(m,(-269,88,-179),(34,10,6),5,1,chalk,ry@turn(-.3))
    for i in range(3):
        m.oval((-224,-38,-155-39*i),(7,13,13),butter if i==0 else dark,16,9)
    for y in [-260,260]:
        for j in range(5):soft(m,((j-2)*41,y,-252),(20,40,33),8,4,crust)
    m.save('SM_PopToaster')
    m=Mesh()
    for s in (-1,1):
        # The tall sides are inside the housing, with the crowns just above the slots.
        rot=turn(pi/2)@Matrix.Rotation(pi/2,3,'X')
        toastshape(m,(s*93,0,-162),387,331,68,rot)
    soft(m,(-247,-118,-236),(93,101,41),22,12,dark)
    soft(m,(-257,-118,-216),(79,93,13),17,4,silver)
    m.save('SM_PopSlices')

def trampoline():
    m=Mesh()
    # A padded, striped circular rim surrounding visible tension springs.
    hoop(m,301,-32,12,dark)
    hoop(m,286,-31,14,silver)
    for j in range(32):
        a=tau*j/32
        p=Vector(rad(a,219,-15));q=Vector(rad(a,286,-31))
        ts=np.arange(37)/36
        pts=[p.lerp(q,float(t))+turn(a)@Vector((0,5*cos(t*tau*6),5*sin(t*tau*6))) for t in ts]
        m.tube(pts,[2.8]*len(pts),silver,6)
        if j%4==0:
            def pt(t,r,z):return rad(a+t*tau/32,r,z)
            m.curve([pt(0,288,-29),pt(0,276,-112),pt(.3,261,-157),pt(1,250,-165),
                     pt(1.73,261,-157),pt(2,276,-112),pt(2,288,-29)],[11]*7,slate,9)
            for k in (0,2):
                m.tube([pt(k,289,-40),pt(k,282,-82)],[16,16],dark,12)
        col=butter if j%8 in (0,1) else (blue if j%4<2 else turq)
        rings=[]
        for b in np.linspace(a+.001,a+tau/32-.001,6):
            rings.append([m.vert(rad(b,299+32*cos(t),-23+27*sin(t)),col) for t in np.arange(16)*tau/16])
        m.bands(rings)
    m.save('SM_SpringFrame')
    m=Mesh()
    lathe(m,[(220,-20,dark),(223,-4,steel),(220,0,slate),(213,-1,navy),(197,-2,dark),
             (189,-4,dark),(183,-4,butter),(172,-5,butter),(169,-5,navy),(122,-11,navy),
             (107,-13,blue),(12,-14,blue)],72)
    for j in range(32):
        a=tau*j/32
        m.oval(rad(a,209,0),(5,5,2),shine,8,5)
    for x in (-54,16):
        for s in [-1,1]:
            soft(m,(x,s*40,-13),(38,113,4),12,1,butter,turn(.63*s))
    m.save('SM_SpringNet')

def fryingpan():
    m=Mesh()
    handle(m,253,847,131,19,red)
    lathe(m,[(75,-62,dark),(229,-62,dark),(271,-52,iron),(306,8,iron),(308,22,silver),
             (305,27,shine),(296,24,steel),(289,20,dark),(260,-13,dark),(239,-19,iron),(39,-19,iron)])
    def uneven(a,r,z):
        return r*(1+.084*sin(4*a)+.045*cos(7*a)),z+sin(5*a)*3
    lathe(m,[(182,-21,cream),(206,-12,cream),(204,-5,chalk),(187,-1,chalk),(77,-1,chalk)],
          84,(1.13,.99),warp=uneven)
    m.oval((-25,96,0),(75,83,47),rgb('FFAA13',.32),42,20)
    m.oval((-53,78,42),(12,16,6),cream,16,8)
    for j in range(24):
        a=rr(0,tau)
        m.oval(rad(a,rr(125,190),1),(rr(1.5,4),rr(1.5,5),1.5),pick([edge,honey,leaf]),8,4)
    m.save('SM_FriedEgg')

def pancakes():
    m=Mesh()
    for j in range(5):
        x,y=rr(-18,18),rr(-16,16)
        h=-j*52
        r=rr(266,291)
        lathe(m,[(r-30,-59,honey),(r-8,-54,crumb),(r,-39,crumb),(r,-25,crumb),
                 (r-7,-11,timber),(r-18,-3,honey),(r-37,0,crust),(90,0,honey)],pos=(x,y,h))
    drips=[(.62,93),(.99,54),(2.82,135),(3.17,65),(3.39,90),(4.64,99),(5.57,168)]
    def maple(a,r,z):
        fall=sum(k*math.exp(-((a-u)/.112)**2) for u,k in drips)
        return r+(.085*r*cos(a*5) if r<240 else 5*sin(6*a)),z-(fall if z<0 else 0)
    lathe(m,[(289,-12,syrup),(291,-8,syrup),(290,0,syrup),(262,4,syrup),(80,5,syrup)],192,warp=maple)
    soft(m,(18,24,10),(130,123,24),18,10,butter,turn(.36))
    for j in range(4):
        a=j*.22+2.
        dot(m,rad(a,191,27),26,navy)
        m.oval(rad(a,191,52),(10,10,4),dark,12,6)
    berry(m,93,-165,4,1.6)
    m.save('SM_PancakeStack')

def waffle():
    m=Mesh()
    disc(m,(0,0,-12),278,63,18,honey)
    for i in range(-4,5):
        x=56*i
        width=2*sqrt(263**2-x*x)
        for r in (0,pi/2):
            soft(m,(x*cos(r),x*sin(r),-11),(13,width,22),5,5,crumb,turn(r))
    hoop(m,266,-8,12,crumb)
    for i in range(5):
        a=1.65+i*.22
        dot(m,rad(a,208,18),21,raspberry if i%2==0 else navy)
    soft(m,(5,-65,7),(99,91,19),14,7,butter,turn(.57))
    m.save('SM_Waffle')

def mug():
    m=Mesh()
    lathe(m,[(115,-300,navy),(145,-301,turq),(151,-293,turq),(155,-269,turq),
             (194,-245,turq),(229,-195,turq),(259,-66,turq),(262,-13,turq),(260,0,ceramic),
             (250,5,ceramic),(243,1,ceramic),(241,-20,cream),(200,-27,cream)])
    for a in np.arange(24)*tau/24:
        m.oval(rad(a,238,-137),(7,16,18),cream,10,7,turn(a+.01)@Matrix.Rotation(.27,3,'Y'))
    m.curve([(209,0,-210),(301,0,-213),(369,0,-151),(387,0,-80),(342,0,-46),(252,0,-70)],
            [28,26,26,26,27,33],turq,18)
    hoop(m,253,-61,6,cream)
    disc(m,(0,0,-6),248,36,5,rgb('A3542B',.51))
    hoop(m,232,-5,5,crumb)
    # Nested heart pattern drawn into the milk foam.
    for i,col in enumerate((cream,timber,cream)):
        k=9-2.4*i
        lathe(m,[(1,-5+i*1.4,col),(1,-4+i*1.4,col),(.01,-4+i*1.4,col)],n=112,warp=lambda a,r,z:
              (r*k*(10.7-3.85*sin(a)+3.5*cos(2*a)+1.9*sin(3*a)-.5*cos(4*a)),z))
    m.save('SM_MorningMug')
def jam():
    m=Mesh()
    lathe(m,[(142,-350,steel),(200,-348,shine),(222,-326,raspberry),(225,-284,rgb('AE2049')),
             (225,-121,raspberry),(208,-98,raspberry),(187,-89,candy),(187,-45,raspberry)])
    for z in [-101,-318]:hoop(m,218,z,7,shine)
    # Paper label with a strawberry framed by a scalloped golden seal.
    for k in range(8):
        a=k*pi/4
        m.oval(rad(a,216,-211),(12,21,42),candy,12,6,turn(a))
    for x,r,col in [(-218,94,honey),(-221,88,ceramic),(-225,78,cream)]:
        m.oval((x,0,-205),(10,r,r),col,32,12)
    for k in (-1,1):
        m.oval((-235,k*19,-210),(9,34,42),raspberry,16,12)
        m.oval((-237,k*12,-168),(8,23,8),leafy,12,6,Matrix.Rotation(k*.4,3,'X'))
    disc(m,(0,0,0),249,68,14,red)
    for j in range(48):
        a=tau*j/48
        m.oval(rad(a,249,-31),(4,5,21),chalk if j%6==0 else raspberry,9,6,turn(a))
    hoop(m,230,-3,6,cream)
    for i in range(-4,5):
        for j in range(-4,5):
            if i*i+j*j>16:continue
            c=red if i%2 and j%2 else (cream if not (i%2 or j%2) else candy)
            m.box((i*48,j*48,0),(48.1,48.1,1),c)
    m.save('SM_JamJar')

def desk():
    m=Mesh()
    # Three chunky coloured pencils with faceted barrels, shaved tips and erasers.
    for j,c in enumerate((turq,red,gold)):
        y=(j-1)*127
        rings=[]
        for x,r,col in [(-403,65,candy),(-391,71,candy),(-335,71,candy),(-334,73,steel),
                        (-321,74,shine),(-312,75,steel),(-284,75,silver),(-279,72,c),
                        (243,72,c),(247,72,crumb),(381,20,timber),(383,20,c),(430,1,c)]:
            rings.append([m.vert((x,y+r*cos(a),-62+r*sin(a)),col) for a in np.arange(6)*tau/6])
        m.bands(rings,True)
    m.save('SM_Pencils')
    m=Mesh()
    soft(m,(0,0,-43),(686,344,86),39,21,ceramic)
    soft(m,(0,0,-1),(9,293,4),4,1,dark)
    for x,pts in [(174,[(0,0),(-1,-1),(1,1)]),(-174,[(-1,1),(1,-1),(-1,-1),(1,1),(0,0)])]:
        for i,j in pts:
            disc(m,(x+92*i,92*j,2),28,5,2,dark,n=32)
    m.save('SM_Domino')
    m=Mesh()
    soft(m,(0,0,-229),(459,459,458),60,43,red)
    for i,j in [(0,0),(-1,-1),(1,1),(-1,1),(1,-1)]:
        disc(m,(110*i,110*j,1),39,5,2,ceramic,n=30)
    for s in (-1,1):
        for i in range(-1,2):
            m.oval((s*229,111*i,-229+111*i),(4,40,40),ceramic)
            if i:m.oval((121*i,s*229,-229+121*i),(40,4,40),ceramic)
    m.save('SM_LuckyDie')
    m=Mesh()
    soft(m,(0,0,-88),(585,428,149),39,26,timber)
    for i in range(4):
        soft(m,(0,0,-44-i*24),(576+rr(-4,4),447,25),19,6,cream)
    for h in (-164,-14):
        soft(m,(0,0,h),(627,479,28),27,9,turq)
    soft(m,(0,215,-89),(625,55,177),21,16,navy)
    for x in (-257,-212,256):
        soft(m,(x,211,-89),(19,68,183),9,8,gold)
    for h in (0,1):
        soft(m,(0,0,h),((474,438)[h],(293,257)[h],3),30,1,(gold,navy)[h])
    # Foil star on the front cover.
    pts=[rad(j*pi/5,93 if j%2==0 else 44,4) for j in range(10)]
    m.bands([[m.vert((x,y,z+dz),gold) for x,y,z in pts] for dz in [-3,1]],True)
    m.save('SM_Storybook')

def alarm():
    m=Mesh()
    disc(m,(0,0,-6),274,197,41,red)
    hoop(m,264,-21,16,raspberry)
    disc(m,(0,0,-1),242,21,6,ceramic)
    hoop(m,243,-3,7,gold)
    for i in range(60):
        a=i*tau/60
        k=i%5==0
        soft(m,rad(a,195 if k else 208,0),(49 if k else 17,14 if k else 6,5),6 if k else 2,1,dark,turn(a))
    for a,w,c in [(.61,145,dark),(2.62,110,dark),(4.87,174,red)]:
        soft(m,rad(a,w*.43,3),(w*1.17,12 if c is red else 19,5),5,2,c,turn(a))
    disc(m,(0,0,7),24,9,4,gold)
    for s in (-1,1):
        m.tube([(178*s,114,-116),(252*s,233,-116)],[17,16],steel)
        rot=turn(-s*.78)
        m.oval((227*s,208,-104),(115,74,108),red,32,18,rot)
        m.oval((199*s,180,-104),(124,21,113),raspberry,32,18,rot)
        dot(m,(281*s,261,-104),20,gold)
        m.tube([(128*s,-161,-123),(197*s,-278,-123)],[27,18],steel)
        dot(m,(197*s,-278,-123),26,dark)
    m.curve([(-143,194,-132),(-122,304,-132),(0,351,-132),(122,304,-132),(143,194,-132)],[11]*5,gold)
    m.save('SM_AlarmClock')

def cookie():
    m=Mesh()
    def scallop(a,r,z):return r+6*sin(25*a),z
    lathe(m,[(130,-78,wood),(268,-78,crust),(303,-62,honey),(308,-34,timber),(299,-11,honey),
             (286,0,crumb),(256,0,honey),(36,0,timber)],150,warp=scallop)
    for j in range(31):
        a=j*2.4
        x,y,z=rad(a,49*sqrt(j),-4)
        r=rr(12,24)
        m.oval((x,y,z),(r,r*.83,12),pick([choco,choco,raspberry,turq,gold]),10,6,turn(a),True)
    m.save('SM_ConfettiCookie')

if __name__=='__main__':
    spoon()
    cutlery()
    toast()
    toaster()
    trampoline()
    fryingpan()
    pancakes()
    waffle()
    mug()
    jam()
    desk()
    alarm()
    cookie()
