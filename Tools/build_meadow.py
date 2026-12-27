"""Build the original, editable MeadowClimb level with UE editor Python."""
import unreal as u
import math

level='/Game/Maps/MeadowClimb'
lib=u.EditorLevelLibrary
V=u.Vector

# (landing length, width, gap, rise, centre Y, mesh)
# Full charge gives 725 cm/s vertical speed. Even the highest step stays below the apex.
# First jumps are wide. Narrow centre sections alternate with longer recovery lawns.
route=[
    (1600,1020,0,0,0,'Lawn'),
    (1220,770,188,95,0,'Raft'),
    (1170,750,228,126,0,'Box'),
    (1190,655,257,135,-115,'Bridge'),
    (1120,750,262,151,-240,'Reel'),
    (1180,655,254,158,-112,'Raft'),
    (1620,1020,287,122,0,'Lawn'),
    (1160,670,309,158,138,'Box'),
    (1190,535,279,167,295,'Bridge'),
    (1080,696,290,178,422,'Reel'),
    (1130,613,301,149,265,'Box'),
    (1140,541,344,162,90,'Raft'),
    (1600,1020,301,176,-40,'Lawn'),
    (1120,583,327,187,-243,'Reel'),
    (1240,439,339,162,-447,'Bridge'),
    (1060,570,359,189,-516,'Box'),
    (1140,550,298,194,-315,'Reel'),
    (1250,446,342,180,-84,'Bridge'),
    (1600,1020,339,158,70,'Lawn'),
    (1140,578,375,200,276,'Box'),
    (1090,508,364,176,487,'Raft'),
    (1170,420,327,212,340,'Bridge'),
    (1100,626,407,198,112,'Reel'),
    (1150,526,400,207,-76,'Raft'),
    (1840,1090,421,205,0,'Lawn')
]
meshes={}
def spawn(cls,label,p,yaw=0,pitch=0):
    a=lib.spawn_actor_from_class(cls,V(*p),u.Rotator(roll=0,pitch=pitch,yaw=yaw))
    assert a,label
    a.set_actor_location(V(*p),False,True)
    a.set_actor_label(label)
    return a
def prop(name,label,p,scale=(1,1,1),yaw=0,collision=False):
    if name not in meshes:
        meshes[name]=u.load_asset('/Engine/BasicShapes/Cube' if name=='Cube' else '/Game/Meadow/SM_'+name)
        assert meshes[name],name
    a=spawn(u.StaticMeshActor,label,p,yaw)
    c=a.static_mesh_component
    c.set_static_mesh(meshes[name])
    a.set_actor_scale3d(V(*scale))
    if not collision:
        a.set_actor_enable_collision(False)
        c.set_collision_profile_name('NoCollision')

    else:
        c.set_collision_profile_name('BlockAll')
    if name=='Cube':
        c.set_visibility(False)
        c.set_cast_shadow(False)
        a.set_actor_hidden_in_game(True)
    if name in ['Clouds','Valley','Woods','Peaks','Launch']:
        c.set_cast_shadow(False)
    return a

# Start from a fresh, unsaved world so a failed build leaves the previous map untouched.
world=u.EditorLoadingAndSavingUtils.new_blank_map(False)
assert world
start=(-335,0,73)
spawn(u.PlayerStart,'Start on the meadow',start)
left=-800
z=0
for i,(length,w,gap,rise,y,model) in enumerate(route):
    z+=rise
    x=left+gap+length*.5
    left=x+length*.5
    label='%02d %s'%(i,model)
    prop(model,label,(x,y,z),(length/1000,w/700,1))
    prop('Cube',label+' | deck collision',(x,y,z-21),(length/100,w/100,.42),collision=True)
    prizes={2:(0,'Pearl',60,.7,195),8:(1,'Cap',114,1.86,-159),
            15:(2,'Coat',46,1.48,180),20:(3,'Breeches',26,2.12,-152)}
    if i in prizes:
        index,asset,centre,size,offset=prizes[i]
        token=spawn(u.CGWardrobePickup,'Collect '+asset,(x,y+offset,z+99),180)
        token.set_editor_property('skin_index',index)
        token.get_editor_property('ring').set_static_mesh(u.load_asset('/Game/Meadow/SM_PrizeRing'))
        prize=token.get_editor_property('prize')
        prize.set_static_mesh(u.load_asset('/Game/Meadow/SM_'+asset))
        prize.set_relative_scale3d(V(size,size,size))
        prize.set_relative_location(V(0,0,-centre*size),False,True)
    if i!=24:
        yaw=math.degrees(math.atan2(route[i+1][4]-y,650))
        prop('Launch',label+' | jump',(left-195,y,z+1.55),(1.04,1.04,1),yaw)
    if i in (6,12,18,24):
        finish=i==24
        cp=i//6
        prop('Finish' if finish else 'Festival','Gate %d'%cp,(x,y,z),(1.05,1.13,1.08))
        gate=spawn(u.CGCheckpointTrigger,'Goal' if finish else 'Checkpoint %d'%cp,(x,y,z+172))
        gate.set_editor_property('is_finish',finish)
        gate.set_editor_property('checkpoint_index',0 if finish else cp)
        gate.set_editor_property('respawn_offset',V(0,0,-99))
        gate.get_editor_property('box').set_box_extent(V(54,w/2-52,170))
    print('MEADOW landing',i,x,y,z,left)
for name in ('Valley','Woods','Peaks','Clouds'):
    prop(name,name,(0,0,0))
for i,(x,y,h,k) in enumerate([(-4750,2410,1010,1.12),(3500,-2450,1390,1.16),(7920,3400,2298,1.79),(11170,-3020,2036,1.15),(16020,4270,3472,1.92),(19000,-2200,3304,1.33),(23050,2500,4151,1.51),(27800,-2880,3510,2),(31690,1990,4418,1.19),(37250,-3210,6177,1.92)]):
    prop('Lagoon' if i%2==0 else 'Cranberry','Balloon %d'%i,(x,y,h),(k,k,k))
for i,(x,y,z0,k) in enumerate([(3010,2060,-590,1.62),(9190,-3440,-600,1.88),(15840,2780,-580,2.13),(22900,-3510,-610,2.51),(30680,3070,-605,2.52)]):
    prop('Windmill','Mill %d'%i,(x,y,z0),(k,k,k),-126 if y>0 else 130)
sun=spawn(u.DirectionalLight,'Afternoon sun',(0,0,4000),122,-44)
sc=sun.get_component_by_class(u.DirectionalLightComponent)
sc.set_mobility(u.ComponentMobility.MOVABLE)
sc.set_editor_property('atmosphere_sun_light',True)
sc.set_editor_property('intensity',3.85)
sc.set_editor_property('dynamic_shadow_distance_movable_light',12000)
sc.set_editor_property('dynamic_shadow_cascades',4)
sc.set_editor_property('light_color',u.Color(255,241,216,255))
fill=spawn(u.DirectionalLight,'Reflected daylight',(0,0,3900),-12,-28)
fillc=fill.get_component_by_class(u.DirectionalLightComponent)
fillc.set_mobility(u.ComponentMobility.MOVABLE)
fillc.set_editor_property('atmosphere_sun_light',False)
fillc.set_editor_property('cast_shadows',False)
fillc.set_editor_property('light_color',u.Color(211,232,255,255))
fillc.set_editor_property('intensity',1.4)
spawn(u.SkyAtmosphere,'Summer sky',(0,0,0))
sky=spawn(u.SkyLight,'Sky fill',(0,0,2200))
skycomp=sky.get_component_by_class(u.SkyLightComponent)
skycomp.set_mobility(u.ComponentMobility.MOVABLE)
skycomp.set_editor_property('real_time_capture',True)
skycomp.set_editor_property('intensity',1.95)
fog=spawn(u.ExponentialHeightFog,'Valley mist',(0,0,0))
fc=fog.get_component_by_class(u.ExponentialHeightFogComponent)
fc.set_editor_property('fog_density',.026)
fc.set_editor_property('fog_height_falloff',.15)
fc.set_editor_property('start_distance',2200.)
fc.set_editor_property('fog_inscattering_luminance',u.LinearColor(.39,.6,.82,1))
pp=spawn(u.PostProcessVolume,'Daylight',(0,0,0))
pp.set_editor_property('unbound',True)
settings=pp.get_editor_property('settings')
for key,value in [('auto_exposure_min_brightness',1.),('auto_exposure_max_brightness',1.),('auto_exposure_bias',.10),('motion_blur_amount',.04),('bloom_intensity',.19),('vignette_intensity',.24)]:
    settings.set_editor_property('override_'+key,True)
    settings.set_editor_property(key,value)
pp.set_editor_property('settings',settings)
assert u.EditorLoadingAndSavingUtils.save_map(world,level)
print('MEADOW LEVEL OK',len(route),'landings, height',z,'cm')


