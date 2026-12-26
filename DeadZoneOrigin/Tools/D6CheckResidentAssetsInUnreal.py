"""Diagnostic only. Run in UE Editor: Tools > Execute Python Script."""
import unreal

BASE = '/Game/Production/Characters'

def get(name):
    return unreal.EditorAssetLibrary.load_asset(BASE + '/' + name)

def run():
    rig = get('SK_TownResident')
    names = ('A_TownIdle','A_TownWalk','A_TownRun')
    clips = [get(n) for n in names]
    blend = get('BS_TownLocomotion')
    compatible = isinstance(rig, unreal.SkeletalMesh)
    target = rig.get_editor_property('skeleton') if compatible else None
    unreal.log('=== DEAD ZONE D6 ASSET CHECK ===')
    unreal.log('Resident rig: ' + ('OK' if compatible else 'MISSING'))
    for name, clip in zip(names, clips):
        good = isinstance(clip, unreal.AnimSequence) and target is not None and clip.get_editor_property('skeleton') == target
        unreal.log(name + ': ' + ('OK — same skeleton' if good else 'MISSING / INCOMPATIBLE'))
        compatible &= bool(good)
    ready = False
    if isinstance(blend, unreal.BlendSpace1D) and compatible:
        samples = list(blend.get_editor_property('sample_data'))
        ready = (blend.get_editor_property('skeleton') == target and len(samples) >= 3)
        unreal.log('BlendSpace sample count: ' + str(len(samples)))
    for name in ('SK_TownWitch','SK_TownGuard','SK_TownMedic'):
        obj = get(name)
        if obj:
            ok = isinstance(obj, unreal.SkeletalMesh) and target is not None and obj.get_editor_property('skeleton') == target
            unreal.log(name + ': ' + ('OK' if ok else 'OTHER SKELETON — will fall back to resident rig'))
    unreal.log('D6 smooth locomotion ready: ' + ('YES' if ready else 'NO'))
    if not ready:
        unreal.log_warning('Run Tools/D6InstallResidentLocomotionInUnreal.py with compatible FBX files, or see README_D6_CZ.md.')
    return ready

if __name__ == '__main__':
    run()
