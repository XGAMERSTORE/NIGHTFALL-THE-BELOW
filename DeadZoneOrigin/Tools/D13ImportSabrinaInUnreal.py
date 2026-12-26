"""D13 — import rig with secondary hair/coat motion and blink into a NEW folder.

Place files in <project>/SourceArt/D10Sabrina:
    Sabrina.fbx, Sabrina_Idle.fbx, Sabrina_Walk.fbx
Use the SAME skeleton for all three files. This is a safe, optional import:
never replace existing assets or claim a generated portrait is a 3D model.
Run inside Unreal Editor: Tools > Execute Python Script. D13 uses a new package folder; existing D12 assets remain untouched.
"""
from pathlib import Path
import unreal

SRC=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))/'SourceArt'/'D10Sabrina'
DEST='/Game/Production/Characters/SabrinaD13'
FILES={'SK_Sabrina':'Sabrina.fbx','A_SabrinaIdle':'Sabrina_Idle.fbx','A_SabrinaWalk':'Sabrina_Walk.fbx'}

def log(msg): unreal.log('[D13 SABRINA] '+msg)
def fail(msg): unreal.log_error('[D13 SABRINA] '+msg)
def load(key): return unreal.EditorAssetLibrary.load_asset(DEST+'/'+key)

def import_one(name, file, skeleton=None):
    is_anim=name.startswith('A_')
    expected=unreal.AnimSequence if is_anim else unreal.SkeletalMesh
    existing=load(name)
    if existing:
        if isinstance(existing,expected):
            log(name+' exists; leaving unchanged')
            return existing
        fail(name+' exists but has wrong type')
        return None
    if not file.exists():
        fail('Missing: '+str(file));return None
    opts=unreal.FbxImportUI()
    opts.set_editor_property('import_as_skeletal',True)
    opts.set_editor_property('import_mesh',not is_anim)
    opts.set_editor_property('import_animations',is_anim)
    opts.set_editor_property('mesh_type_to_import',unreal.FBXImportType.FBXIT_ANIMATION if is_anim else unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    if skeleton: opts.set_editor_property('skeleton',skeleton)
    task=unreal.AssetImportTask()
    task.set_editor_property('filename',str(file))
    task.set_editor_property('destination_path',DEST)
    task.set_editor_property('destination_name',name)
    task.set_editor_property('automated',True)
    task.set_editor_property('save',True)
    task.set_editor_property('replace_existing',False)
    task.set_editor_property('options',opts)
    before=set(unreal.EditorAssetLibrary.list_assets(DEST,recursive=True,include_folder=False))
    try: unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    except Exception as exc:
        fail(name+' import failed: '+str(exc));return None
    obj=load(name)
    if isinstance(obj,expected):return obj
    imported=list(task.get_editor_property('imported_object_paths') or [])
    new=set(unreal.EditorAssetLibrary.list_assets(DEST,recursive=True,include_folder=False))-before
    for path in dict.fromkeys(imported+sorted(new)):
        candidate=unreal.EditorAssetLibrary.load_asset(path)
        if isinstance(candidate,expected) and unreal.EditorAssetLibrary.rename_asset(path,DEST+'/'+name):
            return load(name)
    fail(name+' not imported. Inspect Output Log.');return None

def run():
    unreal.EditorAssetLibrary.make_directory(DEST)
    rig=import_one('SK_Sabrina',SRC/FILES['SK_Sabrina'])
    if not isinstance(rig,unreal.SkeletalMesh):return False
    skeleton=rig.get_editor_property('skeleton')
    if not skeleton: fail('Rig has no skeleton');return False
    idle=import_one('A_SabrinaIdle',SRC/FILES['A_SabrinaIdle'],skeleton)
    walk=import_one('A_SabrinaWalk',SRC/FILES['A_SabrinaWalk'],skeleton)
    if not (isinstance(idle,unreal.AnimSequence) and isinstance(walk,unreal.AnimSequence)):
        fail('Missing idle/walk animation');return False
    if idle.get_editor_property('skeleton')!=skeleton or walk.get_editor_property('skeleton')!=skeleton:
        fail('Different skeletons: cannot activate cinematic model');return False
    casting=import_one('A_SabrinaCast',SRC/'Sabrina_Cast.fbx',skeleton)
    if not isinstance(casting,unreal.AnimSequence) or casting.get_editor_property('skeleton')!=skeleton:
        fail('Casting animation missing/incompatible; original D12 may continue.')
        return False
    log('READY: D13 Sabrina mesh + Idle + Walk + Cast; restart Play.')
    return True
if __name__=='__main__':run()
