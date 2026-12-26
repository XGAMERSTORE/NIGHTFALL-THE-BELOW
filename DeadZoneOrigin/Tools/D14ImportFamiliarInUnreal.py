"""D14: import original familiar skeletal mesh and compatible clips without overwriting existing assets."""
from pathlib import Path
import unreal

SRC=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))/'SourceArt'/'D14Familiar'
DEST='/Game/Production/Characters/Familiar'
FILES={'SK_Familiar':'Familiar.fbx','A_FamiliarIdle':'Familiar_Idle.fbx','A_FamiliarWalk':'Familiar_Walk.fbx'}

def log(msg): unreal.log('[D14 FAMILIAR] '+msg)
def fail(msg): unreal.log_error('[D14 FAMILIAR] '+msg)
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
    rig=import_one('SK_Familiar',SRC/FILES['SK_Familiar'])
    if not isinstance(rig,unreal.SkeletalMesh):return False
    skeleton=rig.get_editor_property('skeleton')
    if not skeleton: fail('Rig has no skeleton');return False
    idle=import_one('A_FamiliarIdle',SRC/FILES['A_FamiliarIdle'],skeleton)
    walk=import_one('A_FamiliarWalk',SRC/FILES['A_FamiliarWalk'],skeleton)
    if not (isinstance(idle,unreal.AnimSequence) and isinstance(walk,unreal.AnimSequence)):
        fail('Missing idle/walk animation');return False
    if idle.get_editor_property('skeleton')!=skeleton or walk.get_editor_property('skeleton')!=skeleton:
        fail('Different skeletons: cannot activate cinematic model');return False
    log('READY: original familiar mesh + Idle + Walk; restart Play.')
    return True
if __name__=='__main__':run()
