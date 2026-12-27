"""Shared enamel on puzzle props, with unpainted edges and worn timber."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import unreal as u
from style_meadow import lib,mel,mp,folder,node,custom,finish
from pit_weather import wear,scalar


def repaint():
    path=folder+'/M_Salvage'
    if lib.does_asset_exist(path):
        mat=u.load_asset(path)
        mel.delete_all_material_expressions(mat)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Salvage',folder,u.Material,u.MaterialFactoryNew())
    paint=node(mat,u.MaterialExpressionVectorParameter,-1680,0,parameter_name='Paint',default_value=u.LinearColor(.23,.24,.26,1))
    light=node(mat,u.MaterialExpressionScalarParameter,-1680,200,parameter_name='Light',default_value=.05)
    pos=node(mat,u.MaterialExpressionWorldPosition,-1680,440)
    noise,uv=wear(mat,paint,pos,moving=True)
    # Active lights, the teal sluice and wood all have their own finishes.
    # Identity follows the existing C++ tint palette so no additional MIDs are needed.
    mask=custom(mat,'Worn edges, timber and flooded channel',-890,-240,"""
float2 border=min(frac(UV),1.-frac(UV));
float d=min(border.x,border.y);
float chip=(1.-smoothstep(.001,.023,d))*smoothstep(.36,.63,Wear.x+.16*(Wear.z-.5));
float timber=1.-smoothstep(.012,.042,min(distance(Ink.rgb,float3(.258,.084,.034)),
    min(distance(Ink.rgb,float3(.69,.319,.061)),distance(Ink.rgb,float3(.141,.038,.019)))));
float sluice=1.-smoothstep(.001,.005,distance(Ink.rgb,float3(.00518,.02732,.03190)));
return float3(chip,timber,sluice);
""",[('Ink',paint,''),('UV',uv,''),('Wear',noise,'')])
    surface=[('Ink',paint,''),('Wear',noise,''),('Coat',mask,''),('Bulb',light,'')]
    base=custom(mat,'Mottled enamel and bare iron',-530,-210,"""
float signal=smoothstep(.17,.5,Bulb);
float3 shade=Ink.rgb*(.468+.78*Wear.x+.137*(Wear.z-.5));
float3 oxide=lerp(float3(.063,.019,.008),float3(.31,.129,.053),Wear.z);
shade=lerp(shade,oxide,.63*Wear.y);
shade=lerp(shade,float3(.246,.237,.211),.67*Coat.x);
float3 timber=Ink.rgb*(.34+.89*Wear.x+.59*(Wear.z-.5)+.12*Coat.x);
shade=lerp(shade,timber,Coat.y);
return lerp(shade,Ink.rgb*.87,max(signal,Coat.z));
""",surface)
    gloss=scalar(mat,'Glaze and tarnish',-400,320,"""
float rough=.415+.27*(Wear.x-.5)+.225*Wear.y-.118*Coat.x;
rough=lerp(rough,.63+.26*(Wear.z-.5),Coat.y);
return lerp(clamp(rough,.25,.88),.265+.05*Wear.x,Coat.z);
""",[('Wear',noise,''),('Coat',mask,'')])
    metal=scalar(mat,'Exposed metal under paint',-365,553,"""
return (.075+.54*Coat.x)*(1.-Wear.y)*(1.-Coat.y)*(1.-Coat.z);
""",[('Wear',noise,''),('Coat',mask,'')])
    glow=custom(mat,'Reflected light and readable indicators',-466,83,"""
float3 aged=Shade*(Bulb+.023)+float3(.0021,.0027,.0035)*(.57+Wear.x);
return lerp(aged,Ink.rgb*Bulb,smoothstep(.135,.35,Bulb));
""",[('Ink',paint,''),('Bulb',light,''),('Shade',base,''),('Wear',noise,'')])
    for src,prop in [(base,mp.MP_BASE_COLOR),(glow,mp.MP_EMISSIVE_COLOR),(gloss,mp.MP_ROUGHNESS),(metal,mp.MP_METALLIC)]:
        assert mel.connect_material_property(src,'',prop)
    finish(mat)
    return mat


if __name__=='__main__':
    repaint()
