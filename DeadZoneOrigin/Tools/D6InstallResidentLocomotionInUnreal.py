"""DEAD ZONE D6 — safe importer + 1D locomotion Blend Space generator.

Run inside Unreal Editor 5.8 via Tools > Execute Python Script.
Input FBX files in SourceArt/RiggedTownResidents:
    Resident.fbx, Idle.fbx, Walk.fbx, Run.fbx
    Optional compatible meshes: Witch.fbx, Guard.fbx, Medic.fbx

Only import packs you are licensed to use. Existing, incompatible animation
assets are NOT force-retargeted. No internet downloads are performed.
"""
from pathlib import Path
import traceback
import unreal

ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SRC = ROOT / 'SourceArt' / 'RiggedTownResidents'
DEST = '/Game/Production/Characters'
ANIMS = {'A_TownIdle': 'Idle.fbx', 'A_TownWalk': 'Walk.fbx', 'A_TownRun': 'Run.fbx'}
VARIANTS = {'SK_TownWitch': 'Witch.fbx', 'SK_TownGuard': 'Guard.fbx', 'SK_TownMedic': 'Medic.fbx'}
BLEND_NAME = 'BS_TownLocomotion'


def log(message):
    unreal.log('[DEAD ZONE D6] ' + message)


def fail(message):
    unreal.log_error('[DEAD ZONE D6] ' + message)


def load(name):
    return unreal.EditorAssetLibrary.load_asset(f'{DEST}/{name}')


def import_fbx(asset_name, filename, skeleton=None, animation=False):
    file_path = SRC / filename
    if not file_path.is_file():
        log('Optional/source file missing: ' + str(file_path))
        return None
    if load(asset_name):
        log('Already imported, leaving untouched: ' + asset_name)
        return load(asset_name)
    options = unreal.FbxImportUI()
    options.set_editor_property('import_as_skeletal', True)
    is_anim = animation
    options.set_editor_property('import_mesh', not is_anim)
    options.set_editor_property('import_animations', is_anim)
    options.set_editor_property('mesh_type_to_import',
        unreal.FBXImportType.FBXIT_ANIMATION if is_anim else unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    if skeleton is not None:
        options.set_editor_property('skeleton', skeleton)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(file_path))
    task.set_editor_property('destination_path', DEST)
    task.set_editor_property('destination_name', asset_name)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', True)
    task.set_editor_property('replace_existing', False)
    task.set_editor_property('options', options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    obj = load(asset_name)
    if obj is None:
        # FBX sometimes exports an unexpected object name: rename ONLY
        # a newly imported object rather than accidentally replacing user work.
        for path in task.get_editor_property('imported_object_paths'):
            candidate = unreal.EditorAssetLibrary.load_asset(path)
            if candidate and unreal.EditorAssetLibrary.rename_asset(path, f'{DEST}/{asset_name}'):
                obj = load(asset_name)
                break
    if obj is None:
        fail('FBX import failed: ' + filename)
    else:
        log('Imported: ' + asset_name + ' / ' + obj.get_class().get_name())
    return obj


def validate(rig, clips):
    if not isinstance(rig, unreal.SkeletalMesh):
        fail('SK_TownResident is not a SkeletalMesh; no BlendSpace will be made')
        return None
    skeleton = rig.get_editor_property('skeleton')
    if not skeleton:
        fail('Skeletal mesh has no skeleton')
        return None
    for asset_name, clip in clips.items():
        if not isinstance(clip, unreal.AnimSequence):
            fail(asset_name + ' is missing or not an AnimSequence')
            return None
        if clip.get_editor_property('skeleton') != skeleton:
            fail(asset_name + ' uses another skeleton — retarget in Unreal first')
            return None
        try:
            if clip.get_play_length() <= 0.01:
                fail(asset_name + ' is empty')
                return None
        except AttributeError:
            # Some Python API builds expose sequence length differently.
            pass
    return skeleton


def make_blend_space(rig, clips, skeleton):
    existing = load(BLEND_NAME)
    if existing:
        if not isinstance(existing, unreal.BlendSpace1D):
            fail(BLEND_NAME + ' exists but is not a BlendSpace1D')
            return None
        if existing.get_editor_property('skeleton') != skeleton:
            fail(BLEND_NAME + ' uses another skeleton. Existing asset will not be overwritten.')
            return None
        samples = list(existing.get_editor_property('sample_data'))
        if len(samples) < 3:
            fail(BLEND_NAME + ' has fewer than three samples. Edit it in Unreal.')
            return None
        log('Validated existing BlendSpace: ' + BLEND_NAME)
        return existing

    factory = unreal.BlendSpaceFactory1D()
    factory.set_editor_property('target_skeleton', skeleton)
    factory.set_editor_property('preview_skeletal_mesh', rig)
    bs = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        BLEND_NAME, DEST, unreal.BlendSpace1D, factory)
    if not bs:
        fail('Could not create BlendSpace1D')
        return None
    try:
        params = list(bs.get_editor_property('blend_parameters'))
        if len(params) < 1:
            raise RuntimeError('Blend Space has no axis parameters')
        params[0] = unreal.BlendParameter(
            display_name='Speed', min=0.0, max=260.0, grid_num=5, snap_to_grid=False)
        bs.set_editor_property('blend_parameters', params)
        samples = [
            unreal.BlendSample(animation=clips['A_TownIdle'], sample_value=unreal.Vector(0.0,0.0,0.0), rate_scale=1.0),
            unreal.BlendSample(animation=clips['A_TownWalk'], sample_value=unreal.Vector(115.0,0.0,0.0), rate_scale=1.0),
            unreal.BlendSample(animation=clips['A_TownRun'], sample_value=unreal.Vector(245.0,0.0,0.0), rate_scale=1.0),
        ]
        bs.set_editor_property('sample_data', samples)
        if len(list(bs.get_editor_property('sample_data'))) != 3:
            raise RuntimeError('BlendSpace samples not committed')
        unreal.EditorAssetLibrary.save_loaded_asset(bs)
        log('Created BlendSpace with samples Idle=0, Walk=115, Run=245 cm/s.')
        return bs
    except Exception as exc:
        fail('BlendSpace setup failed, deleting only newly created empty asset: ' + str(exc))
        unreal.EditorAssetLibrary.delete_asset(f'{DEST}/{BLEND_NAME}')
        traceback.print_exc()
        return None


def run():
    unreal.EditorAssetLibrary.make_directory(DEST)
    rig = load('SK_TownResident') or import_fbx('SK_TownResident', 'Resident.fbx')
    if not isinstance(rig, unreal.SkeletalMesh):
        fail('Download a CC0 rigged character and put Resident.fbx into ' + str(SRC))
        return False
    skeleton = rig.get_editor_property('skeleton')
    clips = {}
    for asset_name, filename in ANIMS.items():
        clips[asset_name] = load(asset_name) or import_fbx(asset_name, filename, skeleton, animation=True)
    if validate(rig, clips) is None:
        return False
    for name, filename in VARIANTS.items():
        mesh = import_fbx(name, filename, skeleton, animation=False)
        if mesh and isinstance(mesh, unreal.SkeletalMesh):
            if mesh.get_editor_property('skeleton') != skeleton:
                unreal.log_warning('[DEAD ZONE D6] ' + name +
                    ' needs retargeting / reimport using SK_TownResident skeleton; ignored at runtime')
    bs = make_blend_space(rig, clips, skeleton)
    if bs:
        log('SUCCESS: Restart Play. Look for "D6 NPC ... BLEND SPACE" in Output Log.')
        return True
    fail('No valid BlendSpace made. D5 clip/fallback animation remains available.')
    return False


if __name__ == '__main__':
    run()
