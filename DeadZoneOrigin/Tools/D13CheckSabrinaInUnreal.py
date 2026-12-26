"""D13 Unreal content audit. Run in Tools > Execute Python Script."""
import unreal
root='/Game/Production/Characters/SabrinaD13/'
load=lambda name: unreal.EditorAssetLibrary.load_asset(root+name)
mesh=load('SK_Sabrina')
if not isinstance(mesh,unreal.SkeletalMesh):
    unreal.log_error('[D13] MISSING SK_Sabrina. Run D13_VYTVOR_SABRINU.bat and D13ImportSabrinaInUnreal.py')
else:
    rig=mesh.get_editor_property('skeleton')
    for name in ['A_SabrinaIdle','A_SabrinaWalk','A_SabrinaCast']:
        clip=load(name)
        ok=isinstance(clip,unreal.AnimSequence) and clip.get_editor_property('skeleton')==rig
        unreal.log(('[D13 READY] ' if ok else '[D13 MISSING] ')+name)
    unreal.log('[D13] For bone sway/blink inspect animations in Skeletal Mesh/Animation Editor.')
