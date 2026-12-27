"""Cinder Works. Geometry is authored in UE centimetres, with local Y mirrored for FBX."""
from depth_town import *
from depth_plan import *
from math import pi,sin,cos
from mathutils import Matrix,Vector
rr=random.uniform
pick=random.choice
iron=rgb('38515B')
oil=rgb('202D37')
black=rgb('12191F')
wine=rgb('78332D')
brick=rgb('AE5436')
oxide=rgb('356F71')
zinc=rgb('728789')
clay=rgb('755343')
brass=rgb('E9A143')
orange=rgb('FFAB39',.012)
neon=rgb('72E2FF',.018)
beamlight=rgb('FFCB76',.026)
bone=rgb('CFB486')
paint=[brick,iron,oxide,oil,wine,zinc]

def rod(m,a,b,r,c,n=9):
    m.tube([a,b],[r,r],c,n)
def cable(m,a,b,d,r,c):
    a,b=Vector(a),Vector(b)
    p=[a.lerp(b,k/13)-Vector((0,0,d*4*k*(13-k)/169)) for k in range(14)]
    m.tube(p,[r]*14,c,6)
    return p
def angle(a,b):
    return (Vector(b)-Vector(a)).to_track_quat('X','Z').to_matrix()
def strut(m,a,b,w,h,c):
    a,b=Vector(a),Vector(b)
    m.box((a+b)*.5,((b-a).length,w,h),c,angle(a,b))
def hoop(m,x,y,z,r,wall,c,arc=(0,2*pi),n=28):
    pts=[(x,y+r*cos(a),z+r*sin(a)) for a in np.linspace(*arc,n)]
    m.tube(pts,[wall]*n,c,9)
def flange(m,x,y,z,r,c):
    for k in range(16):
        a=2*pi*k/16
        rod(m,(x-26,y+r*cos(a),z+r*sin(a)),(x+26,y+r*cos(a),z+r*sin(a)),10,c,6)
def winch(m,x,y,z,r):
    hoop(m,x,y,z,r,17,brick)
    for a in np.arange(6)*pi/3:rod(m,(x,y,z),(x,y+r*cos(a),z+r*sin(a)),8,iron)
    rod(m,(x-34,y,z),(x+22,y,z),27,brass)
def sconce(m,x,y,z,k=1,c=orange):
    m.tube([(x,y,z+v*k) for v in [-50,-35,27,48]],[16*k,27*k,27*k,14*k],c,12)
    for h in [-50,-30,33,49]:
        rod(m,(x,y,z+h*k),(x,y,z+h*k+7*k),30*k,oil,12)
    for a in range(5):
        b=a*2*pi/5
        rod(m,(x+27*k*sin(b),y+27*k*cos(b),z-35*k),(x+27*k*sin(b),y+27*k*cos(b),z+35*k),2.5*k,oil,5)
    m.tube([(x,y,z+v*k) for v in [36,48,71]],[52*k,52*k,13*k],brick,12)
def junk(m,x,y,z,n,k=1):
    for j in range(n):
        w=rr(26,190)*k
        h=rr(.22,.95)*w
        p=(x+rr(-168,168)*k,y+rr(-76,76)*k,z+rr(-.08,.21)*w)
        rot=Matrix.Rotation(rr(-.6,.6),3,'Y')@Matrix.Rotation(rr(-.9,.9),3,'Z')
        if j%3:m.box(p,(w*1.18,w*.58,h),pick(paint),rot)
        else:m.oval(p,(w*.64,w*.52,h),pick([clay,iron,black]),7,4,None,True)
def floor(m,fn,theme,seg):
    # Fitted plates, riveted corners, occasional missing fasteners and repairs.
    for j in range(6):
        u=j/6
        a,b,c,d=fn(u,-1,0),fn(u,1,0),fn(u+1/6,1,0),fn(u+1/6,-1,0)
        for t in range(3):
            s=t/3 if seg%2==0 else [0,.23,.68][t]
            e=(t+1)/3 if seg%2==0 else [.23,.68,1][t]
            color=tint(pick([iron,oil,iron,zinc]) if theme!='burrow' else clay,rr(.5,.85))
            corners=[a.lerp(b,s),a.lerp(b,e),d.lerp(c,e),d.lerp(c,s)]
            center=sum(corners,Vector())/4
            rim=[m.vert(tuple(v.lerp(center,.006)-Vector((0,0,.6))),color) for v in corners]
            m.face(rim,True)
            if (j+t)%2==0:
                for v in (corners[0],corners[2]):
                    p=v.lerp(center,.09)
                    rod(m,p,p+Vector((0,0,2)),5.6,brass if t==0 else zinc,6)
def district(m,row,base):
    i,x,y,w,xx,yy,ww,ang,mode=row
    def p(t,b,h,off=0):
        return Vector((x-base[0]+t*LENGTH,base[1]-y-(yy-y)*t-b*(w+(ww-w)*t)-off,h))
    # Inset doors, hanging chains and different silhouettes identify each district.
    foundry=mode in ('yard','tangle','street')
    underground=mode in ('pipe','burrow','drain')
    height=2100 if foundry else 1090 if underground else 1530
    col={'yard':wine,'tangle':oxide,'pipe':iron,'drain':oxide,'duct':wine,'burrow':clay,'shaft':black,'case':oil,'street':brick}[mode]
    m.box(p(.5,0,-42),(1653,2*max(w,ww)+abs(yy-y)+175,80),black)
    floor(m,p,mode,i)
    m.box(p(.5,0,height+64),(1655,2*max(w,ww)+abs(yy-y)+510,128),black)
    for side in (-1,1):
        for j in range(5):
            a,b=j/5,(j+1)/5
            strut(m,p(a,side,height*.48,105*side),p(b,side,height*.48,105*side),200,height*1.1,tint(col,rr(.64,1.12)))
            x1,y1,z1=p(a,side,0)
            m.box((x1,y1,436),(31,57,940),pick([iron,oil,brick]))
            for z in (46,448,877):
                m.box((x1,y1,z),(53,87,23),zinc)
            if j%2==0 and not underground:
                for l in range(6):
                    v=a+.05+l*.022
                    strut(m,p(v,side,620,side*-17),p(v+.012,side,620,side*-17),14,157,
                         (orange if i%2 else neon) if l==(j+i)%6 else black)
            if j%2: junk(m,*p(a,side*.97,35),8,.68)
        for k in range(3):
            h=132+k*68 if side==1 else 454+k*53
            rod(m,p(0,side,h,-side*34),p(1,side,h,-side*34),23 if k else 35,[brick,zinc,oil][k],10)
        if foundry:
            for j in range(3):
                a=j/3
                strut(m,p(a,side,944),p(a+1/3,side,1750),69,82,brick)
                strut(m,p(a,side,1750),p(a+1/3,side,944),71,84,iron)
                m.box(p(a,side,856),(181,414,49),oil)
                for k in range(3):
                    rod(m,p(a,side,865,-side*k*79),p(a,side,1079,-side*k*79),8,brass)
                m.box(p(a,side,1164),(83,296,56),wine)
        if underground:
            for j in range(5):
                a=pi*(.83+.032*j) if side>0 else pi*(.17-.032*j)
                strut(m,p(0,-.985*cos(a),289+792*sin(a)),p(1,-.985*cos(a),289+792*sin(a)),48,96,oil if j%2 else col)
        for n in range(6):
            t=rr(.01,.99)
            m.box(p(t,side*.89,2),(rr(20,87),rr(13,47),rr(5,26)),pick([oil,brick,oxide]),turn(rr(-1,1)))
        # Small luminous glass jars, unlike the glowing lamps over the exits.
        if i%3!=1:
            for t in (.25,.72):
                if side==(-1 if t<.5 else 1):sconce(m,*p(t,side*.83,206),.78,beamlight if t<.5 else neon)
    if underground:
        for j in range(3):
            t=j/3
            curve=[p(t,-.98*cos(a),226+774*sin(a)) for a in np.linspace(-.31,pi+.31,31)]
            m.tube(curve,[31]*31,brick if i%3==0 else zinc,10)
            for l in range(3,29,4):m.oval(curve[l],(39,39,36),oil,7,4,None,True)
            if mode=='burrow':
                for k in range(18):
                    m.oval(curve[random.randrange(31)],(rr(80,266),rr(56,123),rr(86,153)),tint(clay,rr(.4,1.5)),7,5,None,True)
    else:
        for t in (.06,.69):
            for h in [759,916]:
                strut(m,p(t,-1,h),p(t,1,h),64,31,brick)
            for k in range(8):
                a=-1+k*.25
                strut(m,p(t,a,759),p(t,a+.25,916),26,26,zinc)
            for k in [-1,1]:
                t1=t+.12
                a=p(t1,k*.83,526)
                b=p(t1,k*.83,1000)
                rod(m,a,b,68,oil,14)
                for z in [548,764,927]:
                    rod(m,p(t1,k*.83,z),p(t1,k*.83,z+23),84,brick,14)
            if i%2:winch(m,*p(t,-.79,344),110)
    for j in range(3):
        v=.12+.31*j
        points=cable(m,p(v,-1,911),p(v+.19,1,898),189+j*42,6,black)
        if (j+i)%2==0:
            pos=points[3+j*3]
            sconce(m,*pos,.77,beamlight if i%3 else neon)
    if i in (3,9,14,20,27,32):
        for s in (-1,1):
            a,b=p(.8,.81*s,41),p(.8,.81*s,946)
            rod(m,a,b,78,oxide,18)
            for k in range(5):rod(m,a+Vector((0,0,k*187)),a+Vector((0,0,k*187+26)),89,brick,18)
        cable(m,p(.8,-1,900),p(.8,1,900),310,12,oil)

def opening():
    # Wake-up shot. Sagging catwalks and the mouth of a storm drain in a heap of scrap.
    m=Mesh()
    m.box((325,0,-55),(3400,3000,106),oil)
    for j in range(16):
        x=-1178+j*194
        for side in (-1,1):
            m.box((x,side*441,-14),(193,880,26),tint(iron,rr(.53,.91)))
            for y in [183,659]:
                if j%3==0:rod(m,(x-80,y*side,0),(x-80,y*side,2),5,zinc,6)
    for side in (-1,1):
        m.box((268,side*1130,1667),(3800,240,3600),black)
        for j in range(9):
            x=-963+314*j
            for k in range(3):
                junk(m,x,side*(696+k*109),55+132*k,12,1.15)
            for z in [162,379,872,1200,1746]:
                if j%2:
                    m.box((x,side*840,z),(127,153,708),iron)
                    strut(m,(x,side*840,z-143),(x+602,side*840,z+192),44,93,wine)
            rod(m,(x,side*876,0),(x,side*876,2112),37,oil)
        for k in range(5):
            rod(m,(-1310,side*738,810+k*129),(1805,side*738,810+k*129),44,brick if k==1 else iron,15)
        for z in (885,1474):
            m.box((346,side*731,z),(3900,366,34),brick)
            for j in range(17):
                x=j*190-1100
                rod(m,(x,side*602,z),(x,side*602,z+202),8,zinc)
            for k in range(3):rod(m,(-1150,side*602,z+82+k*58),(1902,side*602,z+82+k*58),8,zinc)
        for j in range(6):
            x=1830+j*39
            hoop(m,x,0,120,572-j*9,42,oxide if j%2 else oil,(-.29,pi+.29))
        for j in range(9):
            junk(m,1314+rr(-98,198),side*(744+j*56),113+j*95,17,1.86)
        for j in range(9):
            rod(m,(1332,side*(555+j*112),120),(1332,side*(555+j*112),1421),103,pick(paint))
        for k in range(5):
            rod(m,(1460,side*557,297+k*126),(1120,side*660,297+k*126),59,brick,16)
        sconce(m,1170,side*486,204,1.24,orange)
        winch(m,1110,side*565,405,131)
        sconce(m,223,side*591,611,.85,neon)
    m.box((1490,0,1440),(233,3100,1440),oil)
    m.box((-1210,0,1459),(82,3400,3250),iron)
    for j in range(7):
        x=1210+j*94
        hoop(m,x,0,98,497,68,brick if j==0 else oil,(-.34,pi+.34))
    hoop(m,1155,0,98,499,29,brass,(-.21,pi+.21))
    flange(m,1125,0,98,506,zinc)
    for j in range(18):
        z=853+125*(j//6)
        x=1086+rr(-61,71)
        junk(m,x,(j%6-2.5)*264,z,11,1.55)
    for i in range(12):
        x=rr(-876,1540)
        line=cable(m,(x,-972,1400),(x+rr(-490,401),986,1270),rr(228,623),rr(5,14),black)
        if i%4==1:sconce(m,*line[7],1.32)
    for j in range(341):
        x=rr(-781,1760); y=rr(-679,679); l=rr(8,59)
        if abs(y)<162:continue
        m.box((x,y,1),(l,l*rr(.12,.77),rr(2,17)),pick([zinc,brick,black,iron,clay]),turn(rr(-2,2)))
    m.save('SM_CinderNest')
    # Rim deck runs along local X. A rebar lattice and a single bent rail give the leap scale.
    m=Mesh()
    for j in range(36):
        x=-99-j*203
        for side in (-1,1):
            m.box((x,side*420,-39),(201,840,78),tint(clay if j%3 else iron,rr(.52,1.)))
            for y in (346,679):rod(m,(x+81,side*y,0),(x+81,side*y,3),9,oil,6)
            if j%2:
                m.box((x,side*805,30),(120,72,555),iron)
                m.box((x,side*805,308),(134,83,24),wine)
            if j%5==3:
                for z in (132,585,1094):
                    m.box((x,side*1376,z),(733,370,537),pick([oil,iron,wine]))
                    rod(m,(x,side*1270,z),(x,side*1270,z+853),97,oil,13)
                    for k in range(4):m.box((x+82*k,side*1170,z+176),(40,12,67),orange if k%2 else black)
                rod(m,(x,side*771,0),(x,side*771,753),18,iron,14)
                strut(m,(x,side*771,752),(x,side*572,658),24,26,iron)
                sconce(m,x,side*572,597,1.22)
            if j%3: junk(m,x,side*944,198,6,1.8)
        if j%5==0:
            for k in range(2):cable(m,(x,747,1155+k*230),(x-693,-984,1121),316,9,black)
    for side in (-1,1):
        for h in (93,244):
            rod(m,(-7230,side*818,h),(-233,side*818,h),17,wine,10)
        m.box((-3008,side*300,-139),(6412,76,182),iron)
        for j in range(9):
            x=-952*j
            m.box((x,side*1702,2006),(201,206,5552),oil)
            rod(m,(x,side*1704,0),(x,side*1704,6124),74,wine)
            strut(m,(x,side*1702,285),(x-999,side*1702,2365),76,165,iron)
        for j in range(18):
            rod(m,(-113,side*(33+j*39),-53),(rr(5,236),side*(22+j*39),rr(-234,-30)),8,brick)
    m.save('SM_CinderRim')
    # A separate chute allows tracking shots without passing through the play route.
    m=Mesh()
    for j in range(18):
        h=j*423
        for i in range(20):
            a=i*pi/10
            r=rr(1031,1214)
            m.box((r*cos(a),r*sin(a),h),(344,450,607),pick([iron,black,black,oil,wine]),turn(a))
            if i%5==1:
                rod(m,(871*cos(a),871*sin(a),h-215),(871*cos(a),871*sin(a),h+226),44,oxide,12)
                if (i+j)%3==0:sconce(m,808*cos(a),808*sin(a),h,1.4,neon if i%2 else orange)
            if (j*7+i)%5==0:
                m.box((873*cos(a),873*sin(a),h-136),(364,68,61),brick,turn(a))
        q=[(827*cos(a),827*sin(a),h-177) for a in np.linspace(0,pi*2,47)]
        m.tube(q,[23]*len(q),brick if j%2 else iron,10)
        if j%3==0:cable(m,(-798,517,h),(-680,-572,h-391),311,16,black)
    m.save('SM_CinderDrop')
