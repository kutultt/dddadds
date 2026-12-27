"""UE editor Python commandlet. Import the meshes exported by rider.py and valley.py."""
from pathlib import Path
import os
import unreal as u

folder='/Game/Meadow'
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'MeadowArt'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
lib.make_directory(folder)
mel=u.MaterialEditingLibrary
path=folder+'/M_Painted'
if not lib.does_asset_exist(path):
    material=tools.create_asset('M_Painted',folder,u.Material,u.MaterialFactoryNew())
    color=mel.create_material_expression(material,u.MaterialExpressionVertexColor,-350,100)
    assert mel.connect_material_property(color,'',u.MaterialProperty.MP_BASE_COLOR)
    assert mel.connect_material_property(color,'A',u.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    lib.save_loaded_asset(material)
else:
    material=u.load_asset(path)
selected=os.environ.get('MEADOW_MESHES','').split()
for f in sorted(src.glob('SM_*.fbx')):
    if selected and f.stem not in selected: continue
    path=folder+'/'+f.stem
    task=u.AssetImportTask()
    task.filename=str(f)
    task.destination_path=folder
    task.destination_name=f.stem
    task.automated=True
    task.replace_existing=True
    task.save=True
    tools.import_asset_tasks([task])
    mesh=u.load_asset(path)
    assert mesh,task.imported_object_paths
    mesh.set_material(0,material)
    # SM5 uses Nanite fallback meshes. Preserve the small facial details,
    # whiskers, wheel holes and individual trees on this rendering path.
    opts=mesh.get_editor_property('nanite_settings')
    opts.set_editor_property('enabled',False)
    opts.set_editor_property('fallback_relative_error',0.)
    mesh.set_editor_property('nanite_settings',opts)
    lib.save_loaded_asset(mesh,False)
    b=mesh.get_bounding_box()
    print("MEADOW",path,b.min,b.max)
print('MEADOW IMPORT OK')
