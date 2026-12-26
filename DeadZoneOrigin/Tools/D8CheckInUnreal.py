"""Check what the D8 game will load; does not pretend import is complete."""
import unreal
ROOT='/Game/Production/D8Characters/'
D7='/Game/Production/D7Characters/'
keys=('Walker','Woman','Runner','Brute','Nurse','Soldier')

def asset(path):return unreal.EditorAssetLibrary.load_asset(path)
ready=0
for key in keys:
    rig=asset(ROOT+'SK_D8_'+key)
    skel=rig.get_editor_property('skeleton') if isinstance(rig,unreal.SkeletalMesh) else None
    ok=bool(skel)
    for a in ('Idle','Walk','Attack','Death'):
        clip=asset(ROOT+'A_D8_'+key+'_'+a)
        ok=ok and isinstance(clip,unreal.AnimSequence) and clip.get_editor_property('skeleton')==skel
    if ok:ready+=1
    unreal.log('[D8 AUDIT] '+key+': '+('READY' if ok else 'MISSING / WRONG SKELETON'))
player=asset(D7+'SK_D7_Hiker')
idle=asset(D7+'A_D7_Hiker_Idle')
walk=asset(D7+'A_D7_Hiker_Walk')
player_ready=isinstance(player,unreal.SkeletalMesh) and isinstance(idle,unreal.AnimSequence) and isinstance(walk,unreal.AnimSequence) and bool(player.get_editor_property('skeleton')) and all(a.get_editor_property('skeleton')==player.get_editor_property('skeleton') for a in (idle,walk))
unreal.log('[D8 AUDIT] Player D7 Hiker: '+('READY' if player_ready else 'NOT IMPORTED - fallback silhouette'))
unreal.log(f'[D8 AUDIT] {ready}/6 zombie meshes ready')
