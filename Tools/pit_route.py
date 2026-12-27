"""All dimensions are centimetres, relative to the top of the support."""
import math
COUNT, STEP, RADIUS = 400, 9., 6283.
# Some runs gain height quickly before a drop. The next turn never intersects a jump.
def route():
    rings = [
        'Offcut RedFridge RallyTire Offcut RetroTV Storybook Pencils SodaBottles',
        'TinCan DinnerFork Offcut MorningMug Turner RollingPin FriedEgg JamJar',
        'WindupCar Storybook LuckyDie Pencils Offcut Domino AlarmClock RagBall',
        'Offcut IceRamp Offcut RallyTire Offcut SodaBottles RedFridge Domino',
        'RetroTV Offcut RallyTire SundaeSpoon Storybook Offcut TinCan AlarmClock']
    rises = [105,113,396,90,71,-103,-120,-76]+[81,99,57,-124,86,-73,38,-127]*4
    # Ladder height is quantised cumulatively so no rounding errors reach the rim.
    z=0
    points=[]
    for lap in range(10):
        objects=['SundaeSpoon' if lap==0 else 'Offcut','PopToaster' if lap<5 else 'SpringFrame',
                 'RedFridge','RallyTire','Offcut','Storybook','Offcut','IceRamp']
        for j in range(4):
            row = rings[(j+lap+1)%5].split()
            offset=(3*lap+j)%8
            objects+=row[offset:]+row[:offset]
        target=round((lap+1)*1028.3)
        delta=rises[:]
        if lap>=5: delta[2:6]=[488,46,23,-103]
        # Interleave dips with short uphill runs, ending above the last drop.
        delta[-4:]=[-122,-83,60,86]
        delta[-8:]=[-79,62,-96,69,-126,47,99,118]
        left=target-z-sum(delta)
        for k in range(32):
            delta[k+8]+=round(left*(k+1)/32)-round(left*k/32)
        for j,(name,h) in enumerate(zip(objects,delta)):
            i=lap*40+j+1
            if i==COUNT:name='Offcut'
            z+=h
            # Gradually switch lanes. The crowns of thin arcs sit over the gap below.
            shift=0 if j<8 or j>=38 else int((136+lap*22)*math.sin((j-7)*math.pi/5)*(-1 if lap%2 else 1))
            if j in (12,22,32):shift=0
            if i in [1,3,4,5,6,7]:shift=0
            points.append((i,name,z,RADIUS+shift))
        assert z==target
    assert len(points)==COUNT and max(p[2] for p in points)<=10283
    return points
