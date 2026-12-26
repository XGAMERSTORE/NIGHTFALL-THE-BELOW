"""DEAD ZONE D7 - import 4 human meshes & matching idle/walk FBX animations.

Run inside Unreal Editor: Tools > Execute Python Script.
Prerequisite: D7_STAHNOUT_MODELY.bat (downloads verified CC0 GLB from tevy.dev,
converts them via Blender to FBX files under SourceArt/D7Characters/FBX).
Does NOT reimport/overwrite any existing project's named assets.
No Unreal compilation is performed by this importer.
"""
from pathlib import Path
import json
import traceback
import unreal

PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
FBX = PROJECT / 'SourceArt' / 'D7Characters' / 'FBX'
OUT = '/Game/Production/D7Characters'
KEYS = ('CasualWalker', 'Hiker', 'DogWalker', 'RoadWorker')


def log(message):
    unreal.log('[D7 PEOPLE] ' + str(message))


def error(message):
    unreal.log_error('[D7 PEOPLE] ' + str(message))


def load(name):
    return unreal.EditorAssetLibrary.load_asset(f'{OUT}/{name}')


def import_fbx(filename, name, expected_class, skeleton=None):
    path = FBX / filename
    if not path.is_file():
        error('Missing converted FBX: ' + str(path))
        return None
    existing = load(name)
    if existing:
        if isinstance(existing, expected_class):
            log('Exists: ' + name)
            return existing
        error('Name collision: ' + name + ' - existing asset has unexpected type')
        return None

    old_assets = set(unreal.EditorAssetLibrary.list_assets(OUT, recursive=True, include_folder=False))
    import_anim = (expected_class == unreal.AnimSequence)
    options = unreal.FbxImportUI()
    options.set_editor_property('import_as_skeletal', True)
    options.set_editor_property('import_mesh', not import_anim)
    options.set_editor_property('import_animations', import_anim)
    options.set_editor_property('mesh_type_to_import',
        unreal.FBXImportType.FBXIT_ANIMATION if import_anim else unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    if skeleton:
        options.set_editor_property('skeleton', skeleton)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(path))
    task.set_editor_property('destination_path', OUT)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', True)
    task.set_editor_property('replace_existing', False)
    task.set_editor_property('options', options)
    try:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    except Exception as exc:
        error('FBX import error for ' + name + ': ' + str(exc))
        return None

    obj = load(name)
    if isinstance(obj, expected_class):
        log('Imported: ' + name)
        return obj
    imported_paths = task.get_editor_property('imported_object_paths')
    new_assets = set(unreal.EditorAssetLibrary.list_assets(OUT, recursive=True, include_folder=False)) - old_assets
    # Some FBX importer versions append a prefix/suffix to the generated object.
    # Rename only a NEW asset of the correct type; never rename existing content.
    candidates = list(imported_paths or []) + sorted(new_assets)
    for candidate_path in dict.fromkeys(candidates):
        candidate = unreal.EditorAssetLibrary.load_asset(candidate_path)
        if isinstance(candidate, expected_class):
            if unreal.EditorAssetLibrary.rename_asset(candidate_path, f'{OUT}/{name}'):
                obj = load(name)
                if isinstance(obj, expected_class):
                    log('Imported and normalized: ' + name)
                    return obj
    error('No ' + expected_class.__name__ + ' generated from ' + filename +
          '; check FBX importer in Output Log')
    return None


def installed(key):
    rig = load('SK_D7_' + key)
    idle = load('A_D7_' + key + '_Idle')
    walk = load('A_D7_' + key + '_Walk')
    if not isinstance(rig, unreal.SkeletalMesh):
        return False, 'SkeletalMesh missing'
    if not isinstance(idle, unreal.AnimSequence) or not isinstance(walk, unreal.AnimSequence):
        return False, 'idle/walk AnimSequence missing'
    skel = rig.get_editor_property('skeleton')
    if not skel or skel != idle.get_editor_property('skeleton') or skel != walk.get_editor_property('skeleton'):
        return False, 'skeleton mismatch (do not show T-pose)'
    return True, 'mesh+idle+walk OK'


def run():
    log('Input FBX folder: ' + str(FBX))
    if not FBX.is_dir():
        error('First run D7_STAHNOUT_MODELY.bat from the HorrorGame folder.')
        return False
    unreal.EditorAssetLibrary.make_directory(OUT)
    report = {}
    for key in KEYS:
        base = 'SK_D7_' + key
        try:
            rig = load(base) or import_fbx(key+'.fbx',base,unreal.SkeletalMesh)
            if not isinstance(rig, unreal.SkeletalMesh):
                report[key] = 'FAILED: mesh'
                continue
            skel = rig.get_editor_property('skeleton')
            if not skel:
                report[key] = 'FAILED: missing Skeleton'
                continue
            for anim_name in ('Idle','Walk'):
                name = 'A_D7_' + key + '_' + anim_name
                if not load(name):
                    import_fbx(key+'_'+anim_name+'.fbx',name,unreal.AnimSequence,skel)
            ok, text = installed(key)
            report[key] = 'READY' if ok else 'FAILED: ' + text
            log(key + ' => ' + report[key])
        except Exception as exc:
            report[key] = 'FAILED: ' + str(exc)
            error(key + ': ' + str(exc))
            traceback.print_exc()
    output = PROJECT / 'Saved' / 'D7_Character_Import_Report.json'
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    log('Saved verification: ' + str(output))
    if all(v=='READY' for v in report.values()) and len(report)==len(KEYS):
        log('SUCCESS: 4 different real-character skeletal rigs imported. Restart Play.')
        return True
    error('IMPORT PARTIAL / FAILED. Fix reported issues before expecting new characters in game.')
    return False


if __name__ == '__main__':
    run()
