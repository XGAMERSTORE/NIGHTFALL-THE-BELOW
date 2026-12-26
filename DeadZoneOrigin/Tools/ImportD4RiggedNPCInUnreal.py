"""DEAD ZONE D4: optional user-supplied FBX skeletal mesh/animation importer.

Run in Unreal Editor 5.8, Tools > Execute Python Script.
This script DOES NOT download copyrighted/3rd-party files on your behalf.
Put compatible Resident.fbx, Idle.fbx, Walk.fbx and Run.fbx
in SourceArt/RiggedTownResidents. FBXs must use the SAME skeleton.
See README_D4_CZ.md for CC0 source recommendations and retargeting instructions.
"""
from pathlib import Path
import unreal

ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SRC = ROOT / 'SourceArt' / 'RiggedTownResidents'
DEST = '/Game/Production/Characters'
REQUIRED = ('Resident.fbx', 'Idle.fbx', 'Walk.fbx', 'Run.fbx')
PATHS = {
    'Resident.fbx': 'SK_TownResident',
    'Idle.fbx': 'A_TownIdle',
    'Walk.fbx': 'A_TownWalk',
    'Run.fbx': 'A_TownRun',
}

def log(message):
    unreal.log('[DEAD ZONE D4] ' + message)

def import_one(filename, asset_name, animation=False, skeleton=None):
    path = SRC / filename
    fb = unreal.FbxImportUI()
    fb.set_editor_property('import_as_skeletal', True)
    fb.set_editor_property('import_mesh', not animation)
    fb.set_editor_property('import_animations', animation)
    fb.set_editor_property(
        'mesh_type_to_import',
        unreal.FBXImportType.FBXIT_ANIMATION if animation
        else unreal.FBXImportType.FBXIT_SKELETAL_MESH,
    )
    if skeleton is not None:
        fb.set_editor_property('skeleton', skeleton)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(path))
    task.set_editor_property('destination_path', DEST)
    task.set_editor_property('destination_name', asset_name)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', True)
    task.set_editor_property('replace_existing', False)
    task.set_editor_property('options', fb)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    expected = f'{DEST}/{asset_name}'
    obj = unreal.EditorAssetLibrary.load_asset(expected)
    if not obj:
        for imported_path in task.get_editor_property('imported_object_paths'):
            imported = unreal.EditorAssetLibrary.load_asset(imported_path)
            if imported and unreal.EditorAssetLibrary.rename_asset(imported_path, expected):
                obj = unreal.EditorAssetLibrary.load_asset(expected)
                break
    if obj:
        log(f'Ready: {expected} ({obj.get_class().get_name()})')
    else:
        unreal.log_error('[DEAD ZONE D4] Import failed: ' + filename)
    return obj

missing = [name for name in REQUIRED if not (SRC / name).is_file()]
if missing:
    unreal.log_warning('[DEAD ZONE D4] No matching user-supplied FBX set. Missing: '
                       + ', '.join(missing) + '. Leaving jointed fallback NPCs active.')
else:
    unreal.EditorAssetLibrary.make_directory(DEST)
    sk = unreal.EditorAssetLibrary.load_asset(f'{DEST}/SK_TownResident')
    if not isinstance(sk, unreal.SkeletalMesh):
        sk = import_one('Resident.fbx', PATHS['Resident.fbx'])
    if not isinstance(sk, unreal.SkeletalMesh):
        unreal.log_error('[DEAD ZONE D4] Resident.fbx did not import as a SkeletalMesh.')
    else:
        skeleton = sk.get_editor_property('skeleton')
        for filename in REQUIRED[1:]:
            name = PATHS[filename]
            if not unreal.EditorAssetLibrary.load_asset(f'{DEST}/{name}'):
                import_one(filename, name, True, skeleton)
        check_path = ROOT / 'Tools' / 'D4CheckRiggedAssetsInUnreal.py'
        if check_path.is_file():
            exec(compile(check_path.read_text(encoding='utf-8'), str(check_path), 'exec'),
                 {'__name__': '__dz_check_rig__'})
        log('Restart Play to load skeletal residents. If skeletons differ, retarget clips in Unreal.')
