"""Dump exterior, crushed waste strata, three-dimensional props and distant skyline."""
from pathlib import Path
import sys,random
sys.path.insert(0,str(Path(__file__).resolve().parent))
from foundry_art import *
from landfill_props import scatter
random.seed(911)
dirt=rgb('645647',.992)
shale=rgb('423D39',.983)
ash=rgb('696861',.987)
foil=[rgb(c,.62) for c in ['5C5B58','B7B1A1','99938A','9F9983','A19A86','C9BFA6','3D474D','2B3031','736954','494648','81654A','006B80','9D4A38','E7DBB5']]
rr=random.uniform
pick=random.choice
def surface(m,M,N,fn):
    verts=[]
    for i in range(M+1):
        line=[]
        for j in range(N+1):
            pos,c=fn(i/M,j/N)
            line.append(m.vert(pos,c))
        verts.append(line)
    for i in range(M):
        for j in range(N):
            a,b,c,d=verts[i][j],verts[i+1][j],verts[i+1][j+1],verts[i][j+1]
            m.face((a,b,c))
            m.face((a,c,d))
def paper(m,x,y,z,k=1):
    a=rr(-pi,pi); u,v=rr(7,45)*k,rr(5,22)*k
    c=pick(foil)
    A=Matrix.Rotation(a,3,'Z')@Matrix.Rotation(rr(-.46,.46),3,'X')
    indices=[]
    for p,q in ((-1,-1),(0,-1),(1,-1),(.8,1),(-.2,1),(-.84,.91)):
        r=A@Vector((p*u,q*v,rr(-6,8)*k))
        indices.append(m.vert((x+r.x,y+r.y,z+r.z),tint(c,rr(.7,1.13))))
    m.face([indices[j] for j in (0,1,4,5)],True);m.face([indices[j] for j in (1,2,3,4)],True)
def wire(m,x,y,z,k):
    p=[]
    for j in range(34):
        a=j*.55
        p.append((x+cos(a)*115*k+k*3*j,y+sin(a)*98*k-2*k*j,z+k*(48*sin(a+.4)+64)))
    m.tube(p,[4.6*k]*len(p),pick([zinc,black,wine,oxide]),6)
def rim():
    m=Mesh()
    def h(x,y):
        # Packed mud between broken heaps; the wheel travels on the centre line.
        d=max(0.,abs(y)-635.-28*sin(x*.0046))
        return -1.7+min(1.,d/540.)*(234+83*cos(x*.007+y*.003)+112*sin(x*.0031-y*.002)+43*sin(y*.019))+min(1.,d/1900.)*(156+119*sin(x*.00167+y*.004)) 
    def pos(u,v):
        x=-9350.+u*9350
        y=-2270.+4540*v
        f=min(1.,max(0.,(abs(y)-614)/250))
        x+=rr(-54,54)*f
        y+=rr(-24,24)*f
        z=h(x,y)+rr(-62,62)*f
        return (x,y,z),tint(pick([ash,dirt,shale]) if f>.3 else dirt,rr(.67,1.28))
    surface(m,115,63,pos)
    surface(m,18,62,lambda u,v: ((rr(-48,128)*(1-u),v*4612-2306,-1866*(1-u)+h(0,v*4612-2306)*u-7),shale))
    for j in range(402):
        x=rr(-8634,-117)
        y=pick([-1,1])*rr(842,1852)
        z=h(x,y)
        k=rr(.67,1.67)
        if j%16==0:wire(m,x,y,z,k)
        scatter(m,(x,y,z-38*k),k)
    for j in range(2360):
        x=rr(-8230,0)
        y=pick([-1,1])*rr(138,1511)
        paper(m,x,y,h(x,y)+rr(-6,20),rr(.64,1.53) if abs(y)>300 else .57)
    for j in range(186):
        x,y=rr(-6639,-10),rr(-224,224)
        if j%4:paper(m,x,y,1,.45)
        else:m.oval((x,y,0),(14,9,4),pick(foil),6,3,None,True)
    for j in range(26):
        y=rr(-930,930)
        m.tube([(-31,y,-43),(61,y,-135),(rr(102,214),y+rr(-85,85),-273)],[14,11,7],pick([wine,black,zinc]),7)
    # Landfill horizon. Patchwork low hills, cranes, vent stacks and gulls.
    for j in range(65):
        a=pi*.28+pi*1.44*j/64
        r=rr(3920,7310)
        x,y=-4350+r*cos(a),r*sin(a)
        m.oval((x,y,-424),(rr(1340,2480),rr(1500,2670),rr(709,1344)),pick([shale,ash,dirt]),15,8)
        if j%4:continue
        x,y=-4350+12450*cos(a),12450*sin(a)
        for k in range(6):
            h1=rr(492,1813)
            m.box((x+463*k,y,h1/2),(771,692,h1),tint(oil,rr(.5,1.4)))
            if k%2:rod(m,(x+463*k,y,214),(x+463*k,y,h1+1427),67,oil,10)
        if j%8==0:
            strut(m,(x,y,1022),(x+852,y,2449),82,101,black)
            rod(m,(x-1481,y,1749),(x+2988,y,1844),49,black)
            rod(m,(x+852,y,2449),(x+2988,y,1844),12,black)
    for j in range(37):
        x,y,z=rr(-9310,2130),pick([-1,1])*rr(4051,7981),rr(1116,3161)
        for s in (-1,1):
            m.curve([(x,y,z),(x+28*s,y,z+17),(x+71*s,y+6,z+9)],[3,5,1],oil,5,3)
    # The chase ends above a collapsed pit. Leave the camera side clear.
    def throat(u,v):
        a=2*pi*v
        r=1050+74*sin(13*a-u*7)+61*sin(27*a+u*11)+rr(-32,32)
        z=-2950+u*(2905+36*sin(a*6)+18*sin(a*13))
        return (max(-95.,1050+r*cos(a)),r*sin(a),z),pick([shale,dirt])
    surface(m,40,95,throat)
    def ledge(u,v):
        a=2*pi*v
        r=913+u*4280
        x,y=1050+r*cos(a),r*sin(a)
        ridge=min(1.,max(0.,(r-1010)/432))
        z=rr(-32,11)+min(1.,max(0.,x/1570))*(243+111*sin(v*67)+rr(-96,132))
        # Bury the uneven upper edge of the shaft under a continuous rolled lip.
        z=-267+(z+267)*ridge
        if x<40:z=min(z,-110)
        return (x,y,z),pick([shale,ash,dirt])
    surface(m,45,126,ledge)
    m.oval((1102,0,-2970),(2320,2450,527),shale,22,11)
    for j in range(422):
        a=rr(0,2*pi)
        r=rr(963,1120)
        x,y=1050+r*cos(a),r*sin(a)
        z=rr(-2720,-208)
        scatter(m,(x,y,z),rr(.98,2.12))
        if j%11==0:
            cable(m,(x,y,z),(1050+962*cos(a+.78),962*sin(a+.78),z-90),258,8,iron)
    for j in range(229):
        x,y=rr(2230,4725),rr(-2953,2953)
        scatter(m,(x,y,rr(36,181)),rr(1.1,3.21))
    for j in range(57):
        x=rr(2454,6550)
        m.oval((x,rr(-7220,7220),-364),(rr(702,1382),rr(673,1190),rr(474,1024)),pick([shale,dirt]),13,7)
    m.save('SM_SlagRim')

def nest():
    m=Mesh()
    def h(x,y):
        d=max(0.,abs(y)-411+71*cos(x*.01),-x-611.)
        return -1.25+min(1.,d/697)*(910+151*cos(x*.004-y*.007)+128*sin(.023*x)+132*sin(.015*y))
    def pos(u,v):
        x=-1571+u*3444; y=-1612+3224*v
        f=min(1.,max(0.,(abs(y)-422)/274,(-x-645)/286))
        return (x,y,h(x,y)+rr(-56,56)*f),tint(pick([dirt,ash,shale]),rr(.71,1.07))
    surface(m,48,57,pos)
    for j in range(2):
        side=1 if j else -1
        c=pick([oil,shale])
        for i in range(15):
            x=-1380+221*i
            m.oval((x,side*(1346+rr(-95,121)),1042),(686,435,rr(824,1499)),shale,11,7)
            m.oval((x,side*1102,639),(323,rr(192,348),rr(388,718)),pick([dirt,shale]),9,6)
            if i%2==0:rod(m,(x,side*851,453),(x+rr(-352,521),side*904,1434),rr(10,34),pick([oil,brick,iron]))
        for i in range(5):
            y=side*(540+i*142)
            m.oval((1571,y,830),(335,325,rr(820,1430)),shale,13,8)
        winch(m,1073,side*542,347,98)
        sconce(m,1138,side*429,252,.91)
    m.oval((-1543,0,1186),(542,2701,1661),shale,18,9)
    m.oval((1500,0,1572),(481,1138,900),dirt,20,8)
    for j in range(8):
        x=1220+j*85
        hoop(m,x,0,140,503,65,brick if not j else iron,(-.34,pi+.34))
    hoop(m,1166,0,140,490,20,brass,(-.31,pi+.31))
    flange(m,1120,0,140,512,zinc)
    for j in range(317):
        x,y=rr(-1043,1223),pick([-1,1])*rr(510,990)
        if j%4==0:x,y=rr(-1119,-655),rr(-636,636)
        z=h(x,y)
        if j%9==0:wire(m,x,y,z,rr(.58,1.17))
        scatter(m,(x,y,z-33),rr(.69,1.26))
    for j in range(1190):
        x,y=rr(-1043,1232),rr(-998,998)
        if abs(y)<141 and j%7:continue
        paper(m,x,y,h(x,y)+rr(1,17),rr(.37,1.04) if abs(y)>291 else .43)
    for j in range(45):
        x,y=rr(-537,987),pick([-1,1])*rr(271,513)
        scatter(m,(x,y,h(x,y)),rr(.24,.6),pick([0,1,6,7]))
    for j in range(11):
        x=rr(-840,1516)
        cable(m,(x,-1073,1597),(x+rr(-481,528),1235,1690),rr(360,924),rr(3,11),pick([oil,black,brick]))
    for j in range(48):
        a=rr(.23,2.9)
        m.oval((1190,654*cos(a),126+648*sin(a)),(117,107,112),shale,8,5,None,True)
        scatter(m,(1168,692*cos(a),118+727*sin(a)),rr(.61,1.33))
    m.save('SM_SlagNest')
def chute():
    m=Mesh()
    def pos(u,v):
        a=2*pi*v;z=-285+u*8221
        r=954+104*sin(a*7+u*42)+84*sin(a*12-u*26)+rr(-60,60)
        return (r*cos(a),r*sin(a),z),pick([shale,shale,dirt])
    surface(m,65,61,pos)
    for j in range(340):
        a=rr(0,2*pi);z=rr(66,7800)
        x,y=845*cos(a),845*sin(a)
        scatter(m,(x,y,z),rr(1.2,2.65))
        if j%5==0:
            rod(m,(x,y,z+23),(x*.61,y*.61,z-rr(130,396)),rr(8,26),pick([iron,black,brick,zinc]))
        if j%8==0:
            cable(m,(x,y,z),(834*cos(a+1.53),834*sin(a+1.53),z-311),274,9,black)
    for j in range(643):
        a=rr(0,2*pi);z=rr(-120,7800)
        paper(m,767*cos(a),767*sin(a),z,rr(1,2.64))
    m.save('SM_SlagDrop')
def bank():
    # Strata continue from the bottom of the playable climb to the exit boards.
    m=Mesh()
    def wall(u,v):
        a=2*pi*v
        z=-670+10916*u
        r=9550+112*sin(a*31+u*22)+68*cos(a*57-u*4)+82*sin(a*8+u*32)
        return (r*cos(a),r*sin(a),z),pick([shale,dirt,ash])
    surface(m,59,204,wall)
    def top(u,v):
        a=2*pi*v
        r=9220+u*13200
        x,y=r*cos(a),r*sin(a)
        f=min(1.,max(0.,(abs(x)-464)/982,(r-11180)/1500))
        z=10235+f*(246+205*sin(a*39+u*48)+135*cos(a*21+u*76)+101*sin(u*92)+75*sin(a*109)+rr(-93,98))
        return (x,y,z),pick([shale,dirt,ash])
    surface(m,53,281,top)
    for i in range(640):
        a=rr(0,2*pi)
        z=rr(-200,9890)
        x,y=9460*cos(a),9460*sin(a)
        scatter(m,(x,y,z),rr(1.6,4.1))
        if i%7==0:
            cable(m,(x,y,z),(9480*cos(a+.13),9480*sin(a+.13),z-121),rr(257,892),rr(8,21),pick([iron,oxide,black]))
    for i in range(1240):
        a=rr(0,2*pi)
        x,y=rr(9250,9760)*cos(a),rr(9250,9760)*sin(a)
        paper(m,x,y,rr(-217,9780),rr(1.1,4.1))
    for i in range(508):
        v=rr(.211,.29) if i%2 else rr(0,1)
        (x,y,z),c=top(rr(.004,.42),v)
        if abs(x)<547 and abs(y)<11200:continue
        scatter(m,(x,y,z-128),rr(1.7,4.4))
    for i in range(64):
        a=2*pi*i/64
        r=rr(13200,17700)
        m.oval((r*cos(a),r*sin(a),10176),(rr(914,2031),rr(765,1881),rr(671,1420)),pick([shale,dirt]),13,9)
        if i%7==0:
            x,y=r*cos(a),r*sin(a)
            strut(m,(x,y,10502),(x+498,y,13380),83,89,black)
            rod(m,(x-1164,y,12761),(x+2289,y,12861),38,black)
            rod(m,(x+498,y,13380),(x+2289,y,12861),12,black)
    m.save('SM_SlagBank')
rim()
if '--lip-only' not in sys.argv:bank()
if '--rim' not in sys.argv and '--lip-only' not in sys.argv:
    nest()
    chute()
