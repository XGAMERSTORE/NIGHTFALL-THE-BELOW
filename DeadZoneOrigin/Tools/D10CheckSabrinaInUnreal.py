"""D10: read-only Sabrina validation — run from Unreal Editor Python menu."""
import unreal
ROOT='/Game/Production/Characters/Sabrina/'
D7='/Game/Production/D7Characters/'

def load(p): return unreal.EditorAssetLibrary.load_asset(p)

def check(mesh, idle, walk, label):
    m,a,b=load(mesh),load(idle),load(walk)
    ok=isinstance(m,unreal.SkeletalMesh) and isinstance(a,unreal.AnimSequence) and isinstance(b,unreal.AnimSequence)
    if ok:
        sk=m.get_editor_property('skeleton')
        ok=sk is not None and a.get_editor_property('skeleton')==sk and b.get_editor_property('skeleton')==sk
    unreal.log(('[D10 SABRINA] READY ' if ok else '[D10 SABRINA] NOT READY ')+label)
    return ok

custom=check(ROOT+'SK_Sabrina',ROOT+'A_SabrinaIdle',ROOT+'A_SabrinaWalk','custom cinematic outfit')
human=check(D7+'SK_D7_Hiker',D7+'A_D7_Hiker_Idle',D7+'A_D7_Hiker_Walk','D7 generic human temporary fallback')
if not (custom or human):
    unreal.log_warning('[D10 SABRINA] Both alternatives missing: game will show procedural old character. First import D7 or a custom Sabrina rig.')
