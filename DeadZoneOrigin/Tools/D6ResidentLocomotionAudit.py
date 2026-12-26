"""Offline D6 source integration test. Does not pretend to compile Unreal C++."""
from pathlib import Path
import ast

project = Path(__file__).resolve().parents[1]
src = project/'Source'/'HorrorGame'
npc_h = (src/'DZStoryNPC.h').read_text(encoding='utf-8')
npc_c = (src/'DZStoryNPC.cpp').read_text(encoding='utf-8')
installer = (project/'Tools'/'D6InstallResidentLocomotionInUnreal.py').read_text(encoding='utf-8')
checker = (project/'Tools'/'D6CheckResidentAssetsInUnreal.py').read_text(encoding='utf-8')
checks = {
    'blendspace_include': '#include "Animation/BlendSpace1D.h"' in npc_c,
    'blended_pose_playback': 'RiggedBody->PlayAnimation(Locomotion,true)' in npc_c,
    'speed_drives_pose_blend': 'SetBlendSpacePosition(FVector(FMath::Clamp(SmoothedAnimationSpeed' in npc_c,
    'blendspace_validation': 'GetNumberOfBlendSamples() >= 3' in npc_c and 'Locomotion->GetSkeleton()==Rig->GetSkeleton()' in npc_c,
    'rigged_fallback_kept': 'FSegment Parts[]' in npc_c and 'RiggedBody->PlayAnimation(IdleAnimation,true)' in npc_c,
    'role_mesh_variants': all(x in npc_c for x in ('SK_TownWitch','SK_TownGuard','SK_TownMedic')),
    'adaptive_tick': 'SetActorTickInterval(DesiredTickInterval)' in npc_c,
    'animation_lod': 'RiggedBody->SetComponentTickEnabled(false)' in npc_c,
    'existing_ai': all(x in npc_c for x in ('FindThreat()','FindSocialPartner()','GetWeather()','FindPathToLocationSynchronously')),
    'installer_not_overwriting': "'replace_existing', False" in installer,
    'installer_three_samples': all(x in installer for x in ('0.0,0.0,0.0','115.0,0.0,0.0','245.0,0.0,0.0')),
    'runtime_inspector': 'D6 smooth locomotion ready' in checker,
    'd5_missions': (src/'DZStoryDirector.cpp').exists() and (src/'DZMegaNestZone.cpp').exists(),
    'readme': (project/'README_D6_CZ.md').is_file(),
}
for k, result in checks.items():
    print(('PASS ' if result else 'FAIL ') + k)
if not all(checks.values()):
    raise SystemExit('D6 source contract broken')
for path in (project/'Tools').glob('*.py'):
    ast.parse(path.read_text(encoding='utf-8'), filename=str(path))
for path in (src/'DZStoryNPC.h', src/'DZStoryNPC.cpp'):
    data=path.read_text(encoding='utf-8')
    assert data.count('{')==data.count('}'), 'Unbalanced braces: ' + path.name
print('D6 offline tests PASS. UE 5.8 compile and runtime import NOT tested.')
