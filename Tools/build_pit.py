"""Recreate only the CinderWorks map using the meshes from picnic.py and junkyard.py.
Run in Unreal's Python commandlet with -AllowCommandletRendering."""
import math,sys,os,random
import unreal as u
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import pit_weather
V = u.Vector
lib = u.EditorLevelLibrary
random.seed(519)
from pit_route import RADIUS, COUNT, STEP, route
BLOCKOUT = bool(os.getenv('PIT_BLOCKOUT'))
wide=RADIUS/3770.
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

start=spawn(u.PlayerStart,'Start | lost cheese',circle(0,RADIUS,71))
start.set_editor_property('tags',[u.Name('SpiralStart'),u.Name('PitStart')])
prop('SlagBank','Excavated banks',(0,0,0))
for mesh in ('PitFloor','ScrapHeap'):
    a=prop(mesh,'Scrapyard | '+mesh,(0,0,0),(wide,wide,1))
prop('Cylinder','Floor',(0,0,-100),(210,210,2))
prop('Cylinder','Scrap core',(0,0,3810),(75,75,80))
for j in range(64):
    az=360*j/64
    prop('Cube','Cliff %02d'%j,circle(az,9230,4880),(9.6,.9,101),az)

# Stages below the surface share the map but are isolated from the wheel.
# Contact shapes follow each object's footprint. Use a continuous barrel for long
# thin solids. Simple hulls prevent tunnelling on large drops.
def point(p,yaw,x,y,z):
    a=math.radians(yaw)
    return (p[0]+x*math.cos(a)-y*math.sin(a),p[1]+x*math.sin(a)+y*math.cos(a),p[2]+z)

boxes={
    # x, y, top level, length, width, depth
    'RedFridge':[(0,0,0,611,415,353)],
    'RetroTV':[(0,0,0,538,423,341)],
    'SodaBottles':[(-20,0,0,535,408,142)],
    'WindupCar':[(0,0,0,588,372,193)],
    'Offcut':[(0,0,0,697,339,55)],
    'Domino':[(0,0,0,669,332,82)],
    'LuckyDie':[(0,0,0,442,442,442)],
    'Storybook':[(0,0,2,614,459,173)],
    'ButterToast':[(0,0,0,489,504,84)],
    'Pencils':[(-71,0,0,652,372,124),(289,0,-16,69,342,91),(354,0,-36,61,303,52)],
    'DinnerFork':[(77,0,0,285,356,42),(433,0,3,553,104,33)]+[(-154,(j-1.5)*98,0,288,66,32) for j in range(4)],
    'Turner':[(0,0,0,532,382,36),(485,0,3,498,116,33)],
}
round_shapes={'RallyTire':(275,184),'RagBall':(248,319),'TinCan':(236,451),'FriedEgg':(295,57),'PancakeStack':(275,262),'JamJar':(243,346),
              'MorningMug':(254,289),'Waffle':(272,75),'ConfettiCookie':(295,77),'AlarmClock':(254,193)}
def prepare(name):
    if name not in assets:
        p='/Game/Meadow/SM_'+name
        m=u.load_asset(p)
        assert m,name
        assets[name]=m
    return assets[name]

def obstacle(i,name,p,yaw,k):
    tag='%02d | '%i+name
    if name in ('PopToaster','SpringFrame'):
        hot=name=='PopToaster'
        a=spawn(u.CGLaunchPad,tag,p,yaw)
        a.set_editor_property('toaster',hot)
        a.set_editor_property('launch_speed',1110 if hot else 1190)
        a.get_editor_property('body').set_static_mesh(prepare(name))
        a.get_editor_property('surface').set_static_mesh(prepare('PopSlices' if hot else 'SpringNet'))
        if hot:
            a.get_editor_property('body').set_relative_scale3d(V(1,1,.55))
        c=a.get_editor_property('landing')
        c.set_static_mesh(u.load_asset('/Engine/BasicShapes/'+('Cube' if hot else 'Cylinder')))
        c.set_relative_scale3d(V(4.25,5.4,2.06) if hot else V(6.40,6.40,.46))
        c.set_relative_location(V(0,0,-103 if hot else -20),False,True)
        return
    prepare(name)
    if name=='RollingPin':
        prop(name,tag,p,(k,k,k),yaw)
        for shift,r,length in [(0,195,666),(-455,66,250),(455,66,250)]:
            a=math.radians(yaw)
            centre=(p[0]+k*shift*math.cos(a),p[1]+k*shift*math.sin(a),p[2]-195*k)
            cyl=prop('Cylinder',tag+' | roller %d'%shift,centre,(k*r/50,k*r/50,k*length/100),yaw)
            cyl.set_actor_rotation(u.Rotator(roll=0,pitch=90,yaw=yaw),True)
    elif name in boxes:
        pipe=name=='Offcut' and i%3!=1 and i!=COUNT and not BLOCKOUT
        prop('PipeBridge' if pipe else name,tag,p,(k,k,k),yaw)
        if not BLOCKOUT and i%3==1 and i<COUNT:
            prop('CableBrace',tag+' suspenders',p,(.98,1,.91),yaw)
        for j,(x,y,h,l,w,d) in enumerate(boxes[name]):
            box=prop('Cube',tag+' | part %d'%j,point(p,yaw,x*k,y*k,(h-d*.5)*k),(l*k/100,w*k/100,d*k/100),yaw)
            if name in ('Pencils','Offcut','SodaBottles'):box.set_editor_property('tags',[u.Name('Bumps')])
    elif name=='SundaeSpoon':
        prop(name,tag,p,(k,k,k),yaw)
        prop('Cylinder',tag+' | bowl',point(p,yaw,0,0,-19*k),(k*5.35,k*4.18,.53*k),yaw)
        prop('Cube',tag+' | grip',point(p,yaw,560*k,0,9*k),(6.43*k,1.04*k,.36*k),yaw)
    elif name=='IceRamp':
        angle=6.5
        board=prop(name,tag,p,(1,1,1),yaw)
        rotation=u.Rotator(pitch=angle,yaw=yaw,roll=0)
        board.set_actor_rotation(rotation,True)
        block=prop('Cube',tag+' | ice',point(p,yaw,4,0,-34),(7.12,4.03,.69),yaw)
        block.set_actor_rotation(rotation,True)
        block.set_editor_property('tags',[u.Name('Ice')])
    else:
        prop(name,tag,p,(k,k,k),yaw)
        r,h=round_shapes[name]
        col=prop('Cylinder',tag+' | contact',(p[0],p[1],p[2]-k*h/2),(k*r/50,k*r/50,k*h/100),yaw)
        if name in ('RallyTire','RagBall'):col.set_editor_property('tags',[u.Name('Soft')])
        if name=='FriedEgg':
            # The handle is a playable strip too.
            a=math.radians(yaw)
            prop('Cube',tag+' | handle',(p[0]+k*565*math.cos(a),p[1]+k*565*math.sin(a),p[2]+4*k),
                 (5.36*k,1.18*k,.34*k),yaw)

# A smaller footprint and a distinct silhouette at every takeoff.
prizes={8:(1,'Cap',114,1.65,-96),124:(2,'Coat',46,1.36,108),309:(3,'Breeches',26,1.12,-89)}
prop('Launch','Start | takeoff',circle(0,RADIUS-9,2,215),(1.17,1.17,1),4)
for i,name,z,radius in route():
    az=i*STEP
    sign=1 if i%3 else -1
    turn={'SundaeSpoon':66*sign,'FriedEgg':85*sign,'DinnerFork':-22*sign,
          'MorningMug':88*sign,'RollingPin':5*sign,'Turner':12*sign,'AlarmClock':-72,
          'IceRamp':0,'Offcut':4,'SodaBottles':-7,'PopToaster':-12,'SpringFrame':0,'Pencils':11*sign}.get(name,sign*(7+i%17))
    size=1.0
    if name=='SundaeSpoon': size=1.11 if i==1 else 1.
    if name in ('Domino','Storybook','LuckyDie','DinnerFork','Pencils') and i>30:size=.91
    if i==COUNT:size=1.35
    obstacle(i,name,circle(az,radius,z),az+turn,size)
    # There is no objective arrow at a fork. Dead ends allow a reverse jump.
    lane=i%40
    if lane in (9,10,19,20,21,29,30):
        side=(1 if i%80>40 else -1)
        fork=RADIUS+side*(610 if lane%10==9 else 905 if lane%10==0 else 1180)
        obstacle(500+i,'Offcut' if lane%10 else 'Storybook',circle(az,fork,z+24),az+side*(-16 if lane%10==9 else 8),1.)
    if name not in ('PopToaster','SpringFrame') and i<COUNT and (i<8 or i%40 in (7,16,26,35)):
        advance=147 if name in ('SundaeSpoon','LuckyDie','DinnerFork') else 165
        lift={'IceRamp':24,'SundaeSpoon':12,'FriedEgg':8,'Storybook':7,'AlarmClock':11,'ConfettiCookie':6,'PancakeStack':8}.get(name,4)
        prop('Launch','%02d | roll off'%i,circle(az,radius-3,z+lift,advance),(.68,.69,.76),az+3)
    if i in prizes:
        idx,asset,centre,k,shift=prizes[i]
        token=spawn(u.CGWardrobePickup,'%02d | collect '%i+asset,circle(az,radius-shift,z+100),az+180)
        token.set_editor_property('skin_index',idx)
        token.get_editor_property('ring').set_static_mesh(prepare('PrizeRing'))
        prize=token.get_editor_property('prize')
        prize.set_static_mesh(prepare(asset))
        prize.set_relative_scale3d(V(k,k,k))
        prize.set_relative_location(V(0,0,-centre*k),False,True)
    previous=name
    print('PIT item',i,name,az,radius,z)

# A wooden pier meets the grass at the rim. There are no saved landing points.
for j in range(1,8):
    radius=RADIUS+650*j
    prop('Offcut','Exit pier %02d'%j,circle(0,radius,z),(1.01,2.02,1),-90)
    prop('Cube','Exit floor %02d'%j,circle(0,radius,z-29),(7,6.6,.56))
for j in [-1,1]:
    prop('RallyTire','Gate tire '+str(j),circle(0,RADIUS+j*390,z+125),(.68,.68,.67))
    prop('TinCan','Gate post '+str(j),circle(0,RADIUS+j*390,z+409),(.54,.54,.64))
finish=spawn(u.CGCheckpointTrigger,'Pit exit',circle(az,RADIUS,z+141),az)
finish.set_editor_property('is_finish',True)
finish.set_editor_property('respawn_offset',V(0,0,-70))
finish.get_editor_property('box').set_box_extent(V(80,305,144))
import depth_rooms
depth_rooms.install(spawn,prop,prepare,BLOCKOUT,circle)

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
# Pools of warm light from the surviving electrical appliances.
for j,(az,r,h) in enumerate([(-31,3920,277),(-7,3210,245),(31,3680,550),(105,3830,1830),
         (175,3740,2570),(294,3680,4500),(418,3710,5890),(532,3840,7310),
         (594,3730,8340),(645,3830,9140),(720,3870,10589)]):
    light=spawn(u.PointLight,'Salvage light %02d'%j,circle(az,r*wide,h))
    comp=light.get_component_by_class(u.PointLightComponent)
    comp.set_mobility(u.ComponentMobility.MOVABLE)
    pit_weather.setp(comp,intensity=490.,light_color=u.Color(255,151,68,255),attenuation_radius=757.,cast_shadows=False)
if BLOCKOUT:
    gray=u.load_asset('/Engine/BasicShapes/BasicShapeMaterial')
    assert gray
    for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        for c in a.get_components_by_class(u.StaticMeshComponent):
            if c.get_editor_property('static_mesh'):c.set_material(0,gray)
    assert u.EditorLoadingAndSavingUtils.save_map(world,'/Game/Maps/CinderWorks')
else:pit_weather.apply(world)
print('PIT OK',COUNT,'items, height',z)
