"""Original scenery for the open-air ascent. Blender background script."""
import sys, os, random
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from meshlib import *
random.seed(193)
rr=random.uniform
pick=random.choice
wood=rgb('A65731'); edge=rgb('6E3422'); timber=rgb('EAAB62')
cream=rgb('FFF2CA'); gold=rgb('FFC035',.44); iron=rgb('324454',.37)
red=rgb('EB4938'); teal=rgb('10B5B0'); navy=rgb('195D84')
grass=rgb('98CB48'); leaf=rgb('55973B'); stem=rgb('3C853B')
def post(m,x,y,z,h,r,c,n=10):
    m.tube([(x,y,z),(x,y,z+h)],[r,r],c,n,True)
def bevel(m,p,d,b,c):
    x,y,z=p
    a,v,h=[t*.5 for t in d]
    rings=[]
    for dz,df,col in [(-h,b,tint(c,.69)),(-h+b,0,tint(c,.84)),(h-b,0,c),(h,b,tint(c,1.1))]:
        w=a-df; l=v-df; k=b-.55*df
        rings.append([m.vert((x+u,y+t,z+dz),col) for u,t in [(w,l-k),(w-k,l),(-w+k,l),(-w,l-k),(-w,-l+k),(-w+k,-l),(w-k,-l),(w,-l+k)]])
    m.bands(rings,True)
def flower(m,x,y,z,k):
    h=rr(15,35)*k
    post(m,x,y,z,h,k,stem,5)
    c=pick([cream,cream,rgb('FF6858'),gold])
    for j in range(5):
        a=2*pi*j/5
        m.oval((x+4*k*cos(a),y+4*k*sin(a),z+h),(3.9*k,3.9*k,2.7*k),c,5,3)
    m.oval((x,y,z+h+1),(3*k,3*k,3.4*k),gold,6,4)
def tufts(m,x,y,z,k):
    for j in range(5):
        a=rr(0,2*pi); h=rr(8,26)*k
        u=cos(a); v=sin(a)
        p=(x-u*4*k,y-v*4*k,z-2)
        q=(x+u*4*k,y+v*4*k,z-2)
        top=(x-v*h*.44,y+u*h*.44,z+h)
        ring=[m.vert(t,leaf) for t in [p,q,(x+v*k,y-u*k,z)]]
        i=m.vert(top,pick([grass,rgb("BBDC53"),rgb("DADF60")]))
        for j in range(3): m.face((ring[j-1],ring[j],i),True)
def route():
    # Every piece has a flat riding surface at Z=0 and a 1000 by 700 cm footprint.
    for kind in ['Raft','Lawn','Box','Reel','Bridge']:
        m=Mesh()
        if kind=='Lawn':
            for i,(z,w,b,c) in enumerate([(-212,710,42,rgb('76504B')),(-148,891,37,rgb('94563B')),(-82,967,28,rgb('C17A46')),(-39,992,20,leaf),(-19,1000,14,grass)]):
                bevel(m,(0,0,z),(w,w*.70,88 if i<3 else 38),b,c)
            for s in [-1,1]:
                for j in range(95):
                    x=rr(-474,474); y=s*rr(252,333)
                    tufts(m,x,y,0,rr(.7,1.7))
                    if j%4==0: flower(m,x,y,0,rr(.8,1.6))
                for x in [-401,401,-265,265]:
                    m.oval((x,s*305,9),(30,29,18),rgb('8E9681'),9,5,sharp=True)
            for j in range(11):
                x=rr(-430,430)
                m.oval((x,rr(-203,203),-.9),(rr(15,44),rr(12,23),1.5),rgb('ADD655'),8,4)
        else:
            if kind=='Reel':
                for z,h,r,c in [(-306,38,337,timber),(-268,236,255,red),(-41,32,337,wood)]:
                    post(m,0,0,z,h,r,c,48)
                for i in range(14): post(m,0,0,-267+16*i,13,258,tint(teal,rr(.8,1.)),40)
            if kind=='Box':
                bevel(m,(0,0,-163),(975,675,294),18,wood)
                for s in [-1,1]:
                    m.box((s*487,0,-164),(19,642,48),timber,Matrix.Rotation(.36,3,'X'))
                    m.box((s*487,0,-164),(19,642,48),timber,Matrix.Rotation(-.36,3,'X'))
                    for t in [-1,1]:
                        bevel(m,(s*469,t*320,-155),(56,52,298),8,timber)
                        m.box((s*461,0,-284),(70,663,46),timber)
            count=12 if kind!='Bridge' else 16
            for j in range(count):
                x=(j+.5)*1000/count-500
                w=1000/count-2.7
                c=pick([rgb('E9A563'),rgb('E7AC69'),rgb('F1BC78'),rgb('EBA960')])
                if kind=='Bridge': c=mix(c,wood,.28)
                bevel(m,(x,0,-12),(w,698,24),4,c)
                for s in [-1,1]:
                    post(m,x,298*s,-2,3,5.3,iron,8)
                    for t in range(2):
                        off=x+rr(-.34,.34)*w
                        y=rr(45,244)*s
                        m.oval((off,y,-.35),(rr(1,2.5),rr(20,85),.81),tint(c,.85),7,3)
            for s in [-1,1]:
                bevel(m,(0,s*277,-42),(994,72,42),8,edge)
                bevel(m,(0,s*333,-24),(1000,32,50),7,teal if kind in ('Raft','Bridge') else red)
                for x in [-461,461]:
                    bevel(m,(x,0,-60),(59,683,31),5,wood)
                    if kind in ('Raft','Bridge'):
                        post(m,x,s*320,-91,150,17,wood)
                        for z in (4,14,24): post(m,x,s*320,z,8,20,cream)
                if kind=='Bridge':
                    m.curve([(-461,s*320,44),(-243,s*320,25),(0,s*320,19),(243,s*320,25),(461,s*320,44)],[6]*5,cream,9)
        m.save('SM_'+kind)
    m=Mesh()
    for x in [-38,19]:
        for s in [-1,1]:
            m.box((x,s*31,0),(23,78,2.2),cream,Matrix.Rotation(.56*s,3,'Z'))
    m.save('SM_Launch')
    m=Mesh()
    loops=[]
    for radius,x,col in [(52,-3,wood),(53,-6,gold),(61,-6,gold),(64,-3,timber),
                         (64,3,wood),(61,6,gold),(53,6,gold),(52,3,wood)]:
        loops.append([m.vert((x,radius*cos(a),radius*sin(a)),col) for a in np.arange(48)*pi/24])
    m.bands(loops+[loops[0]],cap=False)
    for i in range(8):
        a=i*pi/4
        m.oval((0,57*cos(a),57*sin(a)),(8,3.5,3.5),cream,10,6)
    m.save('SM_PrizeRing')
    for finish in (False,True):
        m=Mesh()
        for s in [-1,1]:
            post(m,0,s*380,0,38,37,iron)
            post(m,0,s*380,26,472,10,wood)
            for j in range(9): post(m,0,s*380,40+j*48,24,11,cream)
            m.oval((0,s*380,501),(21,21,21),gold,18,10)
            if not finish:
                for j in range(2):
                    z=356+j*67
                    m.box((0,s*440,z),(9,121,61),[teal,gold][j])
        def h(t): return 475-49*(1-t*t)
        m.curve([(0,380*t,h(t)) for t in [-1,-.5,0,.5,1]],[3.7]*5,edge)
        for i in range(16):
            t=(i-7.5)/8
            y=380*t
            if finish:
                for j in range(3): m.box((0,y,450-47.5*j),(9,47.5,47.5),cream if (i+j)%2 else iron)
            else:
                c=[teal,cream,red,gold][i%4]
                ring=[m.vert((x,yy,z),c) for x,yy,z in [(0,y-20,h(t)),(0,y+20,h(t)),(0,y,h(t)-63),(4,y,h(t)-11)]]
                for j in range(3): m.face((ring[j],ring[(j+1)%3],ring[3]),True)
                m.face(ring[:3],True)
        m.save('SM_Finish' if finish else 'SM_Festival')

def balloon(name,c1,c2):
    m=Mesh()
    rings=[]
    for r,z in [(52,0),(50,35),(82,91),(151,194),(211,313),(234,411),(231,471),(217,529),(182,586),(141,621),(83,646),(14,660)]:
        ring=[]
        for j in range(96):
            a=2*pi*j/96
            rr0=r*(1-.039*cos(a*16))
            ring.append(m.vert((rr0*cos(a),rr0*sin(a),z),gold if z<38 or z>640 else (c1 if j%12<6 else c2)))
        rings.append(ring)
    m.bands(rings)
    for i in range(4):
        a=i*pi/2+pi*.25
        m.tube([(53*cos(a),53*sin(a),-125),(65*cos(a),65*sin(a),63)],[3,3],edge,6)
    bevel(m,(0,0,-153),(99,99,74),8,wood)
    bevel(m,(0,0,-122),(107,107,14),4,timber)
    m.save('SM_'+name)
def mill():
    m=Mesh()
    m.tube([(0,0,0),(0,0,56),(0,0,590)],[237,222,154],[wood,cream,cream],12,True)
    m.tube([(0,0,570),(0,0,600),(0,0,780)],[210,211,12],[edge,red,red],12,True)
    for i in range(8):
        a=i*pi/4
        m.box((192*cos(a),192*sin(a),273),(28,48,81),navy,Matrix.Rotation(a,3,'Z'))
    post(m,0,0,164,24,258,wood,16)
    post(m,0,0,224,11,256,edge,16)
    for i in range(16):
        a=i*pi/8
        post(m,251*cos(a),251*sin(a),163,71,7,wood)
    for i in range(4):
        a=i*pi/2+.58
        r=Matrix.Rotation(a,3,'X')
        for p,d,c in [((0,230,0),(24,472,18),wood),((0,292,49),(12,314,94),rgb('FFF7DA')),((0,430,49),(15,32,97),red)]:
            m.box(Vector((259,0,542))+r@Vector(p),d,c,r)
    m.tube([(0,0,542),(284,0,542)],[33,33],edge)
    m.oval((288,0,542),(29,48,48),gold)
    m.save('SM_Windmill')
def terrain():
    m=Mesh()
    def river(x): return 2250*sin(x*.00051+1.44)+980*sin(x*.00019)+530
    def surface(x,y):
        d=abs(y-river(x))
        hill=280+230*sin(x*.0007+y*.00045)+94*sin(y*.0011)+55*cos(x*.0016-y*.0014)
        return -930+min(1,max(0,(d-320)/1400))*max(152,hill)+min(1,(d-465)/165)*160+max(0,abs(y)-4400)*(.12+.053*sin(x*.00076+y*.00072))
    def color(x,y,z):
        d=abs(y-river(x))
        if d<665: return rgb('F1D38E')
        return mix(rgb('599F46'),rgb('C2D957'),.55+.18*sin(x*.0011+y*.0014)+.14*cos(x*.0023)+.13*sin(y*.0025-x*.0004))
    grid=[]
    for x in range(-14000,44501,225):
        row=[]
        for y in range(-19800,19801,225):
            z=surface(x,y)
            row.append(m.vert((x,y,z),color(x,y,z)))
        grid.append(row)
    for a,b in zip(grid,grid[1:]):
        for j in range(len(a)-1):
            m.face((a[j],b[j],b[j+1],a[j+1]))
    m.box((15000,0,-949),(58000,7800,36),rgb('40BFD2',.23))
    for i in range(410):
        x=rr(-6000,36000); y=river(x)+rr(-300,300)
        m.oval((x,y,-931),(rr(25,118),rr(4,12),1.8),rgb("92F3F1"),7,3)
    m.save("SM_Valley")
    m=Mesh()
    greens=[rgb(a) for a in ('227051','237956','2A8168','679E3F','85AF39')]
    for i in range(80):
        x0=rr(-6800,37000); y0=rr(-11600,11600)
        for j in range(16):
            x=x0+rr(-810,810); y=y0+rr(-790,790)
            if abs(y-river(x))<730 or abs(y)<750: continue
            z=surface(x,y)-50
            h=rr(200,620); c=pick(greens)
            post(m,x,y,z,h*.7,h*.046,edge,6)
            if j%3:
                for k in range(3):
                    v=z+h*(.24+.19*k)
                    m.tube([(x,y,v),(x,y,v+h*(.44-.03*k))],[h*(.25-.042*k),4],[tint(c,.68+.13*k),tint(c,1.15)],7,True)
            else:
                m.oval((x,y,z+h*.69),(h*.35,h*.33,h*.36),tint(c,1.21),8,5,sharp=True)
    m.save('SM_Woods')
    m=Mesh()
    for j in range(45):
        a=j*2*pi/45
        dx=rr(34500,42100); dy=rr(24100,31600)
        x=15000+dx*cos(a); y=dy*sin(a)
        h=rr(2800,7150)
        rings=[]
        col=pick([rgb('7296A9'),rgb('7098A2'),rgb('56879B')])
        for k,(r,t) in enumerate([(10800,-.3),(6600,.28),(3700,.56),(2300,.74),(930,.93),(260,1)]):
            ring=[]
            for i in range(12):
                th=2*pi*i/12
                rad=r*rr(.82,1.2)
                c=col if k==2 else (rgb('CFE5F2') if k==3 else (rgb('FFFAEB') if k>3 else rgb('428E78')))
                ring.append(m.vert((x+rad*cos(th)+h*.15*t,y+rad*sin(th),h*(t+rr(-.066,.066))),tint(c,rr(.82,1.04))))
            rings.append(ring)
        m.bands(rings,True)
    m.save('SM_Peaks')
    m=Mesh()
    for j in range(42):
        x=rr(-13000,46000); y=rr(-18000,18000); z=rr(4800,9800)
        for k in range(7):
            w=rr(430,1540)
            m.oval((x+rr(-1840,1840),y+rr(-1100,1100),z+rr(-330,330)),(w*1.5,w,w*.65),rgb('FFF9EE'),13,8)
    m.save('SM_Clouds')
if __name__ == '__main__':
    route()
    balloon("Cranberry",red,cream)
    balloon("Lagoon",teal,gold)
    mill()
    terrain()

