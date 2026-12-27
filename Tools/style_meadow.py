"""Run with Unreal's PythonScript commandlet and -AllowCommandletRendering.
Applies the meadow look to the existing level, keeping all gameplay actors intact.
"""
import unreal as u
lib = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
mp = u.MaterialProperty
folder = '/Game/Meadow'
level = '/Game/Maps/SkySpiral'

def setp(obj, **values):
    for key, value in values.items():
        obj.set_editor_property(key, value)
    return obj

def node(mat, cls, x, y, **values):
    return setp(mel.create_material_expression(mat, cls, x, y), **values)

def custom(mat, name, x, y, code, inputs):
    n = node(mat, u.MaterialExpressionCustom, x, y,
             description=name, code=code, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
             inputs=[setp(u.CustomInput(), input_name=k) for k,_,_ in inputs])
    for pin, src, out in inputs:
        assert mel.connect_material_expressions(src, out, n, pin), (name, pin)
    return n

def finish(mat):
    mel.recompile_material(mat)
    assert lib.save_loaded_asset(mat, False)
    print('PAINT saved', mat.get_name())

def surface():
    # Preserve the shared material asset and alpha roughness on every imported FBX.
    mat = u.load_asset(folder+'/M_Painted')
    mel.delete_all_material_expressions(mat)
    setp(mat, used_with_skeletal_mesh=True)
    rgb = node(mat, u.MaterialExpressionVertexColor, -1130, 0)
    normal = node(mat, u.MaterialExpressionPixelNormalWS, -1130, 250)
    eye = node(mat, u.MaterialExpressionCameraVectorWS, -1130, 420)
    pos = node(mat, u.MaterialExpressionWorldPosition, -1130, 600)
    inputs = [('Paint',rgb,''), ('Nrm',normal,''), ('EyeDir',eye,''), ('Finish',rgb,'A')]
    albedo = custom(mat, 'Gouache | shadow, colour and sun', -610, -185, """
float3 ink = Paint.rgb;
float3 L = normalize(float3(.38,-.61,.695));
float n = dot(Nrm,L);
float light = smoothstep(.14,.21,n);
float bright = smoothstep(.68,.74,n);
float3 tint = lerp(float3(.72,.76,.90), float3(.98,1.0,1.0),light);
tint *= 1.0 + .12*bright;
float3 base = lerp(dot(ink,float3(.26,.61,.13)).xxx,ink,1.06);
// Counter the blue skylight on the neutral grey, high-roughness fur.
float silver = smoothstep(.60,.78,Finish) * (1.-smoothstep(.055,.12,abs(ink.b-ink.r))) * (1.-smoothstep(.25,.48,ink.g));
base *= lerp(float3(1,1,1),float3(1.31,1.21,.87),silver);
// Break up the broad green surfaces with soft colour islands and pairs of brush strokes.
float grass = smoothstep(.07,.19, ink.g-ink.r) * smoothstep(.11,.27, ink.g-ink.b) * smoothstep(.76,.97,Nrm.z);
float2 p = float2(WorldPos.xy);
float wash = sin(p.x*.011 + sin(p.y*.02)) + sin(p.y*.016 - p.x*.008) + .45*sin(p.y*.049+p.x*.017);
float patch = smoothstep(.24,.58,wash);
patch = lerp(patch,.5,smoothstep(1850.,4600.,Dist));
float2 q = p / 74.;
float2 cell = floor(q);
float3 h = frac(cell.xyx*float3(.1031,.11369,.13787));
h += dot(h,h.yzx+19.19);
float2 seed = frac((h.xx+h.yz)*h.zy);
float2 d = (frac(q) - .23 - .54 * seed) * 74.;
float2 stroke = float2(abs(d.x) - 2.2 + .40 * d.y, d.y);
float fleck = (1.-smoothstep(.58,1.1,length(stroke*float2(.73,.24)))) * step(.56,seed.x);
base *= lerp(float3(1.,1.,1.),lerp(float3(.74,.90,1.68),float3(.94,1.,1.25),patch),grass);
base += grass*fleck*float3(.17,.18,.016);
// Coloured inner keyline. Reduce it for flat, receding surfaces.
float edge = 1.-smoothstep(.035,.19,saturate(dot(Nrm,EyeDir)));
base *= 1.-edge*.46*(1.-abs(Nrm.z));
return saturate(base*tint);
""", inputs+[('WorldPos',pos,''), ('Dist',node(mat,u.MaterialExpressionPixelDepth,-1130,830),'')])
    glow = custom(mat, 'Peach rim, sky bounce and enamel flecks', -610, 355, """
float3 L = normalize(float3(.38,-.61,.695));
float n = dot(Nrm,L);
float f = 1.-saturate(dot(Nrm,EyeDir));
float val = dot(Paint.rgb,float3(.26,.61,.13));
float rim = smoothstep(.58,.70,f) * (1.-smoothstep(.82,.98,f));
rim *= smoothstep(-.25,.5,n) * (1.-abs(Nrm.z)) * smoothstep(.015,.18,val);
float shine = 1.-smoothstep(.31,.66,Finish);
float glint = smoothstep(.965,.981,dot(Nrm, normalize(L + EyeDir))) * shine;
float3 bounce = Paint.rgb * lerp(float3(.23,.22,.255),float3(.07,.058,.045),smoothstep(.09,.28,n));
return bounce + rim * float3(.46,.36,.23) + glint * float3(.63,.54,.4);
""", inputs)
    assert mel.connect_material_property(albedo,'',mp.MP_BASE_COLOR)
    assert mel.connect_material_property(glow,'',mp.MP_EMISSIVE_COLOR)
    assert mel.connect_material_property(rgb,'A',mp.MP_ROUGHNESS)
    finish(mat)

def linework():
    name = 'PP_MeadowInk'
    path = folder+'/'+name
    if lib.does_asset_exist(path):
        mat = u.load_asset(path)
        mel.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    setp(mat, material_domain=u.MaterialDomain.MD_POST_PROCESS,
         blendable_location=u.BlendableLocation.BL_SCENE_COLOR_AFTER_DOF)
    src = node(mat, u.MaterialExpressionSceneTexture, -900, -80,
               scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    depth = node(mat, u.MaterialExpressionSceneTexture, -900, 205,
                 scene_texture_id=u.SceneTextureId.PPI_SCENE_DEPTH)
    line = custom(mat, 'Silhouette ink | fade into the valley', -445, 20, """
float2 uv = GetDefaultSceneTextureUV(Parameters, PPI_SceneDepth);
float2 stepUV = View.BufferSizeAndInvSize.zw * max(1., View.ViewSizeAndInvSize.y/680.);
float z = Centre.r;
float nearZ = z;
[unroll] for(int i=0; i<4; ++i)
{
    float2 axis = (i<2) ? float2(1,0) : float2(0,1);
    float2 tap = uv + axis * stepUV * ((i%2==0) ? 1. : -1.);
    nearZ = min(nearZ, SceneTextureLookup(ClampSceneTextureUV(tap, PPI_SceneDepth), PPI_SceneDepth, false).r);
}
float border = smoothstep(.024,.088,(z-nearZ)/max(nearZ,1.));
float fade = 1.-smoothstep(950.,3850.,nearZ);
float3 stroke = float3(.017,.014,.032) * View.PreExposure + SourceInk.rgb * .035;
return lerp(SourceInk.rgb, stroke, border * fade * .91);
""", [('SourceInk',src,''), ('Centre',depth,'')])
    assert mel.connect_material_property(line,'',mp.MP_EMISSIVE_COLOR)
    finish(mat)
    return mat

def relight(ink, world=None):
    if not world:
        world = u.EditorLoadingAndSavingUtils.load_map(level)
    assert world
    actors = {a.get_actor_label(): a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
    key = actors['Afternoon sun'].get_component_by_class(u.DirectionalLightComponent)
    fill = actors['Reflected daylight'].get_component_by_class(u.DirectionalLightComponent)
    setp(key,light_color=u.Color(255,235,201,255),intensity=4.55,light_source_angle=2.3,
         dynamic_shadow_distance_movable_light=14000.,dynamic_shadow_cascades=4)
    setp(fill,light_color=u.Color(219,231,255,255),intensity=1.62)
    sky = actors['Summer sky'].get_component_by_class(u.SkyAtmosphereComponent)
    setp(sky,sky_luminance_factor=u.LinearColor(.72,1.36,1.98,1.),aerial_pespective_view_distance_scale=.65)
    setp(actors['Sky fill'].get_component_by_class(u.SkyLightComponent),intensity=1.38)
    fog = actors['Valley mist'].get_component_by_class(u.ExponentialHeightFogComponent)
    setp(fog,fog_density=.021,fog_height_falloff=.12,start_distance=2450.,
         fog_inscattering_luminance=u.LinearColor(.38,.62,.98,1))
    pp = actors['Daylight']
    settings = pp.get_editor_property('settings')
    for key, value in dict(auto_exposure_min_brightness=1.,auto_exposure_max_brightness=1.,auto_exposure_bias=.03, motion_blur_amount=0.,bloom_intensity=.18,
                           vignette_intensity=.19, ambient_occlusion_intensity=.83,
                           color_saturation=u.Vector4(1.,1.,1.,1.06),
                           color_contrast=u.Vector4(1.,1.,1.,1.035)).items():
        settings.set_editor_property('override_'+key,True)
        settings.set_editor_property(key,value)
    pp.set_editor_property('settings',settings)
    pp.add_or_update_blendable(ink,1.)
    assert u.EditorLoadingAndSavingUtils.save_map(world,level)
    print('PAINT level OK',len(actors))

if __name__ == '__main__':
    surface()
    relight(linework())
