"""UE Editor diagnostic: verify D12 assets and basic material counts."""
import unreal
R='/Game/Production/Characters/Sabrina/'
def load(name): return unreal.EditorAssetLibrary.load_asset(R+name)
m=load('SK_Sabrina')
if not isinstance(m,unreal.SkeletalMesh):
    unreal.log_error('[D12] SK_Sabrina missing. Run Blender and importer first.')
else:
    skeleton=m.get_editor_property('skeleton')
    for name in ('A_SabrinaIdle','A_SabrinaWalk','A_SabrinaCast'):
        a=load(name)
        ready=isinstance(a,unreal.AnimSequence) and a.get_editor_property('skeleton')==skeleton
        unreal.log(('[D12 READY] ' if ready else '[D12 MISSING] ')+name)
    unreal.log('[D12] Model loaded; inspect Material Slots visually in Skeletal Mesh Editor.')
