"""Collision and interaction layer, referenced from build_pit.py."""
import unreal as u
from depth_plan import *
V=u.Vector

def install(spawn,prop,prepare,blockout,circle):
    sequence=0
    cube=u.load_asset('/Engine/BasicShapes/Cube')
    def node(ch,kind,loc,k=0,r=190,angle=0):
        nonlocal sequence
        sequence+=1
        a=spawn(u.DepthNode,'Depth %d | %s %03d'%(ch,kind,sequence),loc,angle)
        for key,val in [('kind',u.Name(kind)),('chapter',ch),('circuit',k),('reach',r)]:
            a.set_editor_property(key,val)
        return a.get_editor_property('model')
    def wall(label,p,size,angle=0):
        a=prop('Cube',label,p,tuple(d/100 for d in size),angle)
        if blockout:
            a.set_actor_hidden_in_game(False)
            a.static_mesh_component.set_visibility(True)
        return a
    # One continuous walk from the nest into the drain, without the old trail mesh.
    node(1,'Start',(33150,0,70))
    prop('SlagNest','Outfall | basin',(33150,0,0))
    prop('SlagRim','Outfall | rim',(-24520,-9970,10433),yaw=90)
    prop('PipeBridge','Fallen spar',(-24520,-13292,10486),(.97,.27,.22),0)
    prop('SlagDrop','Outfall | shaft',(21100,-33000,630))
    wall('Basin end',(32210,0,399),(100,1900,900))
    for sign in (-1,1):
        wall('Basin sides',(34065,sign*674,440),(3660,164,935))
        wall('Culvert cheeks',(34632,sign*545,405),(845,210,899))
    # Small reactive groups, memory pieces, and a sparse set of scent targets.
    for pos,kind in [((33440,-5,0),1),((33981,28,0),0),((34837,-116,0),2)]:
        node(1,'Life',pos,kind)
    node(1,'Memory',(33636,453,2),0)
    def lamp(label,p,power,color,reach):
        light=spawn(u.PointLight,label,p)
        c=light.get_component_by_class(u.PointLightComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        for key,val in [('intensity',float(power)),('light_color',u.Color(r=color[0],g=color[1],b=color[2],a=255)),('attenuation_radius',float(reach)),('cast_shadows',label.startswith(('Rim practical','Outfall key','Fall light'))),('max_draw_distance',4600.)]:
            c.set_editor_property(key,val)
    if not blockout:
        lamp('Portrait light',(353,-6590,384),184,(255,216,177),804)
        for j,(x,y,z,power,radius,color) in enumerate([
            (33230,210,357,310,945,(127,170,208)),(33542,-399,331,490,872,(232,136,59)),
            (34344,312,253,276,738,(255,167,83)),(34785,-257,233,324,880,(255,163,62)),
            (36101,113,422,235,1113,(136,182,196))]):
            lamp('Outfall key '+str(j),(x,y,z),power,color,radius)
        for j in range(7):
            prop('Offcut','Chute ribs %d'%j,(21100,-34170+j*380,8260),(5.1,1.06,1))
        for j in range(10):
            lamp('Fall light '+str(j),(21100+(-1)**j*471,-33151,882+j*712),
                 789,(255,158,82) if j%3==1 else (108,159,190),1490)
        for j in range(8):
            lamp('Rim practical '+str(j),(-24520+(-1)**j*338,-16275+882*j,10855),95,
                  (255,156,63) if j%2 else (112,184,215),1230)
        lamp('Fall light | lip',(-24540,-9027,10976),1230,(165,181,193),2781)
        lamp('Fall light | lip cable',(-24275,-9106,9594),721,(202,119,72),1518)
        lamp('First light',(52,-10514,10780),310,(255,188,108),2450)
    for ch in COUNTS:
        row=plan(ch)
        if not blockout:
            # Hide the open mesh ends when looking back or approaching a portal.
            for end,side in ((row[0],-1),(row[-1],1)):
                if ch==1 and side==-1:continue
                ex,ey,ew=end
                for n in (-1,0,1):
                    panel=prop('Offcut','Bulkhead %d %d %d'%(ch,side,n),
                        (ex+side*35,ey+n*.82*ew,691),(2.42,ew*.00257,2))
                    panel.set_actor_rotation(u.Rotator(pitch=side*90,yaw=0,roll=0),True)
                for rail in (-1,1):
                    prop('PipeBridge','Frame %d %d %d'%(ch,side,rail),
                        (ex+side*150,ey+rail*ew*.86,550),(1.9,.49,.54)).set_actor_rotation(
                            u.Rotator(pitch=-side*90,yaw=0,roll=0),True)
        x,y,w=row[0]
        if ch>1:
            node(ch,'Start',(x+403,y,70))
            wall('Behind '+str(ch),(x-51,y,530),(100,2*w+350,1140))
        for i,x,y,w,xx,yy,ww,angle,mode in segments(ch):
            label='%s %02d '%(NAMES[ch],i)
            cx,cy,cw=centre(ch,i)
            if not blockout:
                if i%12==0:prop('Cinder%d_%02d'%(ch,i),label+'shell',(x,y,0))
                if ch==1:
                    node(1,'Scent',(cx,cy+track(ch,i),71),i)
                    node(1,'Scent',(xx,yy,71),i)
                    if i in CROSS:node(1,'Crossing',(cx,cy,0),CROSS[i])
                    elif i not in VALVES[1]:
                        if i%3!=2:node(1,'Life',(cx,cy+track(ch,i),0),i%3,angle=angle)
                        if i in (3,9,14,21,27,31):node(1,'Life',(cx-171,cy-88,0),2,angle=angle)
                        if i in (4,12,22,28):
                            k=(4,12,22,28).index(i)
                            node(1,'Memory',(cx,cy+(-1)**k*cw*.63,3),k+1)
                    if i in (2,7,10,13,16,20,25,27,31):
                        side=1 if i%2 else -1
                        item=['TinCan','RallyTire','WindupCar','RetroTV','RedFridge'][i%5]
                        top=[451,184,193,341,353][i%5]
                        k=min(cw/1000,.86)
                        p=(cx,cy+side*cw*.85,top*k)
                        prop(item,label+'salvage',p,(k,k,k),angle+28*i)
                        wall(label+'salvage hull',(p[0],p[1],p[2]*.5),(385*k,335*k,p[2]))
                for j,t in enumerate((.22,.73)):
                    if i in RUNS[ch] or (ch==1 and (i in VALVES[1] or i in CROSS)):continue
                    px,py,pw=centre(ch,i,t)
                    amber=(j==0)
                    hue=(255,162,67) if amber else (97,163,216) if ch==1 else (61,140,158)
                    energy=(410 if j==0 else 323) if ch==1 else 155
                    lamp(label+'bulb '+str(j),(px,py+(-1 if j==0 else 1)*min(pw*.38,378),370 if ch==1 else 260),
                         energy,hue,1160 if ch==1 else 881)
            wall(label+'base',(cx,cy,-59),(LENGTH+2,max(w,ww)*2+abs(yy-y)+320,118))
            for side in (-1,1):
                start=y+w*side
                end=yy+ww*side
                yaw=degrees(atan2(end-start,LENGTH))
                wall(label+'wall '+str(side),(cx,(start+end)*.5+side*91,576),(hypot(LENGTH,end-start)+188,144,1200),yaw)
            if track(ch,i):
                item=['RedFridge','RetroTV','WindupCar','SodaBottles'][i%4]
                h=[353,341,193,142][i%4]
                prop(item,label+'wreck',(cx,cy,h),(1,1,1),angle)
                wall(label+'wreck hull',(cx,cy,h*.5),(570,395,h),angle)
            if ch==3:
                node(ch,'Guide',(cx,cy+track(ch,i),125),i)
                node(ch,'Guide',(xx,yy,125),i)
            if i in RUNS[ch]:
                assert y==yy and not track(ch,i) and i not in LOCKS[ch]
                node(ch,'Run',(cx,cy,0),RUNS[ch][i],max(w,ww))
            if i in VALVES[ch] or i in LOCKS[ch]:
                if i in LOCKS[ch]:
                    sx,sy,_=centre(ch,i,.38787879)
                    node(ch,'Bench',(sx,sy,0),i,abs(LOCKS[ch][i]),180 if LOCKS[ch][i]<0 else 0)
                else:
                    dy=118 if i%2 else -118
                    m=node(ch,'Mechanism',(cx-146,cy+dy,92),i,247,180)
                    if blockout:m.set_relative_scale3d(V(.65,.65,1.7))
                # The gate meets both walls near the end of a segment.
                px,py,pw=centre(ch,i,.82)
                m=node(ch,'Door',(px,py,291),i)
                m.set_static_mesh(cube if blockout else prepare('Portcullis'))
                m.set_relative_scale3d(V(.65,(2*pw+150)/100,5.84) if blockout else V(1,(2*pw+150)/1050,1))
                m.set_collision_profile_name('BlockAll')
            if ch==1 and i==13:
                node(ch,'Glimpse',(cx,cy,70),r=cw+95)
            if blockout:
                prop('Launch',label+'trail',(cx,cy+track(ch,i),2),(.64,.58,.71),angle)
        x,y,w=row[-1]
        wall('End '+str(ch),(x+66,y,530),(123,w*2+350,1140))
        # Keep the mount in the middle of the last bend with room behind the camera.
        if ch==3:y+=325
        node(ch,'Exit',(x-375,y,70),r=340)
        if not blockout:
            prop('RallyTire','Portal '+str(ch),(x+80,y,277),(1.66,1.66,1.66),90).set_actor_rotation(u.Rotator(pitch=90,yaw=0,roll=0),True)
            lamp('Chapter end '+str(ch),(x-446,y+181,347),261,(249,159,64),750)
        if ch<3:prop('Offcut','End beam '+str(ch),(x-182,y,478),(.91,.6,1),90)
        print('HALL',ch,len(row),x,y)
    print('DEPTH NODES',sequence)
