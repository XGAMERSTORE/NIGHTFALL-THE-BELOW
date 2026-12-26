"""Unreal Editor -> Tools -> Execute Python Script: audit D7 character assets."""
from pathlib import Path
import json
import unreal

PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
BASE = '/Game/Production/D7Characters/'
KEYS = ['CasualWalker','Hiker','DogWalker','RoadWorker']

def load(name):
    return unreal.EditorAssetLibrary.load_asset(BASE+name)

report = {}
for key in KEYS:
    mesh = load('SK_D7_'+key)
    idle = load('A_D7_'+key+'_Idle')
    walk = load('A_D7_'+key+'_Walk')
    rig_ok = isinstance(mesh,unreal.SkeletalMesh)
    clips_ok = isinstance(idle,unreal.AnimSequence) and isinstance(walk,unreal.AnimSequence)
    skeleton_ok = bool(rig_ok and clips_ok and mesh.get_editor_property('skeleton') and
        mesh.get_editor_property('skeleton')==idle.get_editor_property('skeleton') and
        mesh.get_editor_property('skeleton')==walk.get_editor_property('skeleton'))
    report[key]={'mesh':rig_ok,'clips':clips_ok,'skeleton_compatible':skeleton_ok}
    (unreal.log if skeleton_ok else unreal.log_error)(
        '[D7 CHECK] '+key+' '+('READY' if skeleton_ok else 'MISSING / INCOMPATIBLE'))
output=PROJECT/'Saved'/'D7_Character_Check.json'
output.parent.mkdir(parents=True,exist_ok=True)
output.write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('[D7 CHECK] Saved: '+str(output))
