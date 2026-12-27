"""Build the editable SkySpiral level from the existing meadow assets plus sky_garden.py.
Run with -AllowCommandletRendering. Rebuilds SkySpiral only. The previous tracks are untouched.
"""
import math,sys,os,random
import unreal as u
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import style_meadow as paint
V = u.Vector
lib = u.EditorLevelLibrary
random.seed(519)
RADIUS = 3770.
COUNT = 48
STEP = 360./16
world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
assert world

def spawn(cls,label,p,yaw=0,pitch=0):
    a=lib.spawn_actor_from_class(cls,V(*p),u.Rotator(roll=0,pitch=pitch,yaw=yaw))
    assert a,label
    a.set_actor_location(V(*p),False,True)
    a.set_actor_label(label)
    return a

assets={}
def prop(name,label,p,scale=(1,1,1),yaw=0):
    solid = name in ('Cube','Cylinder')
    if name not in assets:
        path = '/Engine/BasicShapes/'+name if solid else '/Game/Meadow/SM_'+name
        assets[name] = u.load_asset(path)
        assert assets[name],name
    a=spawn(u.StaticMeshActor,label,p,yaw)
    c=a.static_mesh_component
    c.set_static_mesh(assets[name])
    a.set_actor_scale3d(V(*scale))
    if solid:
        c.set_collision_profile_name('BlockAll')
        c.set_visibility(False)
        c.set_cast_shadow(False)
        a.set_actor_hidden_in_game(True)
    else:
        a.set_actor_enable_collision(False)
        c.set_collision_profile_name('NoCollision')
        if name in ('Valley','Woods','Peaks','Launch','CloudTuft','Skyvine','Fairground'):
            c.set_cast_shadow(False)
    return a

def circle(angle,radius,z,advance=0):
    a=math.radians(angle)
    return (radius*math.sin(a)+advance*math.cos(a),-radius*math.cos(a)+advance*math.sin(a),z)

# A fenced garden below the steps, with a solid circular lawn and trunk.
start=spawn(u.PlayerStart,'Start | Sky garden',circle(0,RADIUS,71))
start.set_editor_property('tags',[u.Name('SpiralStart')])
prop('Fairground','Fairground | garden and pennant fence',(0,0,0))
prop('Skyvine','Fairground | climbing vine',(0,0,0))
prop('Cylinder','Ground collision',(0,0,-100),(103,103,2))
prop('Cylinder','Vine roots',(0,0,68),(23,23,5))
for j in range(48):
    az=360*j/48
    prop('Cube','Fence collision %02d'%j,circle(az,5080,95),(6.71,.44,2.12),az)

# Repeated arc length leaves a full charge window between landings.
# Positive offsets move a step inward. The final flight narrows towards the summit.
palette=['Lawn','Raft','Berry','Box','Bridge','Mint','Reel','Raft',
         'Lawn','Bridge','Lilac','Raft','Box','Reel','Mint','Berry']
prizes={4:(0,'Pearl',60,.7,115),13:(1,'Cap',114,1.86,-118),
        26:(2,'Coat',46,1.48,109),38:(3,'Breeches',26,1.12,-95)}
z=0
for i in range(COUNT+1):
    angle=i*STEP
    if i:
        z+=126+int(80*i/COUNT)+[0,6,10,4][i%4]
    offset=(0 if i%8==0 or i<4 else (50+2*i)*math.sin(1.24*i))
    radius=RADIUS-offset
    w=(944 if i%8==0 else 860-6*i+29*(i%3))
    length=1220 if i%8==0 else 1180-15*(i%5)-36*(i//16)
    label='%02d '%i
    if i>0:
        model=palette[i%16]
        prop(model,label+model,circle(angle,radius,z),(length/1000,w/700,1),angle)
        prop('Cube',label+'landing',circle(angle,radius,z-20),(length/100,w/100,.4),angle)
    if i!=COUNT:
        prop('Launch',label+'takeoff',circle(angle,RADIUS-22,z+2,length*.5-158),(1.17,1.17,1),angle+7)
    if i in prizes:
        idx,asset,centre,size,shift=prizes[i]
        token=spawn(u.CGWardrobePickup,label+'collect '+asset,circle(angle,radius-shift,z+100),angle+180)
        token.set_editor_property('skin_index',idx)
        token.get_editor_property('ring').set_static_mesh(u.load_asset('/Game/Meadow/SM_PrizeRing'))
        prize=token.get_editor_property('prize')
        prize.set_static_mesh(u.load_asset('/Game/Meadow/SM_'+asset))
        prize.set_relative_scale3d(V(size,size,size))
        prize.set_relative_location(V(0,0,-centre*size),False,True)
    if i and i%8==0:
        finish=i==COUNT
        prop('Finish' if finish else 'Festival',label+'arch',circle(angle,radius,z),(1.04,1.15,1.04),angle)
        gate=spawn(u.CGCheckpointTrigger,label+'gate',circle(angle,radius,z+172),angle)
        gate.set_editor_property('is_finish',finish)
        gate.set_editor_property('checkpoint_index',0 if finish else i//8)
        gate.set_editor_property('respawn_offset',V(0,0,-101))
        gate.get_editor_property('box').set_box_extent(V(55,w/2-32,170))
    print('SKY step',i,angle,radius,z,length,w)

# Keep clouds away from the play corridor, including the entire camera orbit.
for name in ('Valley','Woods','Peaks'):
    prop(name,'Valley | '+name,(-14000,0,-490),(1.24,1.24,1))
for j in range(9):
    az=j*40+8
    k=random.uniform(.92,1.55)
    prop('Windmill','Mill %02d'%j,circle(az,random.uniform(6800,10500),-665),(k,k,k),az-90)
for j in range(13):
    k=random.uniform(1.0,1.93)
    az=j*137+19
    prop('Cranberry' if j%2 else 'Lagoon','Balloon %02d'%j,
         circle(az,random.uniform(6590,11980),840+647*j),(k,k,k),az)
for j in range(66):
    az=137*j
    k=random.uniform(1.04,2.0)
    prop('CloudTuft','Cloud %02d'%j,circle(az,random.uniform(7900,17700),random.uniform(2980,9820)),(k,k,k*.84),az)

sun=spawn(u.DirectionalLight,'Afternoon sun',(0,0,9400),122,-44)
sc=sun.get_component_by_class(u.DirectionalLightComponent)
sc.set_mobility(u.ComponentMobility.MOVABLE)
sc.set_editor_property('atmosphere_sun_light',True)
fill=spawn(u.DirectionalLight,'Reflected daylight',(0,0,9300),-12,-28)
fc=fill.get_component_by_class(u.DirectionalLightComponent)
fc.set_mobility(u.ComponentMobility.MOVABLE)
fc.set_editor_property('atmosphere_sun_light',False)
fc.set_editor_property('cast_shadows',False)
spawn(u.SkyAtmosphere,'Summer sky',(0,0,0))
sky=spawn(u.SkyLight,'Sky fill',(0,0,4200))
skycomp=sky.get_component_by_class(u.SkyLightComponent)
skycomp.set_mobility(u.ComponentMobility.MOVABLE)
skycomp.set_editor_property('real_time_capture',True)
spawn(u.ExponentialHeightFog,'Valley mist',(0,0,0))
pp=spawn(u.PostProcessVolume,'Daylight',(0,0,0))
pp.set_editor_property('unbound',True)
ink=u.load_asset('/Game/Meadow/PP_MeadowInk')
if not ink:
    paint.surface()
    ink=paint.linework()
paint.relight(ink,world)
print('SKY OK',COUNT,'stairs, height',z)
