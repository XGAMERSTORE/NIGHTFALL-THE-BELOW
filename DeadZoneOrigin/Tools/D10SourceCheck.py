"""Offline D10 source/package checks (does not need Unreal Engine)."""
from pathlib import Path
import ast

root=Path(__file__).resolve().parents[1]
cpp=(root/'Source/HorrorGame/DZSabrinaCompanion.cpp').read_text(encoding='utf-8')
h=(root/'Source/HorrorGame/DZSabrinaCompanion.h').read_text(encoding='utf-8')
checks={
 '3D model must match idle/walk skeleton': 'IdleClip->GetSkeleton()==Mesh->GetSkeleton()' in cpp and 'WalkClip->GetSkeleton()==Mesh->GetSkeleton()' in cpp,
 'D7 human fallback optional': 'bUseD7HumanFallback' in cpp and 'SK_D7_Hiker' in cpp,
 'Old body hidden only after verified import': cpp.index('if (IsPairValid(Rig,Idle,Walk))') < cpp.index('P->SetVisibility(false)'),
 'Character uses real idle/walk clips': 'GetMesh()->PlayAnimation' in cpp,
 'Original spells retained': 'SpellCount=15' in cpp and 'CastSpell(' in cpp,
 'Status getter': 'IsCinematicMeshActive' in h,
 'Check script exists': (root/'Tools/D10CheckSabrinaInUnreal.py').is_file(),
 'Import script exists': (root/'Tools/D10ImportSabrinaInUnreal.py').is_file(),
 'Previous light fix maintained': 'Cast<UPointLightComponent>' in (root/'Source/HorrorGame/HorrorWorldDirector.cpp').read_text(),
 'Previous BlendSpace fix maintained': 'SetBlendSpacePosition' in (root/'Source/HorrorGame/DZStoryNPC.cpp').read_text(),
}
for script in ['D10ImportSabrinaInUnreal.py','D10CheckSabrinaInUnreal.py']:
    ast.parse((root/'Tools'/script).read_text(encoding='utf-8'))
for key,value in checks.items():
    print(('PASS' if value else 'FAIL')+' '+key)
assert all(checks.values())
print('D10 static source check passed; no UE5 build performed.')
