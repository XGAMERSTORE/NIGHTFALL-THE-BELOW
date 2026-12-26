"""Offline D4 source and integration checks (no Unreal compilation)."""
from pathlib import Path
import ast
import re

project = Path(__file__).resolve().parents[1]
source = project / 'Source' / 'HorrorGame'
npc_h = (source / 'DZStoryNPC.h').read_text(encoding='utf-8')
npc_cpp = (source / 'DZStoryNPC.cpp').read_text(encoding='utf-8')
installer = (project / 'Tools' / 'ImportD4RiggedNPCInUnreal.py').read_text(encoding='utf-8')
checker = (project / 'Tools' / 'D4CheckRiggedAssetsInUnreal.py').read_text(encoding='utf-8')

rules = {
    'skeletal_mesh_component': 'USkeletalMeshComponent' in npc_cpp and 'RiggedBody' in npc_h,
    'three_animation_clips': all(v in npc_cpp for v in ('A_TownIdle', 'A_TownWalk', 'A_TownRun')),
    'matching_skeleton_guard': npc_cpp.count('->GetSkeleton()') >= 4,
    'frame_animation_transition': 'RiggedBody->PlayAnimation(Desired,true)' in npc_cpp,
    'articulated_limbs': all(v in npc_cpp for v in ('Shoulder_Left','Shoulder_Right','Hip_Left','Hip_Right')),
    'imported_survivor_parts': 'DeadZoneVisuals::CharacterMesh(TEXT("Survivor")' in npc_cpp,
    'navmesh_path_query': 'FindPathToLocationSynchronously' in npc_cpp,
    'navmesh_fallback': 'bUsingNavMesh=false' in npc_cpp,
    'collision_sweep': 'SweepSingleByChannel' in npc_cpp,
    'keeps_enemy_weather_logic': 'FindThreat()' in npc_cpp and 'GetWeather()' in npc_cpp,
    'd3_story_preserved': (source / 'DZStoryDirector.cpp').exists(),
    'readme': (project / 'README_D4_CZ.md').exists(),
}
for label, ok in rules.items():
    print(('PASS ' if ok else 'FAIL ') + label)
assert all(rules.values()), 'D4 source contract check failed'
for path in (project / 'Tools').glob('*.py'):
    ast.parse(path.read_text(encoding='utf-8'), filename=str(path))
assert npc_cpp.count('{') == npc_cpp.count('}'), 'Unbalanced C++ braces'
assert npc_h.count('{') == npc_h.count('}'), 'Unbalanced C++ braces'
print('D4 source checks OK. Unreal compilation, NavMesh runtime, rigged animation and FPS are NOT tested.')
