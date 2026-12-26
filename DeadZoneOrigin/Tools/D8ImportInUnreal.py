"""D8 Unreal Editor: import licensed zombie rigs and their animation clips.
Run from Tools > Execute Python Script AFTER D8_STAHNOUT_ZOMBIE.bat.
A mesh is used by C++ only if idle, walk, attack, death share the same Skeleton.
"""
import json
from pathlib import Path
import unreal

PROJECT=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SOURCE=PROJECT/'SourceArt'/'D8Zombies'/'FBX'
TARGET='/Game/Production/D8Characters'
KEYS=('Walker','Woman','Runner','Brute','Nurse','Soldier')
ESSENTIAL=('Idle','Walk','Attack','Death')
OPTIONAL=('Run','Hit')

def log(text):unreal.log('[D8 ZOMBIES] '+str(text))
def error(text):unreal.log_error('[D8 ZOMBIES] '+str(text))
def load(name):return unreal.EditorAssetLibrary.load_asset(TARGET+'/'+name)

def import_fbx(filename,name,expected_type,skeleton=None):
    current=load(name)
    if current:
        if isinstance(current,expected_type):return current
        error('Wrong existing asset type: '+name)
        return None
    source=SOURCE/filename
    if not source.is_file():
        error('Missing '+str(source))
        return None
    old=set(unreal.EditorAssetLibrary.list_assets(TARGET,recursive=True,include_folder=False))
    task=unreal.AssetImportTask()
    task.set_editor_property('filename',str(source))
    task.set_editor_property('destination_path',TARGET)
    task.set_editor_property('destination_name',name)
    task.set_editor_property('automated',True)
    task.set_editor_property('save',True)
    task.set_editor_property('replace_existing',False)
    opts=unreal.FbxImportUI()
    is_animation=(expected_type==unreal.AnimSequence)
    opts.set_editor_property('import_as_skeletal',True)
    opts.set_editor_property('import_mesh',not is_animation)
    opts.set_editor_property('import_animations',is_animation)
    opts.set_editor_property('mesh_type_to_import',
        unreal.FBXImportType.FBXIT_ANIMATION if is_animation else unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    if skeleton:opts.set_editor_property('skeleton',skeleton)
    task.set_editor_property('options',opts)
    try:unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    except Exception as exc:
        error('FBX failed: '+name+': '+str(exc))
        return None
    obj=load(name)
    if isinstance(obj,expected_type):return obj
    new=set(unreal.EditorAssetLibrary.list_assets(TARGET,recursive=True,include_folder=False))-old
    candidates=list(task.get_editor_property('imported_object_paths') or [])+sorted(new)
    for path in dict.fromkeys(candidates):
        obj=unreal.EditorAssetLibrary.load_asset(path)
        if isinstance(obj,expected_type) and unreal.EditorAssetLibrary.rename_asset(path,TARGET+'/'+name):
            return load(name)
    error('Imported FBX but cannot find '+name+'; inspect Output Log')
    return None

def verify(key):
    rig=load('SK_D8_'+key)
    if not isinstance(rig,unreal.SkeletalMesh):return False,'mesh missing'
    skeleton=rig.get_editor_property('skeleton')
    if not skeleton:return False,'mesh has no Skeleton'
    for a in ESSENTIAL:
        clip=load('A_D8_'+key+'_'+a)
        if not isinstance(clip,unreal.AnimSequence):return False,'missing '+a
        if clip.get_editor_property('skeleton')!=skeleton:return False,'different Skeleton: '+a
    return True,'rig+idle+walk+attack+death validated'

def run():
    unreal.EditorAssetLibrary.make_directory(TARGET)
    report={}
    if not SOURCE.exists():
        error('First run D8_STAHNOUT_ZOMBIE.bat outside Unreal. Missing '+str(SOURCE))
        return False
    for key in KEYS:
        try:
            rig=import_fbx(key+'.fbx','SK_D8_'+key,unreal.SkeletalMesh)
            if not isinstance(rig,unreal.SkeletalMesh):
                report[key]='FAILED: mesh';continue
            skel=rig.get_editor_property('skeleton')
            if not skel:
                report[key]='FAILED: no skeleton';continue
            for animation in (*ESSENTIAL,*OPTIONAL):
                filename=key+'_'+animation+'.fbx'
                if (SOURCE/filename).is_file():
                    import_fbx(filename,'A_D8_'+key+'_'+animation,unreal.AnimSequence,skel)
            good,reason=verify(key)
            report[key]='READY' if good else 'FAILED: '+reason
            log(key+': '+report[key])
        except Exception as exc:
            error(key+': '+str(exc))
            report[key]='FAILED: '+str(exc)
    destination=PROJECT/'Saved'/'D8_Character_Import_Report.json'
    destination.parent.mkdir(parents=True,exist_ok=True)
    destination.write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf8')
    log('Report: '+str(destination))
    ready=sum(status=='READY' for status in report.values())
    log(str(ready)+'/'+str(len(KEYS))+' models ready')
    return ready==len(KEYS)

if __name__=='__main__':run()
