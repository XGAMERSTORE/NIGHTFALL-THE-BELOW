"""Static D8 release contracts. This is not a substitute for a UE 5.8 build."""
from pathlib import Path
import ast
from collections import Counter
root=Path(__file__).resolve().parent.parent
source=root/'Source'/'HorrorGame'
enemy=(source/'HorrorEnemy.cpp').read_text(encoding='utf8')
player=(source/'HorrorPlayer.cpp').read_text(encoding='utf8')
enemyh=(source/'HorrorEnemy.h').read_text(encoding='utf8')
playerh=(source/'HorrorPlayer.h').read_text(encoding='utf8')
conv=(root/'Tools'/'D8BlenderZombieFBX.py').read_text(encoding='utf8')
imp=(root/'Tools'/'D8ImportInUnreal.py').read_text(encoding='utf8')
check=(root/'Tools'/'D8CheckInUnreal.py').read_text(encoding='utf8')
down=(root/'Tools'/'D8GetZombies.py').read_text(encoding='utf8')
cases={
 'six_real_zombie_variants': all(k in enemy and k in down for k in ('Walker','Woman','Runner','Nurse','Soldier','Brute')),
 'rig_requires_matching_skeleton_and_animation': all(k in enemy for k in ('CandidateRig->GetSkeleton()', 'Idle->GetSkeleton()', 'Walk->GetSkeleton()', 'Attack->GetSkeleton()', 'Death->GetSkeleton()')),
 'fallback_kept': 'ConfigureSpecies();' in enemy and 'ConfigureDetailedArt()' in enemy and 'if (!bD8AnimatedRig' in enemy,
 'attack_and_death_animation': 'PlayD8RigAnimation(D8Attack,false)' in enemy and 'PlayD8RigAnimation(D8Death,false)' in enemy,
 'no_default_t_pose': 'OptionalEnemyAnimClass' in enemy and 'if (!bD8AnimatedRig && !OptionalRiggedEnemy.IsNull() && OptionalEnemyAnimClass)' in enemy,
 'player_validates_d7_skeleton': 'D8PlayerIdle=Idle' in player and 'Walk->GetSkeleton()==Hiker->GetSkeleton()' in player,
 'player_hides_old_geometry': 'Part->SetVisibility(!bD8RiggedPlayer' in player,
 'player_skeletal_gear_hidden': '&& !bD8RiggedPlayer;' in player,
 'retains_animation_blueprint_overrides': 'Rigged && CinematicAnimationBlueprint' in player,
 'references_transient_gc': 'UPROPERTY(Transient) TObjectPtr<UAnimSequence>' in enemyh and 'UPROPERTY(Transient) TObjectPtr<UAnimSequence>' in playerh,
 'blender_exports_required_clips': all(f"'{k}'" in conv for k in ('Idle','Walk','Attack','Death')),
 'blender_skeleton_required': 'if not rigs or not meshes' in conv,
 'import_no_overwrite': 'replace_existing' in imp and 'False' in imp and 'skeleton mismatch' not in imp,
 'import_checks_four_essential': 'ESSENTIAL=(\'Idle\',\'Walk\',\'Attack\',\'Death\')' in imp,
 'audit_both_zombie_and_player': 'Player D7 Hiker' in check and '6 zombie meshes' in check,
 'download_licensed_source': 'vinish-models.pages.dev' in down and 'CC BY 4.0' in down,
 'download_glb_header_and_size': 'int.from_bytes(head[8:12]' in down and "head[:4]!=b'glTF'" in down,
 'attribution_and_instructions': (root/'README_D8_CZ.md').is_file() and 'vinish.dev' in (root/'README_D8_CZ.md').read_text(encoding='utf8'),
 'cpp_braces': all(p.count('{')==p.count('}') for p in (enemy,player,enemyh,playerh)),
}
for k,v in cases.items(): print(('PASS' if v else 'FAIL'),k)
assert all(cases.values()),list(k for k,v in cases.items() if not v)
for path in (root/'Tools').glob('D8*.py'):
    ast.parse(path.read_text(encoding='utf8'),filename=str(path))
print('PASS D8 static C++ source contracts and Python parse. UE build/asset import STILL UNTESTED')
