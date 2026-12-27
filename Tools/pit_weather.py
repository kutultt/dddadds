"""Overcast lighting and weathered salvage for the scrap pit."""
import unreal as u
from style_meadow import lib, mel, mp, folder, setp, node, custom, finish


def scalar(mat,name,x,y,code,inputs):
    result=custom(mat,name,x,y,code,inputs)
    result.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
    return result


def wear(mat,paint,pos,moving=False):
    # All imported FBX have face-projected UVs in metres. For the moving mechanisms
    # stay in primitive UV space so the finish travels with the part when it tips.
    uv=node(mat,u.MaterialExpressionTextureCoordinate,-1680,-520)
    domain='float2 p=UV*4.7+Ink.rg*49.;' if moving else 'float2 p=UV*.93+Ink.rg*.35;'
    noise=custom(mat,'Silt, oxidation and grain',-1300,-560,domain+"""
float2 q=p;
float4 layer=0.;
float grain=0.;
[unroll] for(int i=0;i<5;++i) {
    if(i==4) q=float2(.82*p.x,12.*p.y+1.8*layer.y+.35*layer.z);
    // Interpolate the four cell corners and filter out sub-pixel detail.
    float2 f=frac(q);
    f=f*f*(3.-2.*f);
    uint2 index=(uint2)(int2)floor(q);
    uint4 h=index.x*1597334677u+index.y*3812015801u+uint4(0,1597334677u,3812015801u,1114383182u);
    h=(h^(h>>16))*2246822519u;
    h=(h^(h>>13))*3266489917u;
    float4 k=float4(h^(h>>16))*(1./4294967296.);
    float n=lerp(lerp(k.x,k.y,f.x),lerp(k.z,k.w,f.x),f.y);
    float2 footprint=fwidth(q);
    float w=1.-smoothstep(.28,1.15,max(footprint.x,footprint.y));
    n=lerp(.5,n,w);
    if(i<4) layer[i]=n; else grain=n;
    q=float2(2.54*q.x-1.83*q.y,1.83*q.x+2.54*q.y)+float2(8.73,5.2);
}
float muck=dot(layer,float4(.39,.27,.21,.13));
float pitting=dot(layer,float4(.22,.33,.25,.20));
float rust=smoothstep(.583,.695,pitting);
return float3(muck,rust,grain);
""",[('UV',uv,''),('Ink',paint,'')])
    # Convert the height gradient to tangent space. A UV singularity on the cap
    # of a cylinder should contribute no relief. The normal never feeds itself.
    relief=custom(mat,'Pitting and worn fibres',-756,-805,"""
float3 p=float3(WS);
float h=.96*Wear.x-.17*Wear.y+.089*Wear.z;
float2 du=ddx(UV), dv=ddy(UV);
float2 slope=ddx(h)*dv.yx-ddy(h)*du.yx;
float3 tangent=ddx(p)*dv.y-ddy(p)*du.y;
float3 bitangent=ddy(p)*du.x-ddx(p)*dv.x;
float2 width=max(float2(length(tangent),length(bitangent)),.00001);
float2 g=slope*float2(-1.,1.)*sign(du.x*dv.y-du.y*dv.x)/width;
return normalize(float3(clamp(g,-.18,.18),1.));
""",[('UV',uv,''),('WS',pos,''),('Wear',noise,'')])
    assert mel.connect_material_property(relief,'',mp.MP_NORMAL)
    return noise,uv


def damp():
    path = folder+'/M_Cinder'
    if lib.does_asset_exist(path):
        mat=u.load_asset(path)
        mel.delete_all_material_expressions(mat)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Cinder',folder,u.Material,u.MaterialFactoryNew())
    paint=node(mat,u.MaterialExpressionVertexColor,-1680,0)
    pos=node(mat,u.MaterialExpressionWorldPosition,-1680,185)
    normal=node(mat,u.MaterialExpressionPixelNormalWS,-1300,390)
    eye=node(mat,u.MaterialExpressionCameraVectorWS,-1300,560)
    time=node(mat,u.MaterialExpressionTime,-1300,740)
    noise,_=wear(mat,paint,pos)
    base=[('Ink',paint,''),('WS',pos,''),('N',normal,''),('Wear',noise,'')]
    moisture=custom(mat,'Water in existing shallow hollows',-900,-230,"""
float3 p=float3(WS);
float2 xy=p.xy;
float2 pit=xy-float2(33150.,0.);
float dist=20.;
if (abs(p.z)<4. && N.z>.94) {
    if (p.x>31000. && p.x<35000.) {
        dist=min(length((pit-float2(235.,-225.))/float2(157.,118.)),
                 length((pit-float2(747.,305.))/float2(211.,129.)));
    } else if (abs(p.y)<4000. && p.x>35000. && p.x<45000.) {
        dist=min(length((xy-float2(38318.,-201.))/float2(153.,122.)),
                 length((xy-float2(38698.,252.))/float2(204.,104.)));
        dist=min(dist,length((xy-float2(41940.,2160.))/float2(147.,114.)));
    }
}
float bank=.84*(Wear.x-.5)+.08*(Wear.z-.5);
float pool=(1.-smoothstep(.81,1.05,dist+bank))*(1.-smoothstep(2.,4.,abs(p.z)))*smoothstep(.94,.995,N.z);
float floorMask=(1.-smoothstep(2.,5.,abs(p.z)))*smoothstep(.90,.99,N.z);
float dampness=(1.-smoothstep(.28,.60,Wear.x))*(.33+.56*saturate(N.z));
return float3(pool,floorMask,dampness);
""", [('WS',pos,''),('N',normal,''),('Wear',noise,'')])
    pigment=custom(mat,'Flaking paint, clay and oil',-493,-430,"""
float g=dot(Ink.rgb,float3(.25,.64,.11));
float3 c=lerp(g.xxx,Ink.rgb,.68)*float3(.73,.83,.88);
float wood=smoothstep(.12,.23,Ink.r-Ink.b)*smoothstep(.06,.13,Ink.g-Ink.b);
float oxidation=Wear.y*(1.-wood)*(1.-.67*Wet.g);
float3 oxide=lerp(float3(.081,.027,.011),float3(.245,.095,.042),Wear.z);
c=lerp(c,oxide,oxidation*.74);
c*=.287+.644*Wear.x+(.11+.39*wood)*(Wear.z-.5);
c*=1.-.27*Wet.b;
return lerp(c,c*.38+float3(.003,.003,.002),Wet.r);
""",base+[('Wet',moisture,'')])
    glow=custom(mat,'Ambient fill and still reflections',-494,170,"""
float3 p=float3(WS);
float g=dot(Ink.rgb,float3(.25,.64,.11));
float grazing=pow(saturate(1.-dot(N,V)),3.);
float3 diffuse=lerp(Ink.rgb,g.xxx,.56)*float3(.033,.05,.066);
float3 sky=float3(.095,.131,.142);
float3 color=diffuse*(.57+.93*Wear.x)+sky*grazing*(.06+.15*Wet.b);
if (Wet.r>0.) {
    float3 ray=reflect(-V,N);
    float2 at=p.xy+ray.xy*(220./max(.11,ray.z));
    float2 rib=abs(frac(at/float2(550.,294.)+.5)-.5);
    float clear=smoothstep(.024,.06,rib.x)*smoothstep(.055,.086,rib.y);
    float rim=4.*Wet.r*(1.-Wet.r);
    float radiance=.005+(.026+.046*grazing)*lerp(.18,1.,clear);
    color=lerp(color,radiance*float3(.97,.94,.87),Wet.r)+rim*.012*float3(1.,.9,.72);
}
float lantern=1.-smoothstep(.035,.095,Fibre);
float dark=step(30000.,p.x)*step(68000.,p.y);
color*=(1.-dark*.54);
float3 lit=(Ink.b>Ink.r) ? float3(.4,2.1,3.2) : float3(4.8,1.65,.26);
return color+lantern*lit*(.94+.06*sin(p.x*.001+Secs*4.1));
""",base+[('V',eye,''),('Secs',time,''),('Wet',moisture,''),('Fibre',paint,'A')])
    gloss=scalar(mat,'Dampness and dry oxides',-450,575,"""
float dry=lerp(.48,.76,Wet.g)+.21*Wear.y+.19*(Wear.z-.5);
return lerp(clamp(dry-.26*Wet.b,.28,.93),.32,Wet.r);
""",[('Wet',moisture,''),('Wear',noise,'')])
    spec=scalar(mat,'Highlights on glazed paint',-422,775,
        'return lerp(lerp(.42,.18,Wet.g)*(1.-Wear.y*.50),.27,Wet.r);',
        [('Wear',noise,''),('Wet',moisture,'')])
    for src,pin in [(spec,mp.MP_SPECULAR),(pigment,mp.MP_BASE_COLOR),(glow,mp.MP_EMISSIVE_COLOR),(gloss,mp.MP_ROUGHNESS)]:
        assert mel.connect_material_property(src,'',pin)
    finish(mat)
    return mat

def apply(world):
    actors={a.get_actor_label():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
    wet=damp()
    vapour()
    import slag_surface
    slag=slag_surface.waste()
    dome=u.EditorLevelLibrary.spawn_actor_from_class(u.StaticMeshActor,u.Vector(0,0,0))
    dome.set_actor_label('November | sky')
    dome.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Sphere'))
    dome.set_actor_scale3d(u.Vector(2300.,2300.,2300.))
    dome.static_mesh_component.set_collision_profile_name('NoCollision')
    dome.static_mesh_component.set_cast_shadow(False)
    dome.static_mesh_component.set_material(0,slag_surface.sky())
    for a in actors.values():
        for c in a.get_components_by_class(u.StaticMeshComponent):
            mesh=c.get_editor_property('static_mesh')
            if not mesh or not mesh.get_path_name().startswith('/Game/Meadow/'):continue
            if mesh.get_name() not in ['SM_Launch','SM_PrizeRing','SM_Cap','SM_Coat','SM_Breeches']:
                c.set_material(0,slag if mesh.get_name().startswith('SM_Slag') else wet)
    key=actors['Afternoon sun'].get_component_by_class(u.DirectionalLightComponent)
    fill=actors['Reflected daylight'].get_component_by_class(u.DirectionalLightComponent)
    setp(key,light_color=u.Color(175,206,232,255),intensity=1.46,light_source_angle=8.,
         dynamic_shadow_distance_movable_light=13500.,dynamic_shadow_cascades=4)
    setp(fill,light_color=u.Color(204,205,218,255),intensity=.48)
    setp(actors['Summer sky'].get_component_by_class(u.SkyAtmosphereComponent),
        sky_luminance_factor=u.LinearColor(.18,.26,.35,1.),aerial_pespective_view_distance_scale=1.1)
    setp(actors['Sky fill'].get_component_by_class(u.SkyLightComponent),intensity=.46)
    fog=actors['Valley mist'].get_component_by_class(u.ExponentialHeightFogComponent)
    setp(fog,fog_density=.127,fog_height_falloff=.054,start_distance=510.,
         fog_inscattering_luminance=u.LinearColor(.047,.074,.087,1))
    pp=actors['Daylight']
    settings=pp.get_editor_property('settings')
    for k,v in dict(auto_exposure_min_brightness=1.,auto_exposure_max_brightness=1.,
        auto_exposure_bias=.08,motion_blur_amount=0.,bloom_intensity=.31,vignette_intensity=.39,
        ambient_occlusion_intensity=.95,color_saturation=u.Vector4(1.,1.,1.,.93),
        color_contrast=u.Vector4(1.,1.,1.,1.04)).items():
        settings.set_editor_property('override_'+k,True)
        settings.set_editor_property(k,v)
    pp.set_editor_property('settings',settings)
    assert u.EditorLoadingAndSavingUtils.save_map(world,'/Game/Maps/CinderWorks')
    print('PIT WEATHER OK')

def vapour():
    # Tiny unlit puffs with radial alpha, also used for contact shade under the character.
    path=folder+'/M_SoftMote'
    if lib.does_asset_exist(path):
        mat=u.load_asset(path)
        mel.delete_all_material_expressions(mat)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_SoftMote',folder,u.Material,u.MaterialFactoryNew())
    setp(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True)
    ink=node(mat,u.MaterialExpressionVectorParameter,-540,0,parameter_name='Ink',default_value=u.LinearColor(.91,.48,.16,1.))
    strength=node(mat,u.MaterialExpressionScalarParameter,-570,185,parameter_name='Strength',default_value=.1)
    uv=node(mat,u.MaterialExpressionTextureCoordinate,-740,336)
    edge=custom(mat,'Falloff',-330,234,
      'float2 d=UV*2.-1.; float v=saturate(1.-dot(d,d));return Strength*v*v*v;',[('UV',uv,''),('Strength',strength,'')])
    edge.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
    assert mel.connect_material_property(ink,'',mp.MP_EMISSIVE_COLOR)
    assert mel.connect_material_property(edge,'',mp.MP_OPACITY)
    finish(mat)
