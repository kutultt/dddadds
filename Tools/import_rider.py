"""UE Python commandlet. Run after rider.py and import_meadow.py."""
from pathlib import Path
import os
import unreal as u

lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
src = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'MeadowArt'
folder = '/Game/Meadow/Rider'
lib.make_directory(folder)
material = u.load_asset('/Game/Meadow/M_Painted')
material.set_editor_property('used_with_skeletal_mesh',True)
lib.save_loaded_asset(material)
picnic = bool(os.environ.get('PICNIC_RIDER'))
skeleton = u.load_asset(folder+'/SK_Pip_Skeleton') if picnic else None
names = ['SK_Sugar'] if picnic else ['SK_Pip','SK_Sugar','SK_Cap','SK_Coat','SK_Breeches']
for name in names:
    path = folder+'/'+name
    pipeline = u.InterchangeGenericAssetsPipeline()
    pipeline.mesh_pipeline.set_editor_property('create_physics_asset',False)
    pipeline.mesh_pipeline.set_editor_property('build_nanite',False)
    pipeline.animation_pipeline.set_editor_property('import_animations',False)
    pipeline.material_pipeline.set_editor_property('import_materials',False)
    if skeleton:
        pipeline.common_skeletal_meshes_and_animations_properties.set_editor_property('skeleton',skeleton)
    opts = u.InterchangePipelineStackOverride()
    opts.add_pipeline(pipeline)
    task = u.AssetImportTask()
    task.options = opts
    task.filename = str(src/(name+'.fbx'))
    task.destination_path = folder
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    print('RIDER imported',task.imported_object_paths)
    mesh = u.load_asset(path)
    assert isinstance(mesh,u.SkeletalMesh),name
    if not skeleton:
        skeleton = mesh.get_editor_property('skeleton')
    assert mesh.get_editor_property('skeleton') == skeleton
    # Iterating the Unreal array yields copies of SkeletalMaterial. Put those
    # copies back into a new array so the slot assignments are serialized.
    slots = list(mesh.get_editor_property('materials'))
    for slot in slots:
        slot.set_editor_property('material_interface',material)
    mesh.set_editor_property('materials',slots)
    assert slots and all(slot.get_editor_property('material_interface') == material
                         for slot in mesh.get_editor_property('materials')), name
    assert lib.save_loaded_asset(mesh,False), name
    print('RIDER mesh',mesh.get_name(),mesh.get_bounds(),len(slots))
print('RIDER OK')
