"""World-space landfill strata and cloudy daylight for the lip of the pit."""
import unreal as u
from style_meadow import lib,mel,mp,folder,setp,node,custom,finish

def mat(name):
    if lib.does_asset_exist(folder+'/'+name):
        m=u.load_asset(folder+'/'+name)
        mel.delete_all_material_expressions(m)
    else:m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    return m

def waste():
    m=mat('M_Heap')
    setp(m,two_sided=True)
    paint=node(m,u.MaterialExpressionVertexColor,-1230,0)
    pos=node(m,u.MaterialExpressionWorldPosition,-1230,240)
    norm=node(m,u.MaterialExpressionPixelNormalWS,-1230,390)
    photos=[node(m,u.MaterialExpressionTextureObject,-1200,564+180*i,texture=u.load_asset(folder+'/T_Refuse'+str(i))) for i in range(2)]
    base=[('Ink',paint,''),('Grade',paint,'A'),('WS',pos,''),('N',norm,''),('Rag',photos[0],''),('Spoil',photos[1],'')]
    # Mirror repeated samples inside the ground regions, leaving out the horizon.
    albedo=custom(m,'Crushed scrap, film and compacted soil',-625,-197,"""
float3 p=float3(WS);
float3 an=abs(N);
float2 q=an.z>.6?p.xy:(an.x>an.y?p.yz:p.xz);
float2 uv=float2(.82*q.x-.54*q.y,.54*q.x+.82*q.y);
float2 t1=abs(frac(q/float2(2960,1240))*2.-1.)*float2(.95,.45)+float2(.025,.52);
float2 t2=abs(frac(uv/float2(3460,1580))*2.-1.)*float2(.94,.56)+float2(.03,.40);
float3 trash=Texture2DSample(Rag,RagSampler,t1).rgb;
float3 metal=Texture2DSample(Spoil,SpoilSampler,t2).rgb;
float w=saturate(.48+.44*sin(dot(p,float3(.005,.003,.002)))+.31*sin(uv.x*.02+uv.y*.009));
float3 dirt=lerp(trash,metal,w);
float l=dot(dirt,float3(.29,.57,.14));
float band=step(.946,Grade);
float aisle=0.;
if (p.z>10400. && p.y<-9800. && p.x<-20000.) aisle=1.-smoothstep(125.,508.,abs(p.x+24520.));
if (p.x>31300. && p.x<35000.) aisle=1.-smoothstep(272.,594.,abs(p.y));
float3 earth=lerp(dirt,l*float3(1.,.92,.81),.33)*.76+Ink.rgb*.22;
float3 soil=Ink.rgb*(.35+.72*min(1.,l*1.5)) + dirt*.085;
float3 fragments=Ink.rgb*float3(.69,.72,.71)*(.64+.58*sqrt(l));
float3 color=lerp(fragments,lerp(earth,soil,aisle),band);
return color;
""",base)
    rough=node(m,u.MaterialExpressionConstant,-220,355,r=.79)
    if not mel.connect_material_property(albedo,'',mp.MP_BASE_COLOR):raise RuntimeError('albedo')
    assert mel.connect_material_property(rough,'',mp.MP_ROUGHNESS)
    finish(m)
    return m
def sky():
    m=mat('M_StormLid')
    setp(m,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True)
    eye=node(m,u.MaterialExpressionCameraVectorWS,-660,0)
    pattern=custom(m,'Flat winter light',-390,0,"""
float3 d=-V;
float2 s=d.xy/(.17+abs(d.z));
float n=0., a=.5;
for(int i=0;i<6;i++) {
    float2 cell=floor(s);
    float2 f=frac(s); f=f*f*(3.-2.*f);
    float4 x=dot(cell,float2(53.,111.))+float4(0,53,111,164);
    float4 k=frac(sin(x)*3236.23);
    n+=a*lerp(lerp(k.x,k.y,f.x),lerp(k.z,k.w,f.x),f.y);
    s=float2(s.x*1.67+s.y*1.31,-s.x*1.31+s.y*1.67); a*=.52;
}
float haze=pow(1.-saturate(d.z),4.);
float3 z=lerp(float3(.124,.148,.162),float3(.46,.487,.481),haze);
return z*(.55+.78*n)+float3(.18,.131,.078)*pow(saturate(dot(d,normalize(float3(-.55,-.7,.31)))),8.);
""",[('V',eye,'')])
    assert mel.connect_material_property(pattern,'',mp.MP_EMISSIVE_COLOR)
    finish(m)
    return m