"""Lantern Market. All centres at ground level, doors facing local -X."""
import os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from junkyard import *
random.seed(823)
bronze=rgb('BC7647',.48)
tile=rgb('88373D')
seafoam=rgb('329199')
oak=rgb('824F3B')
brass=rgb('F5BE60',.36)
glow=rgb('FFD17C',.015)
cream=rgb('F6C894')
rubber=rgb('423138')
leather=rgb('AF5433')
def lantern(m,x,y,z,k=1):
    m.oval((x,y,z),(18*k,18*k,30*k),glow,12,8)
    for s in [-1,1]:
        m.tube([(x,y,z+s*21*k),(x,y,z+s*30*k)],[19*k,13*k],bronze,10)
        m.tube([(x,y+16*k,z-22*k),(x,y+16*k,z+22*k)],[2.5*k]*2,oak,5)
def window(m,r,a,z,t,s=1):
    # Brass portholes on a bent wall.
    center=Vector(rad(a,r,z))
    d=Vector(rad(a,1,0)); b=Vector(rad(a+pi/2,1,0))
    for l,w,c in [(4,52,oak),(8,46,brass),(11,39,glow)]:
        m.tube([center-d*12,center+d*l],[w*s]*2,c,20)
    for v in [Vector((0,0,1)),b]:
        m.tube([center+d*14-v*(43*s),center+d*14+v*(43*s)],[4*s]*2,t,8)
def entrance(m,r,c):
    for k in range(-4,5):
        h=128+sqrt(1-(k/4.3)**2)*43
        m.box((-r-12,k*14,h*.5),(51,13.1,h),tint(oak,rr(.8,1.3)))
    arc=[(-r-38,66*sin(t),109+71*cos(t)) for t in np.linspace(-pi/2,pi/2,19)]
    arc=[(-r-38,-66,0)]+arc+[(-r-38,66,0)]
    m.tube(arc,[9]*len(arc),c)
    dot(m,(-r-48,36,74),10,brass)
    for j in range(3):m.box((-r-62-j*32,0,14-4*j),(41,151,15),oak)
    for s in [-1,1]:
        m.box((-r-26,s*77,169),(101,11,11),oak)
    lantern(m,-r-72,88,130)
def tin():
    m=Mesh()
    disc(m,(0,0,460),229,459,9,seafoam)
    for z in [14,26,213,241,405,416,454]:
        disc(m,(0,0,z),239,10,4,bronze,n=25)
    for z in [28,265]:
        for a in [pi-.75,pi+.75,-1.45,1.45,.6,-.6]:
            window(m,230,a,87+z,oak)
    entrance(m,227,brass)
    lathe(m,[(278,441,oak),(284,461,tile),(159,552,tile),(131,572,bronze),(50,595,brass),(0,602,tile)],36)
    for i in range(16):
        a=i*pi/8
        m.tube([rad(a,279,467),rad(a,37,597)],[5,3],bronze,6)
    m.tube([(60,75,527),(60,75,661),(48,65,674)],[36,36,44],oak,16)
    m.save('SM_TownTin')
def kettle():
    m=Mesh()
    lathe(m,[(10,1,oak),(196,1,bronze),(260,72,tile),(288,153,tile),(275,236,tile),(215,319,tile),
             (162,352,tile),(158,376,brass),(166,396,bronze),(10,422,bronze)],48)
    m.tube([(0,0,394),(0,0,451)],[29,20],brass)
    dot(m,(0,0,456),38,oak)
    m.curve([(0,232,140),(0,337,176),(-49,426,302),(-78,513,361)],[96,67,45,56],tile,20)
    m.tube([(-76,503,354),(-82,531,371)],[57,66],brass,24)
    m.tube([(-82,531,371),(-83,534,373)],[49,49],carbon,24)
    m.curve([(0,-231,269),(0,-257,458),(0,-157,594),(0,123,604),(0,255,463),(0,231,263)],[21]*6,oak,12)
    for i in range(14):
        a=i*tau/14
        m.oval(rad(a,272,235),(13,29,17),cream,10,5,turn(a))
    for a in [pi+.74,pi-.74,-1.61,-.47,.47]:
        window(m,283,a,154,tile,1.12)
    entrance(m,283,cream)
    m.save('SM_TownKettle')
def boot():
    m=Mesh()
    soft(m,(0,124,36),(414,747,70),150,25,rubber)
    soft(m,(0,124,105),(399,718,126),149,42,leather)
    m.oval((0,240,122),(199,240,110),leather)
    soft(m,(0,-9,299),(389,427,423),119,65,leather)
    soft(m,(0,-9,506),(424,452,84),108,23,cream)
    soft(m,(0,-9,535),(358,401,39),97,11,oak)
    for h in [223,296,369]:
        for s in [-1,1]:
            dot(m,(s*94,197,h),19,brass)
            m.tube([(s*94,210,h),(-s*94,210,h+56)],[10,10],cream,9)
    for j in range(-9,10):
        m.box((-194,119+30*j,63),(8,19,6),cream)
    window(m,198,pi,313,oak,1.4)
    window(m,304,pi-.96,124,oak,.78)
    entrance(m,197,brass)
    m.tube([(54,-57,510),(54,-57,654),(54,-57,671)],[32,32,49],bronze,16)
    m.save('SM_TownBoot')
def stalls():
    m=Mesh()
    for s in [-1,1]:
        for u in [-1,1]:
            m.box((s*84,u*191,119),(13,15,238),oak)
    for j in range(-4,5):
        y=j*46
        c=tile if j%2 else cream
        m.tube([(-119,y,195),(0,y,255),(119,y,195)],[26]*3,c,8)
        m.oval((-114,y,192),(21,23,32),c,10,6)
    soft(m,(0,0,49),(198,410,94),16,10,oak)
    soft(m,(0,0,99),(222,427,15),9,6,bronze)
    for k,c in enumerate((poppy,saffron,leafy)):
        y=(k-1)*130
        m.box((-10,y,113),(111,124,21),cream)
        for j in range(24):
            dot(m,(-53+(j%4)*26,y-45+((j//4)%4)*28,135+24*(j//16)),13,tint(c,rr(.75,1.18)))
    for s in [-1,1]:lantern(m,-91,191*s,154,.83)
    m.save('SM_TownStall')
    m=Mesh()
    for v in [-1,1]:
        m.box((0,0,v*275),(61,1051,32),bronze)
        m.box((0,0,v*174),(34,1051,17),dark)
    for j in range(-17,18):m.box((0,j*30,0),(18,13,555),steel)
    m.box((-20,0,0),(18,1051,96),dark)
    for j in range(-8,9):m.box((-35,j*57,0),(11,29,96),brass,Matrix.Rotation(.38,3,'X'))
    m.save('SM_Portcullis')
    m=Mesh()
    for j in range(7):
        a=tau*j/7
        m.tube([(0,0,0),(0,55*sin(a),55*cos(a))],[8,5],poppy,8)
    pts=[(0,56*sin(a),56*cos(a)) for a in np.linspace(0,tau,33)]
    m.tube(pts,[8]*len(pts),poppy,8)
    m.tube([(-18,0,0),(18,0,0)],[16,16],brass,8)
    m.tube([(-11,0,0),(-11,0,100)],[13,19],dark,10)
    m.tube([(-11,0,98),(-11,0,112)],[30,30],bronze,12)
    m.save('SM_Valve')
def span():
    m=Mesh()
    for j in range(24):
        m.box((-790.625+j*68.75,0,-11),(67,822,26),tint(oak,rr(.86,1.31)))
    for side in (-1,1):
        y=347*side
        for x in range(-825,826,550):
            m.tube([(x,y,-90),(x,y,132)],[14,11],bronze,10)
            lantern(m,x,y,157,.74)
        for z in [-24,73,125]:
            pts=[(x,y,z-27*abs(cos(x*pi/550))) for x in np.linspace(-825,825,49)]
            m.tube(pts,[21 if z<0 else 9]*49,carbon if z<110 else copper,9)
        for i in range(5):
            pts=[(x,y+side*(i-1)*29,-74-i*17-97*cos(x*pi/1650)) for x in np.linspace(-825,825,25)]
            m.tube(pts,[19]*25,[carbon,bronze,steel,clay,poppy][i],8)
    m.save('SM_TownSpan')
if __name__=="__main__":
    if '--span' not in sys.argv:
        tin()
        kettle()
        boot()
        stalls()
    span()
