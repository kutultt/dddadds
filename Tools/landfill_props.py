"""Loose refuse. Local centimetres, baked to the same mesh as its surroundings."""
from meshlib import *
import random


def scatter(m, center, k=1., kind=None):
    """Place one worn object, with its lowest vertex at the supplied ground Z."""
    rr, pick = random.uniform, random.choice
    if kind is None:
        kind = pick((0, 0, 1, 2, 2, 2, 2, 3, 4, 5, 6, 7, 7))
    first = len(m.v)
    tin, rust = rgb('9C9C8E', .56), rgb('87452B', .83)
    lead, shadow = rgb('4A4B47'), rgb('221F1D', .89)
    paper, dirt = rgb('D6C8A5', .81), rgb('78604A', .85)
    label = rgb(pick(('B53B23', 'D78926', '2C7778', '316489', 'B74439')), .61)
    pitch, roll = rr(-.13, .13), rr(-.14, .14)
    phase = rr(-pi, pi)

    def ring(n, r, z, color, squash=1., shift=0., wrinkle=0., torn=0.):
        verts = []
        for i in range(n):
            a = phase + i*2*pi/n
            v = r * (1 + wrinkle*(.64*sin(5*a+z*.12) + .36*cos(3*a-z*.03)))
            h = z + torn*rr(-1., 1.)
            verts.append(m.vert((v*cos(a)+shift, v*sin(a)*squash, h),
                                tint(color, rr(.72, 1.07))))
        return verts

    if kind == 0:
        # A buckled waist and worn, off-axis sleeve below a short threaded neck.
        pet = rgb(pick(('72948A','7D9698','526C5B','A8AEA7')), .52)
        pitch = pi/2 + rr(-.1, .1)
        crease = rr(.34, .65)
        rings = []
        for z,r,c,b,t in [
                (0,14,lead,.8,0), (3,18,pet,.89,0), (9,18,pet,.92,0),
                (14,16,lead,.86,1), (22,18,pet,.88,1), (30,14,pet,crease,4),
                (36,18,paper,.83,3), (38,18,label,.83,3), (53,18,label,.88,1),
                (55,18,paper,.88,1), (59,17,pet,.88,1), (66,17,pet,.89,0),
                (76,8,pet,.94,-1), (80,6,tin,1,-1), (81,7,label,1,-1),
                (87,7,label,1,-1)]:
            rings.append(ring(10,r,z,c,b,t,.08 if z<65 else .016))
        m.bands(rings, True)
    elif kind in (1,6):
        # Rolled steel rims. The open can folds back into a dark inner wall.
        pitch += pick((0.,pi/2,pi/2))
        n = 12
        rings = [ring(n,24,0,lead),ring(n,27,1,tin),ring(n,27,3,tin),ring(n,25,5,rust)]
        if kind == 1:
            for z in (9,20,31,42,53):
                rings.extend((ring(n,25,z,tin,.91,0,.05),ring(n,26,z+3,lead,.91,0,.04)))
            lip = ring(n,26,62,tin,.89,0,.11,4)
            folded = []
            for i in lip:
                x,y,z = m.v[i]
                folded.append(m.vert((x*.93,y*.93,z-.6),rust))
            rings.extend((lip,folded,ring(n,23,49,lead,.87),ring(n,22,6,shadow,.9)))
        else:
            rings.extend(ring(n,r,z,c,.92,0,.04) for z,r,c in [
                (7,25,paper),(9,25,label),(19,25,label),(21,25,paper),(30,25,paper),
                (32,25,label),(52,25,label),(54,25,paper),(57,25,lead),(58,26,tin),
                (61,26,tin),(61,22,lead),(60,18,tin)])
            m.oval((9,0,61),(9,6,1.2),shadow,7,2)
            m.oval((-4,0,62),(8,4,1.4),tin,7,2)
        m.bands(rings, True)
    elif kind == 2:
        # Lobes, compressed seams, a pinched throat and a fan of twisted film.
        film = rgb(pick(('262A30','37393B','242722','34383E','ACA99B','8B908B')), .58)
        lean, flat = rr(-15,15),rr(.68,.94)
        shapes = ((30,0,.48,.07),(47,8,.72,.09),(55,30,1,.16),(49,51,.86,.17),
                  (40,67,1.15,.19),(17,84,.84,.29),(6,90,.62,.11),
                  (7,94,1.18,.12),(18,108,.85,.4))
        rings = []
        for r,z,l,w in shapes:
            row = []
            for j in range(14):
                a = phase+j*2*pi/14
                q = cos(7*(a-phase))*.6 + .4*sin(a*3+z*.057)
                d = r*(1+w*q)
                row.append(m.vert((d*cos(a)+lean*z/100, flat*d*sin(a),z+rr(-1,1)*min(6,z*.06)),
                                  tint(film,l*(1+.44*q))))
            rings.append(row)
        m.bands(rings,True)
        m.tube([(lean*.9,0,89),(lean*.94,0,94)],[8,8],dirt,7)
        m.tube([(lean*.9,0,92),(lean+10,5,91),(lean+18,4,81)],[3,2,1],paper,4)
    elif kind == 3:
        # Torn corrugated carton. Each flap has an uneven open end, a skin
        # on either side and a distinct exposed edge.
        board = rgb(pick(('9E7547','98714C','B18650','826345')), .88)
        m.box((0,0,1),(108,78,2),dirt)
        corners = [(-54,-39,0),(54,-39,0),(54,39,0),(-54,39,0)]
        for i,a in enumerate(corners):
            origin = Vector(a)
            edge = Vector(corners[(i+1)%4])-origin
            n = Vector((edge.y,-edge.x,0)).normalized()
            spread = rr(-.5,1.4)
            rings = []
            for t in (0,.34,.47,.56,.7,1.):
                v = origin+edge*t
                b = v+Vector((3,-2,62.))
                flap = rr(6,13) if t==.47 else rr(20,32)
                top = b+n*flap*sin(spread)+Vector((0,0,flap*cos(spread)))
                row = []
                for p,c in ((v,dirt),(b,board),(top,paper),(top-n*1.2,dirt),(b-n*1.2,dirt),(v-n*1.2,shadow)):
                    row.append(m.vert(tuple(p),tint(c,rr(.78,1.05))))
                rings.append(row)
            m.bands(rings,True)
        m.box((1,-40,26),(17,2,48),dirt,Matrix.Rotation(-.05,3,'Y'))
        m.box((27,-40,39),(26,2,16),paper)
    elif kind == 4:
        # A snapped electronics chassis with a cooling grille, PCB and loose leads.
        shell = rgb(pick(('5E625D','51555B','716D64')), .64)
        m.box((0,0,14),(91,65,28),shell)
        m.box((0,0,29),(86,59,3),shadow)
        m.box((-14,0,31),(49,54,3),rgb('35594B'))
        m.box((-21,4,34),(19,23,5),shadow)
        for j in range(4):
            m.box((-9+j*4,-10,34),(2,32,2),tin)
        for j in range(6):
            m.box((12+j*5,2,36),(2,39,13),tint(tin,.68))
        for j in range(5):
            m.box((-29+10*j,-33,14),(4,2,18),shadow)
        for j,c in enumerate((label,shadow,rust)):
            tip = Vector((rr(59,77),-29+23*j,rr(1,15)))
            m.tube([(30,0,17),(53,10*j-19,24),(61,-21+18*j,30),tip,tip+Vector((4,1,-1))],
                   [2,2,2,1.8,1],[c,c,c,c,tin],5)
    elif kind == 5:
        # An actual hollow tire. A return loop forms the sidewall and inner bead.
        pitch += pick((0.,0.,pi/2))
        rubber = rgb('2B2D2E',.84)
        profile = ((38,3,lead),(48,0,rubber),(64,4,lead),(69,10,rubber),(69,34,shadow),
                   (62,42,lead),(49,44,rubber),(38,40,lead),(36,34,shadow),(36,9,shadow))
        rings = [ring(14,r,z,c,.96) for r,z,c in profile]
        m.bands(rings+[rings[0]], False, False)
        for i in range(14):
            a = phase+(i+.5)*pi/7
            rot = Matrix.Rotation(a,3,'Z') @ Matrix.Rotation((1 if i%2 else -1)*.33,3,'X')
            m.box((68*cos(a),65*sin(a),22),(5,10,27),rubber,rot)
    elif kind == 7:
        # A crushed shopping bag with soft creases and two collapsed handles.
        plastic = rgb(pick(('CBC6B3','A6AEAA','A39A87','738886','C9B699')), .55)
        rings = []
        for z,r,c,dx in ((1,23,dirt,0),(6,38,plastic,0),(20,40,plastic,4),
                         (29,31,label,-4),(34,28,plastic,-7),(43,18,plastic,-5)):
            rings.append(ring(13,r,z,c,.65,dx,.29,min(z*.27,7)))
        m.bands(rings,True)
        for s in (-1,1):
            m.tube([(-17,s*5,41),(-24,s*11,56),(-21,s*14,67),(3,s*17,62),(12,s*6,41)],
                   [4,3,2.6,3,4],plastic,4,True)
    else:
        raise ValueError(kind)

    # Place after rotation so a toppled container never floats on its old pivot.
    rotation = Matrix.Rotation(rr(-pi,pi),3,'Z') @ Matrix.Rotation(pitch,3,'Y') @ Matrix.Rotation(roll,3,'X')
    points = [rotation @ Vector(p) for p in m.v[first:]]
    lo, hi = [Vector([fn(p[j] for p in points) for j in range(3)]) for fn in (min,max)]
    anchor = Vector(((lo.x+hi.x)*.5,(lo.y+hi.y)*.5,lo.z))
    m.v[first:] = [tuple(Vector(center)+k*(p-anchor)) for p in points]
