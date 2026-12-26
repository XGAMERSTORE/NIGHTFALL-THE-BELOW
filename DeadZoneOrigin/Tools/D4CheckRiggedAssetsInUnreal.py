"""Check actual imported Unreal Editor assets before claiming D4 skeletal animation is active."""
import unreal
D = '/Game/Production/Characters'
assets = {
    'mesh': unreal.EditorAssetLibrary.load_asset(D+'/SK_TownResident'),
    'idle': unreal.EditorAssetLibrary.load_asset(D+'/A_TownIdle'),
    'walk': unreal.EditorAssetLibrary.load_asset(D+'/A_TownWalk'),
    'run': unreal.EditorAssetLibrary.load_asset(D+'/A_TownRun'),
}
missing = [k for k, v in assets.items() if v is None]
if missing:
    unreal.log_warning('[D4] Skeletal animation not ready; missing '+', '.join(missing)+
                       '. Jointed NPC meshes remain enabled.')
else:
    rig=assets['mesh']
    if not isinstance(rig,unreal.SkeletalMesh):
        unreal.log_error('[D4] SK_TownResident is not SkeletalMesh!')
    elif any(not isinstance(assets[k],unreal.AnimSequence) for k in ('idle','walk','run')):
        unreal.log_error('[D4] A_TownIdle / Walk / Run must all be AnimSequence.')
    else:
        skeleton=rig.get_editor_property('skeleton')
        match=all(assets[k].get_editor_property('skeleton')==skeleton
                  for k in ('idle','walk','run'))
        if match:
            unreal.log('[D4] RIG READY: skeletal NPCs will play true idle/walk/run on next Play.')
        else:
            unreal.log_error('[D4] Skeleton mismatch: retarget animations to the SK_TownResident skeleton.')
