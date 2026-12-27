"""Generate dump climb scenery and rideable finds.
Run in Blender background mode with -P Tools/junkyard.py.
All dimensions are in UE centimetres. Each obstacle's origin lies on the tread.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from picnic import *

random.seed(30186)
Z=10283
soil=rgb('B8734B')
copper=rgb('CA7044',.49)
peach=rgb('E99862')
plum=rgb('614257')
denim=rgb('353A55')
carbon=rgb('252636')
clay=rgb('AC5C43')
rust=rgb('A24631')
poppy=rgb('F44131',.38)
saffron=rgb('FFC539',.4)
jade=rgb('0C887C',.42)
azure=rgb('34D8ED',.37)
sea=rgb('1BA0BF',.3)
acid=rgb('AED446')
moss=rgb('8CB74C')
fern=rgb('428349')
shamrock=rgb('216659')
marigold=rgb('FF9D28')
dust=rgb('DFA77A')
pool=rgb('80EFFF',.29)
porcelain=rgb('DAF2F6')
sky=rgb('EEF7FF')
lilac=rgb('9F8CE0')
Y=Matrix.Rotation(pi/2,3,'Y')
X=Matrix.Rotation(pi/2,3,'X')
front=Y
def frontpanel(m,p,h,w,b,bead,c):
    soft(m,p,(h,w,b),bead,min(12,b*.34),c,front)

def fridge():
    m=Mesh()
    # Enamel door, thick inset rubber seals and a chrome crescent handle.
    soft(m,(0,0,-191),(620,422,304),38,23,cream)
    soft(m,(0,0,-71),(612,405,45),37,13,dark)
    for x,l in ((-99,427),(213,195)):
        soft(m,(x,0,-30),(l,428,60),43,24,poppy)
        soft(m,(x,0,-56),(l-12,424,11),27,5,raspberry)
        for t in (-1,1):
            soft(m,(x+t*l*.32,209,-51),(49,24,36),9,7,silver)
        m.curve([(x-l*.29,-162,-3),(x-l*.24,-171,12),(x-l*.17,-171,17),
                 (x+l*.24,-171,17),(x+l*.32,-163,-3)],[8,10,12,9,5],shine,12)
    # Postcard and alphabet magnets.
    soft(m,(-158,75,1),(132,96,4),7,1,cream,turn(.13))
    soft(m,(-158,75,3),(104,67,3),5,1,azure,turn(.13))
    disc(m,(-181,84,5),17,2,.85,butter,n=18)
    m.oval((-136,80,5),(21,11,2),chalk,13,6)
    disc(m,(-124,113,10),14,8,3,jade,n=22)
    for x,y,c in [(244,112,turq),(216,54,saffron),(-243,-112,cream)]:
        disc(m,(x,y,6),22,9,4,c,n=24)
    for side in (-1,1):
        for z in (-129,-157,-185,-213,-241):
            soft(m,(-205,side*210,z),(120,10,12),4,3,slate)
        soft(m,(0,side*174,-343),(574,31,22),12,7,dark)
        for i in range(8):
            frontpanel(m,(-310,side*(30+i*21),-178),151,11,14,4,slate)
    m.curve([(310,118,-280),(370,112,-290),(384,52,-300),(343,0,-301),(358,-92,-300)],[7]*5,dark)
    soft(m,(357,-99,-300),(30,49,31),11,10,carbon)
    for s in [-1,1]:m.box((357+s*7,-132,-300),(4,31,5),silver)
    m.save('SM_RedFridge')

def television():
    m=Mesh()
    soft(m,(13,0,-166),(524,434,332),47,32,wood)
    soft(m,(-154,0,-163),(225,442,326),39,14,timber)
    for j in range(7):
        soft(m,(88+j*18,0,-1),(10,273,6),4,2,edge)
    for s in (-1,1):
        for k in range(7):
            soft(m,(126,s*216,-87-24*k),(190,7,11),3,2,choco)
        for x in (-187,190):
            soft(m,(x,s*163,-331),(74,47,42),18,6,iron)
    frontpanel(m,(-260,0,-162),308,411,24,32,dark)
    frontpanel(m,(-272,40,-162),274,309,28,52,steel)
    frontpanel(m,(-286,40,-162),254,288,24,47,carbon)
    frontpanel(m,(-299,40,-161),229,263,18,40,navy)
    # Skewed test-card bands, scan lines and an off-air face.
    for j,c in enumerate((azure,turq,gold,candy,poppy,lilac)):
        frontpanel(m,(-309,-60+40*j,-148),155,41,5,6,c)
    for k in range(8):
        frontpanel(m,(-310,40,-241-k*3),1.3,196,3,.39,steel)
    for s in (-1,1):
        for j in (-1,1):
            m.tube([(-314,40+s*53-j*12,-126-12),(-314,40+s*53+j*12,-126+12)],[5,5],carbon,8)
    m.curve([(-314,5,-194),(-314,22,-185),(-314,40,-181),(-314,58,-185),(-314,75,-194)],[3,5,6,5,3],carbon,10)
    for z in (-77,-150):
        for x,r,c in [(-270,31,cream),(-276,25,steel),(-287,20,iron)]:
            m.tube([(x,-153,z),(x-14,-153,z)],[r,r],c,28)
        m.box((-301,-158,z+8),(5,5,20),chalk,Matrix.Rotation(.5,3,'X'))
    for j in range(6):
        frontpanel(m,(-275,-151,-207-j*10),4,62,9,2,slate)
    dot(m,(-274,-151,-281),7,red)
    # A pair of crooked horizontal rabbit ears, clear of the landing zone.
    for s in (-1,1):
        a=(259,s*36,-114); b=(370,s*148,-97); c=(411,s*231,-70)
        m.tube([a,b,c],[10,6,3],silver,12)
        dot(m,c,10,dark)
    m.save('SM_RetroTV')

def tire():
    m=Mesh()
    lathe(m,[(173,-171,carbon),(220,-184,carbon),(245,-175,dark),(267,-149,carbon),
             (271,-117,carbon),(271,-69,carbon),(266,-32,carbon),(241,-11,dark),(215,-3,dark),
             (171,-1,carbon),(154,-18,carbon),(154,-127,carbon)],56,loop=True)
    for r,z,c in [(175,-2,slate),(195,-2,carbon),(232,-7,carbon),(241,-12,marigold)]:
        hoop(m,r,z,4,c)
    for j in range(34):
        a=tau*j/34
        for s in (-1,1):
            m.box(rad(a,269,-91+s*34),(17,34,75),dark,turn(a)@Matrix.Rotation(s*.46,3,'X'))
    disc(m,(0,0,-7),164,167,16,silver)
    hoop(m,145,-6,11,steel)
    for j in range(7):
        a=tau*j/7
        soft(m,rad(a,103,-7),(58,58,8),26,3,carbon,turn(a))
        disc(m,rad(a,54,1),12,12,3,slate,n=6)
        disc(m,rad(a,54,2),7,7,3,dark,n=6)
    disc(m,(0,0,4),31,13,4,poppy)
    m.save('SM_RallyTire')

def bottles():
    m=Mesh()
    for j,(y,glass,label) in enumerate([(-144,jade,cream),(0,sea,red),(144,rgb('D76C11'),turq)]):
        rings=[]
        for x,r,c in [(-293,53,glass),(-289,66,glass),(-282,71,glass),(-264,71,shine),
                      (-260,71,glass),(-168,71,glass),(-166,72,chalk),(-155,72,label),
                      (81,72,label),(88,72,chalk),(91,71,glass),(216,71,glass),(235,71,glass),
                      (255,66,glass),(278,51,glass),(308,30,glass),(339,27,glass),
                      (343,31,shine),(347,29,glass),(397,29,glass),(400,35,red),
                      (419,35,red),(422,28,silver)]:
            rings.append([m.vert((x,y+r*cos(a),-72+r*sin(a)),c) for a in np.arange(28)*tau/28])
        m.bands(rings)
        m.tube([(-221,y-44,-15),(-191,y-44,-15)],[4,4],ceramic)
        m.tube([(129,y-44,-15),(211,y-44,-15)],[5,5],ceramic)
        disc(m,(-44,y,0),39,14,5,cream if j else jade,n=28)
        disc(m,(-44,y,3),28,11,5,marigold if j else gold,n=28)
        for t in [0,1,2]:
            dot(m,(-103+t*18,y+(t%2)*20,-3),4,chalk if j else jade)
    m.save('SM_SodaBottles')

def can():
    m=Mesh()
    lathe(m,[(211,-456,steel),(226,-445,steel),(226,-428,silver),(230,-418,slate),
             (228,-391,steel),(228,-382,cream),(228,-289,red),(228,-268,cream),
             (228,-168,cream),(228,-148,red),(228,-66,red),(228,-48,cream),
             (228,-28,slate),(228,-13,silver),(219,-8,silver),(65,-8,steel)],56)
    for r,z,c in [(228,-10,shine),(229,-446,steel),(195,-9,slate),(132,-6,silver),(118,-8,silver)]:
        hoop(m,r,z,8,c)
    m.oval((87,0,-6),(85,75,4),dark)
    m.oval((-52,0,-3),(86,56,6),shine)
    m.oval((-70,0,0),(42,31,6),steel)
    disc(m,(0,0,5),16,11,4,slate)
    for s in (-1,1):
        m.oval((s*214,0,-220),(26,125,126),marigold,32,14)
        m.oval((s*224,0,-220),(21,110,109),cream,32,14)
        m.oval((s*231,0,-217),(20,77,73),poppy,22,12)
        for i in range(5):
            a=tau*i/5
            m.oval((s*245,25*cos(a),-154+11*sin(a)),(12,31,11),fern,12,6,Matrix.Rotation(a,3,'X'))
        for i in range(6):
            a=i*pi/13+.9
            m.oval(rad(a,s*228,-218),(6,12,12),poppy,9,5,turn(a))
    m.save('SM_TinCan')

def racecar():
    m=Mesh()
    soft(m,(0,0,-103),(613,355,141),82,52,poppy)
    soft(m,(-2,0,-166),(617,333,44),43,15,crust)
    soft(m,(0,0,-30),(559,331,60),74,25,red)
    for y in [-38,38]:
        soft(m,(0,y,0),(507,37,4),14,2,cream)
    for s in (-1,1):
        soft(m,(s*302,0,-141),(42,335,44),18,14,shine)
        for t in (-1,1):
            for y,r,c in [(160,87,carbon),(199,68,dark),(202,55,silver),(206,41,slate),(209,19,marigold)]:
                m.tube([(s*187,t*y,-136),(s*187,t*(y+20),-136)],[r,r],c,28)
            m.oval((s*301,t*85,-84),(13,31,32),butter if s<0 else raspberry)
        for j in range(5):frontpanel(m,(s*308,(j-2)*20,-91),36,13,8,6,dark)
    disc(m,(32,0,2),73,4,1,chalk)
    for j,(x,y,l,r) in enumerate([(-8,0,64,0),(27,-9,94,.32)]):
        m.box((x,y,4),(20 if not j else l,l if not j else 20,2),denim,turn(r))
    m.tube([(0,-161,-112),(0,-285,-112)],[12,12],steel)
    for s in (-1,1):
        hoop(m,39,-112,13,gold,(s*39,-280,0))
    m.save('SM_WindupCar')

def plank():
    m=Mesh()
    for j in range(3):
        y=(j-1)*119; c=[timber,honey,peach][j]
        bevel(m,(0,y,-25),(708,115,50),7,c)
        for x in (-294,294):
            disc(m,(x,y,2),12,9,3,dark,n=10)
            disc(m,(x,y,3),8,9,2,steel,n=10)
            m.box((x,y,3.8),(13,3,1.8),carbon,turn(rr(0,pi)))
        for t in range(-2,3):
            off=t*17+y
            m.curve([(-328,off+rr(-6,6),0),(-122,off+rr(-7,4),0),
                     (0,off+rr(-3,7),0),(153,off+rr(-5,5),0),(331,off+rr(-5,4),0)],
                    [.5,rr(1.6,3.1),rr(.9,2.8),rr(.5,1.5),.2],tint(c,rr(.54,.84)),5,4)
        x=rr(-202,193)
        for r in range(3):
            m.oval((x,y,1+r*.84),(40-r*11,17-r*6,1.8),[wood,c,edge][r],15,5)
    for x in (-294,294):bevel(m,(x,0,-64),(74,331,41),5,wood)
    m.save('SM_Offcut')

def ramp():
    m=Mesh()
    soft(m,(0,0,-35),(720,408,69),41,15,blue)
    soft(m,(0,0,-13),(706,395,26),39,11,pool)
    for i in range(3):
        for s in [-1,1]:
            soft(m,(-209+116*i,54*s,1),(27,145,4),11,1,shine,turn(.54*s))
    for i in range(6):
        a=tau*i/6
        soft(m,(175+49*cos(a),49*sin(a),1),(112,12,4),5,2,sky,turn(a))
        for s in (-1,1):
            soft(m,(175+82*cos(a)-s*12*sin(a),82*sin(a)+s*12*cos(a),1),(45,10,4),4,2,sky,turn(a+s*.82))
    for s in (-1,1):
        for x in (-142,-36,302):
            soft(m,(x,161*s,1),(104,8,3),3,1,chalk,turn(-.51))
        for j in range(16):
            x=rr(-333,333)
            m.tube([(x,s*190,-15),(x,s*192,rr(-58,-139))],[rr(10,19),2],pick([azure,porcelain,pool]),7,True)
    m.save('SM_IceRamp')

def beanbag():
    m=Mesh()
    # Flat-topped, patchwork bean bag with seams, patches and ears.
    for j,c in enumerate([turq,red,marigold,blue,poppy,lilac,turq,marigold,raspberry,blue]):
        rings=[]
        for i in range(10):
            a=(j+i/9)*tau/10
            b=sin(pi*i/9)*12
            rings.append([m.vert(rad(a,r+b,z),tint(c,f)) for r,z,f in
                         [(2,-320,.6),(199,-323,.69),(247,-279,.8),(259,-176,.91),
                          (255,-76,1),(226,-19,1),(159,-4,1),(2,-1,1)]])
        m.bands(rings,True)
        a=tau*j/10
        for k in range(7):
            r=59+24*k
            m.box(rad(a,r,-r*.037+1.2),(12,5,4),chalk,turn(a))
    disc(m,(0,0,2),52,9,4,saffron,n=25)
    for s in (-1,1):
        for t in (-1,1):disc(m,(s*12,t*12,3),6,3,1,wood,n=9)
        m.oval((-224,s*115,-152),(21,24,44),dark)
        dot(m,(-240,s*113,-135),9,cream)
        m.oval((-190,s*136,-53),(64,76,72),turq)
        m.oval((-221,s*149,-51),(41,47,43),candy)
    m.curve([(-243,-65,-189),(-258,0,-223),(-243,65,-189)],[4,9,4],carbon)
    m.save('SM_RagBall')

# Scenery. All geometry is closed, including the inside of the excavation.
def rock(m,p,R,c,A):
    x,y,z=p
    rings=[]
    for dz,b,f in [(-.93,.61,.54),(-.36,1,.82),(.51,.94,.97),(.92,.73,1.05)]:
        ring=[]
        for j in range(7):
            t=tau*j/7
            v=Vector((R[0]*b*cos(t)*rr(.91,1.11), R[1]*b*sin(t)*rr(.89,1.08),R[2]*dz*rr(.81,1.19)))
            ring.append(m.vert(Vector(p)+turn(A)@v,tint(c,f)))
        rings.append(ring)
    m.bands(rings,True)

def sprout(m,p,d,col=None):
    # Five bent lanceolate leaves.
    for j in range(5):
        a=tau*j/5+rr(-.18,.18)
        h=rr(.68,1.12)*d; w=rr(.18,.32)*d
        mid=pick([moss,leafy,fern]) if col is None else col
        pts=[]
        for x,y,z,c in [(0,0,-.06*h,fern),(.2*h,-w*.52,.57*h,mid),(.25*h,w*.52,.47*h,mid),
                        (.45*h,0,.47*h,tint(mid,1.18)),(.78*h,0,h,acid if col is None else col)]:
            pts.append(m.vert(Vector(p)+turn(a)@Vector((x,y,z)),c))
        for f in [(0,1,3),(0,3,2),(0,2,1),(1,4,3),(3,4,2),(2,4,1)]:
            m.face([pts[k] for k in f],True)

def daisy(m,p,k):
    c=pick([chalk,cream,butter,candy,ceramic])
    A=turn(rr(-pi,pi))@Matrix.Rotation(rr(.12,.8),3,'X')
    mid=Vector(p)+Vector((k*.21,0,1.7*k))
    m.tube([p,mid],[.085*k,.048*k],fern,5)
    for j in range(6):
        a=tau*j/6
        m.oval(mid+A@Vector(rad(a,.55*k,0)),(k*.52,k*.24,k*.16),c,6,4,A@turn(a),True)
    m.oval(mid+A@Vector((0,0,.12*k)),(k*.38,k*.38,k*.28),marigold,8,5,A)

def fungus(m,p,k):
    x,y,z=p
    m.tube([(x,y,z-7),(x,y,z+k*.48),(x+.12*k,y,z+k*.94)],
           [k*.32,k*.25,k*.19],[dust,cream,cream],10)
    c=pick([red,raspberry,marigold,poppy])
    x+=.12*k
    lathe(m,[(.13*k,.79*k,timber),(.61*k,.8*k,cream),(.68*k,.86*k,cream),
             (.64*k,1*k,c),(.52*k,1.2*k,c),(.33*k,1.32*k,c),(.07*k,1.35*k,c)],
          n=16,pos=(x,y,z))
    for j in range(6):
        a=tau*j/6
        m.oval((x+.52*k*cos(a),y+.52*k*sin(a),z+1.19*k),(.07*k,.11*k,.12*k),cream,7,5,turn(a))
    m.oval((x+.04*k,y,z+1.34*k),(.19*k,.19*k,.046*k),chalk,8,5)

def wall():
    m=Mesh()
    n=132
    az=[j*tau/n for j in range(n)]
    def warp(a,level):
        return 100*sin(a*5+.38*level)+103*sin(a*9-.14*level)+69*sin(a*32+.8*level)+42*sin(a*12)
    layers=[]
    palette=[rgb(c) for c in ('664C61','87605D','A46B55','915449','AF644F','A0615B',
             'B47050','CA8458','C77A55','DB9667','B26547','AA624C','935A4B','985637','744333')]
    for i,c in enumerate(palette):
        u=i/len(palette)
        basez=u*(Z-265)-86
        def dz(a,u):
            return (1-u**4)*(113*sin(3*a+u*6)+124*sin(5*a-u*4)+37*sin(10*a+5*u)+41*cos(18*a))
        for step,extrude,shade in [(0,150,.74),(.11,0,.87),(.19,-38,.94),(.86,-110,1),(.98,23,.93)]:
            z=basez+step*(Z-265)/len(palette)
            ring=[]
            for a in az:
                rr0=6220+extrude+warp(a,i+step)+rr(-48,48)
                h=z+dz(a,u+step/len(palette))+rr(-40,40)
                ring.append(m.vert(rad(a,rr0,h),tint(c,shade*rr(.9,1.08))))
            layers.append(ring)
    for r,z,c in [(6170,Z-313,wood),(5990,Z-224,fern),(5930,Z-89,moss),(5970,Z-26,acid),
            (6030,Z,grass),(7930,Z,moss),(10900,Z,grass),(16100,Z-120,leafy),(16220,-888,edge),(6510,-888,plum)]:
        layers.append([m.vert(rad(a,r+(warp(a,16)*.26 if r<6500 else 0),z),tint(c,rr(.91,1.06))) for a in az])
    m.bands(layers+[layers[0]],True,False)

    # Broken ledges, sediment streaks, sprouting gardens and dark drainage pipes.
    for i in range(92):
        a=i*2.39996
        h=rr(401,Z-770)
        k=rr(220,532)
        rr0=6130+warp(a,h/697)*.46
        p=rad(a,rr0,h)
        c=pick([soil,clay,wood,copper,peach])
        rock(m,p,(k*.72,1.45*k,.78*k),c,a)
        if i%3==1:
            q=rad(a,rr0-.19*k,h+.63*k)
            rock(m,q,(.67*k,1.26*k,.18*k),fern,a)
            rock(m,(q[0],q[1],q[2]+.09*k),(.62*k,1.22*k,.17*k),moss,a)
            for j in range(6):
                p=rad(a+rr(-.74,.74)*k/rr0,rr0-k*rr(.24,.54),h+k*.84)
                sprout(m,p,k*rr(.23,.68))
                if j==2:daisy(m,p,k*.23)
                if j==1 and i%2==0:fungus(m,p,k*.47)
        if i%3==2:
            for j in range(5):
                b=a+.04*rr(-1,1)
                rock(m,rad(b,rr0-rr(10,k*.5),h+rr(-1,1)*k),(39,rr(80,173),rr(26,77)),timber,b)
    for i in range(14):
        a=i*2.4+1.7
        h=rr(1170,Z-790)
        q=Vector(rad(a,5540,h))
        R=turn(a)@Y
        rings=[]
        for z,r,c in [(-28,198,carbon),(-20,239,slate),(-10,290,steel),(36,290,rust),(57,240,copper),
                      (975,240,rust),(975,185,carbon),(55,185,carbon)]:
            rings.append([m.vert(q+R@Vector(rad(b,r,z)),c) for b in np.arange(20)*tau/20])
        m.bands(rings+[rings[0]],True,False)
        for j in range(8):
            m.oval(q+R@Vector(rad(j*tau/8,252,-19)),(23,23,21),dark,7,4,sharp=True)
        if i%2:
            pts=[q+R@Vector((188,0,293)),q+R@Vector((144,25,-93)),q+R@Vector((514,-80,-236)),
                 q+R@Vector((840,-150,-114)),q+R@Vector((1339,62,399)),q+R@Vector((1298,90,900))]
            m.curve(pts,[24,32,34,24,18,18],dark,8)
    # Trailing roots with little vines. Upper rim is turf, clear along the chase line.
    for i in range(42):
        a=i*tau/42+rr(-.035,.035)
        h=Z-rr(115,360)
        t=rr(540,2300)
        side=pick([-1,1])
        pts=[rad(a,6320,h),rad(a,5860,h-178),rad(a+side*.037,5710,h-.28*t),
             rad(a+side*.024,5730,h-.71*t),rad(a+side*.06,5750,h-t)]
        c=pick([edge,fern,shamrock,wood])
        m.curve(pts,[62,49,33,18,2],c,8)
        for j in range(2,5):
            p=Vector(pts[j])
            m.curve([p,p+turn(a)@Vector((-27,-side*113,-69)),p+turn(a)@Vector((36,-side*196,-281))],
                    [15,9,1.4],c,6,3)
            if j==2:sprout(m,p,153)
    for i in range(192):
        a=rr(0,tau)
        if abs(cos(a))<.18 or abs(sin(a))<.11: continue
        r=rr(6024,12380)
        s=rr(76,515)
        c=pick([moss,fern,grass,shamrock])
        rock(m,rad(a,r,Z+s*.15),(s*1.2,s,s*.75),c,a)
        if i%9==0:daisy(m,rad(a,r+56,Z+s*.29),s)
        if i%5==0:sprout(m,rad(a,r-40,Z),s)
    m.save('SM_PitWall')

# Low-poly scenery variants. Keep the climbing meshes detailed and the background cheap.
def scrap(m,p,R,k,kind):
    def pos(x,y,z):return Vector(p)+R@Vector((x*k,y*k,z*k))
    def box(c,x,y,z,a,b,d,U=None):
        m.box(pos(x,y,z),(a*k,b*k,d*k),c,R if U is None else R@U)
    def wheel(x,y,z,r,c):
        m.tube([pos(x,y,z-r*.38),pos(x,y,z+r*.38)],[r*k,r*k],c,12,True)
    def ring(x,y,z,r,d,c,n=10):
        rings=[]
        for a,b,f in [(r-d,-.4,1),(r-d*.2,-.46,.91),(r,-.39,.81),(r,.28,.87),
                      (r-d*.21,.4,1),(r-d,.4,.82)]:
            rings.append([m.vert(pos(x+a*cos(t),y+a*sin(t),z+b*d),tint(c,f)) for t in np.arange(n)*tau/n])
        m.bands(rings+[rings[0]],True,False)
    c=pick([turq,marigold,cream,red,lilac,sea,steel,copper,poppy,wood])
    if kind==0: # beam with flanges
        for side in (-1,1):box(copper,0,0,side*104,180,1040,27)
        box(rust,0,0,0,21,1040,202)
        for s in (-1,1):
            box(iron,0,s*366,0,161,19,187)
    elif kind==1: # tread, wheel, hub
        m.tube([pos(-99,0,0),pos(99,0,0)],[243*k,243*k],carbon,16,True)
        for j in range(12):
            a=tau*j/12
            box(dark,0,240*cos(a),240*sin(a),196,25,95,Matrix.Rotation(a,3,'X'))
        for s in (-1,1):
            for x,r,col in [(95,171,steel),(106,137,slate),(113,83,c)]:
                m.tube([pos(s*x,0,0),pos(s*(x+8),0,0)],[r*k,r*k],col,12,True)
    elif kind==2: # packing crate
        box(wood,0,0,0,428,560,404)
        for s in (-1,1):
            for q in (-1,1):
                box(timber,s*216,q*232,0,36,46,392)
                box(timber,s*216,0,q*189,36,558,44)
            for q in (-1,1):box(peach,s*218,0,0,28,577,41,Matrix.Rotation(q*.59,3,'X'))
    elif kind==3: # dented steel drum
        for z,r,h,col in [(0,188,535,c),(0,193,175,cream),(-237,197,22,iron),
                          (237,197,22,iron),(-94,196,24,slate),(94,196,24,slate)]:
            m.tube([pos(0,0,z-h/2),pos(0,0,z+h/2)],[r*k,r*k],col,14,True)
        wheel(80,0,272,26,slate)
    elif kind==4: # house appliance
        box(c,0,0,0,367,535,606)
        for s in (-1,1):
            box(steel,s*184,0,211,24,513,122)
            for y in range(4):box(dark,s*199,-205+43*y,211,15,22,34)
            box(cream,s*199,132,211,16,93,75)
            for x,r,col in [(175,194,slate),(193,169,shine),(211,146,navy),(225,132,denim)]:
                m.tube([pos(s*x,0,-49),pos(s*(x+20),0,-49)],[r*k,r*k],col,16,True)
    elif kind==5: # stack of old paperbacks
        for j,col in enumerate([wood,c,navy,raspberry,moss]):
            off=rr(-61,61)
            U=turn(rr(-.3,.3))
            box(cream,off,0,68*j-135,302,487,57,U)
            for s in (-1,1):box(col,off,0,68*j-135+s*28,332,511,11,U)
            box(col,off+152,0,68*j-135,28,504,63,U)
    elif kind==6: # traffic barricade
        box(cream,0,0,48,69,722,215)
        for s in (-1,1):
            box(iron,0,s*241,-138,41,43,434)
            box(red,0,s*241,195,43,44,54)
        for i in range(-2,3):box(marigold,0,i*125,48,72,64,214,Matrix.Rotation(.37,3,'X'))
    elif kind==7: # discarded length of corrugated pipe
        for r,h,col in [(151,800,slate),(130,833,dark)]:
            m.tube([pos(-h/2,0,0),pos(h/2,0,0)],[r*k,r*k],col,12,True)
        for j in range(-2,3):
            m.tube([pos(165*j-18,0,0),pos(165*j+18,0,0)],[175*k]*2,copper,12,True)
    elif kind==8: # cube with toy bricks
        box(c,0,0,0,512,512,313)
        for s in [-1,1]:
            for q in [-1,1]:wheel(123*s,123*q,185,86,c)
    elif kind==9: # plank
        for j in (-1,0,1):box(timber,0,j*86,0,760,79,56)
        for x in (-280,280):box(wood,x,0,-41,83,264,41)
    elif kind==10: # block battery
        box(denim,0,0,0,401,642,373)
        box(c,0,0,179,417,667,102)
        for s in (-1,1):wheel(0,s*231,271,49,red if s==1 else dark)
        for x in (-199,199):
            box(cream,x,0,-16,9,357,160)
            box(red,x*1.03,-90,-16,7,78,22)
            box(red,x*1.03,-90,-16,7,22,78)
            box(denim,x*1.03,90,-16,7,78,22)
    else: # puzzle tile
        box(c,0,0,0,460,455,448)
        for s in (-1,1):
            for z in (-201,201):box(cream,229*s,0,z,15,414,22)
            for y in (-201,201):box(cream,229*s,y,0,15,23,404)
            for j in (-1,1):
                box(cream,229*s,j*55,0,17,37,285,Matrix.Rotation(j*.39,3,'X'))
            box(cream,229*s,0,-50,17,125,33)

def along(a,tilt=.56):
    return turn(a)@Matrix.Rotation(rr(-tilt,tilt),3,'X')@Matrix.Rotation(rr(-tilt,tilt),3,'Y')

def heap():
    m=Mesh()
    # Central mound with a dense, leaning column of obsolete housewares at its summit.
    rings=[]
    for j in range(18):
        z=-390+j*369
        r=1810-76*j
        c=pick([plum,wood,rust,denim,copper,slate])
        rings.append([m.vert(rad(a+rr(-.033,.033),r+rr(-148,143),z+rr(-81,99)),tint(c,rr(.53,1.04))) for a in np.arange(19)*tau/19])
    m.bands(rings,True)
    for j in range(15):
        z=160+j*409
        r=1772-81*j
        n=int(tau*r/441)
        for i in range(n):
            a=(i+j*.37)*tau/n
            k=rr(.87,1.43) if j else rr(.81,1.18)
            p=rad(a,r+rr(-62,65),z+rr(-101,106))
            kind=pick([0,1,1,2,2,3,3,4,5,6,7,8,9,10,11])
            scrap(m,p,along(a+rr(-.38,.38)),k,kind)
            if i%4==1:
                p=rad(a+.043,r+245,z+116)
                sprout(m,p,rr(202,361))
                if j%2:fungus(m,p,rr(130,212))
                else:daisy(m,p,149)
    for i in range(24):
        a=tau*i/24
        scrap(m,rad(a,rr(2010,2241),146),along(a,.35),rr(.55,.89),pick([1,2,3,4,5,8,11]))
    for j in range(4):
        a=j*pi/2
        p=rad(a,229,6440)
        scrap(m,p,along(a,.19),1.48,[2,1,4,11][j])
        sprout(m,rad(a,373,6753),385)
        daisy(m,rad(a,270,6814),199)
    # Arcs of exposed heavy cable tie the silhouettes together.
    for j in range(14):
        a=j*2.4
        h=rr(633,5533)
        r=1810-h*.2
        m.curve([rad(a,r,h),rad(a+.17,r+380,h-301),rad(a+.39,r+515,h-1081),
                 rad(a+.57,r+554,h-1154),rad(a+.74,r+140,h-332),rad(a+.82,r,h)],
                [28]*6,carbon if j%2 else denim,8)
    # Debris half buried in the wall.
    for i in range(85):
        a=i*2.4; h=rr(1000,Z-580)
        p=rad(a,5930+warp_offset(a,h),h)
        scrap(m,p,along(a+.04,1.57),rr(1.18,1.72),pick([1,2,3,4,5,8,10,11]))
    m.save('SM_ScrapHeap')

def warp_offset(a,h):
    return 89*cos(5*a+h/775)+59*sin(9*a-h/1030)

def floor():
    m=Mesh()
    # A warm, trampled trail through the growth around the foot of the pit.
    rings=[]
    n=138
    for r,z,c in [(124,-5,plum),(2090,-4,plum),(2350,-2.4,wood),(2600,-1.9,fern),
                  (2890,-1.8,moss),(3120,-1.5,leafy),(3250,-1,acid),(3300,-.85,soil),
                  (3580,-.71,dust),(3860,-.67,dust),(4100,-.75,dust),(4260,-.89,peach),
                  (4312,-1.11,moss),(4610,-1.3,leafy),(5070,-1.52,fern),(5830,-1.76,wood),
                  (6680,-1.9,plum),(6685,-731,plum),(124,-734,plum)]:
        ring=[]
        for j in range(n):
            a=tau*j/n
            dr=58*cos(12*a)+51*cos(23*a)+91*sin(8*a)+44*sin(35*a)
            ring.append(m.vert(rad(a,r+(dr if 2000<r<6000 else 0),z),tint(c,rr(.87,1.07))))
        rings.append(ring)
    m.bands(rings,True)
    # Scattered chips of clay and old wheel marks are level with the floor.
    for j in range(704):
        a=rr(0,tau)
        r=rr(3200,4350)
        k=rr(4,36)
        c=pick([soil,timber,dust,peach,cream])
        m.oval(rad(a,r,-.63),(k*.62,k*1.42,.86),c,6,3,turn(a+rr(-.66,.66)),True)
    for i in range(14):
        a=i*tau/14+rr(-.13,.13)
        r=rr(3410,4160)
        for j in range(16):
            b=a+.009*j
            for s in (-1,1):
                m.box(rad(b,r+s*28+21*sin(j*.28),-.18),(55,8,.64),
                      mix(soil,dust,.58+.39*abs(j-8)/8),turn(b+.37*s))
    # Dense grass banks at both sides, keeping the middle route readable.
    for j in range(542):
        a=rr(0,tau); r=pick([rr(2360,3100),rr(4460,5250)])
        k=rr(19,122)
        if 2650<r<4800:k=min(k,58)
        sprout(m,rad(a,r,0),k)
        if j%8==1:daisy(m,rad(a,r,0),k*rr(.42,.75))
    for j in range(86):
        a=tau*j/86+rr(-.026,.026)
        k=rr(83,202)
        r=rr(5080,5424)
        rock(m,rad(a,r,22),(1.24*k,1.65*k,.73*k),pick([moss,leafy,fern,shamrock]),a)
        if j%3:
            fungus(m,rad(a-.02,r-82,0),k*1.54)
            fungus(m,rad(a+.01,r-111,0),k*.76)
        else:daisy(m,rad(a,r,0),k*1.13)
    # The dump continues all the way around the inner wall with larger items
    # behind tilted planks and half-buried toy parts.
    for j in range(122):
        a=tau*j/122
        r=rr(5455,5713)
        h=rr(50,256)
        scrap(m,rad(a,r,h),along(a,.72),rr(.82,1.3),random.randrange(12))
        if j%3!=1:
            scrap(m,rad(a+.016,r+138,h+423),along(a,1.1),rr(.97,1.46),pick([0,1,3,4,5,8,9,10,11]))
        if j%6==1:
            scrap(m,rad(a-.02,r+322,h+813),along(a,.6),rr(.82,1.43),pick([0,1,4,5,8,9,10,11]))
        if j%5==1:
            k=rr(211,312)
            sprout(m,rad(a,r-188,324),k)
            daisy(m,rad(a+.011,r-189,334),k*.64)
    m.save('SM_PitFloor')

if __name__=='__main__':
    if '--scenery' not in sys.argv:
        fridge()
        television()
        tire()
        bottles()
        can()
        racecar()
        plank()
        ramp()
        beanbag()
    random.seed(6405)
    wall()
    heap()
    floor()
