import unreal as u
from pathlib import Path
tools=u.AssetToolsHelpers.get_asset_tools()
for i in range(2):
    name=f'T_Refuse{i}'
    path=Path(__file__).resolve().parent/'References'/(name+'.png')
    job=u.AssetImportTask()
    job.filename=str(path)
    job.destination_path='/Game/Meadow'
    job.automated=True
    job.replace_existing=True
    job.save=True
    tools.import_asset_tasks([job])
    assert u.load_asset('/Game/Meadow/'+name)