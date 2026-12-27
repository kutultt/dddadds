"""Shared survey for the Unreal collision hulls and Blender scenery, in centimetres."""
import math,random
from math import atan2,degrees,hypot,cos,sin
BASE, LENGTH = 35000,1650
COUNTS={1:33,3:87}
CROSS={0:1,11:2,23:3}
# 1 staggered steps, 2 haul trolley, 3 collapsing grates. Negative = harder layout.
RUNS={1:{1:1,9:2,18:3,24:-1},
      3:{9:2,14:3,20:1,30:-3,39:-2,44:-1,50:-3,60:-2,64:-1,74:-2,84:-3}}
LOCKS={1:{4:1,22:2},3:{6:3,18:2,34:1,55:-3,69:-2,80:-1}}
VALVES={1:(5,17,29),3:(6,18,34,55,69,80)}
NAMES={1:'Seam',3:'Blackwater'}
def plan(ch):
    if ch==1:
        # Low basin, boiler hall, breaker yard, cold store, tram bridge, generator.
        bends=[0,0,0,870,1850,1850,1850,1850,940,-260,-260,-260,-260,-260,-1460,-2430,
               -1500,-1500,-1500,-1500,-400,730,1650,1650,1650,1650,460,-740,-1440,-1440,-1440,-1440,-560,0]
        widths=[650,650,410,620,930,650,650,780,1170,850,410,650,650,815,510,990,766,
                650,650,960,570,510,860,650,650,890,1170,560,410,650,650,720,1040,620]
        assert len(bends)==len(widths)==COUNTS[1]+1
        return [(BASE+j*LENGTH,y,widths[j]) for j,y in enumerate(bends)]
    rng=random.Random(593+ch)
    h=(ch-1)*45000
    floor=[]
    for j in range(COUNTS[ch]+1):
        mode=area(ch,min(j,COUNTS[ch]-1))
        width={'duct':462,'case':1140,'pipe':537,'burrow':650,'yard':1690,
            'street':1040,'market':2100,'span':550,'drain':620,'shaft':420,'tangle':1125}[mode]
        if j and j%5 in (2,3):
            side=(-1 if j//5%2 else 1)
            h+=side*rng.randint(666,1210)
        elif j%5==4:
            h+=rng.randint(-480,480)
        floor.append((BASE+j*LENGTH,h,width))
    return floor
def area(ch,i):
    if ch==1:
        return ('drain drain pipe pipe shaft case case yard yard yard duct case case '
                'burrow burrow burrow shaft duct duct tangle tangle tangle shaft yard yard yard '
                'yard pipe pipe case case street street').split()[i]
    ribbon={1:['pipe','case','burrow','duct','case','yard','pipe','tangle','burrow','duct'],
        3:['tangle','shaft','case','drain','yard','duct','tangle','burrow','shaft','pipe','drain','case','shaft','yard','drain']}[ch]
    return ribbon[min(len(ribbon)-1,i//6)]
def segments(ch):
    ps=plan(ch)
    for i,((x,y,w),(xx,yy,ww)) in enumerate(zip(ps,ps[1:])):
        yield i,x,y,w,xx,yy,ww,degrees(atan2(yy-y,LENGTH)),area(ch,i)
def centre(ch,i,u=.5):
    row=plan(ch)
    a,b=row[i],row[i+1]
    return tuple(a[j]+(b[j]-a[j])*u for j in range(3))
def track(ch,i):
    # Obstructions split the broadest halls, leaving two open lanes.
    x,y,w=centre(ch,i)
    if ch==1:return {8:502,15:-482,19:343,26:-452}.get(i,0)
    if area(ch,i) in ('case','yard','tangle','market') and i%6 in (1,4) and i not in VALVES[ch]:
        return int(w*.46)*(1 if i%2 else -1)
    return 0
def checks():
    for ch in COUNTS:
        total=0
        for i,x,y,w,xx,yy,ww,yaw,mode in segments(ch):
            assert min(w,ww)>300 and abs(yaw)<40
            for d in (-1,1):total+=hypot((xx-x)*.5,(yy-y)*.5+d*track(ch,i))
        print(NAMES[ch],round(total/100),'m',round(total/252),'s on foot')
def survey():
    # Optional local navigation test, generated independently of the saved map.
    from pathlib import Path
    out=Path(__file__).resolve().parent.parent/'Saved'/'walk.txt'
    with out.open('w') as fp:
        for ch in COUNTS:
            for i,x,y,w,xx,yy,ww,yaw,mode in segments(ch):
                if i: print(ch,round(x),round(y),0,file=fp)
                px,py,_=centre(ch,i)
                if track(ch,i):
                    for f in (.24,.5,.76):
                        a,b,_=centre(ch,i,f)
                        print(ch,round(a),round(b+track(ch,i)),0,file=fp)
                elif i in VALVES[ch]:
                    print(ch,round(px-145),round(py),1,file=fp)
                else:print(ch,round(px),round(py),0,file=fp)
            print(ch,round(xx-375),round(yy+(325 if ch==3 else 0)),1,file=fp)
if __name__=='__main__':
    checks()
    survey()
