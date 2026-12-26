"""D7 offline integration checks; DOES NOT compile or launch Unreal."""
from pathlib import Path
import ast
import re

project = Path(__file__).resolve().parents[1]
src = project / 'Source' / 'HorrorGame'
npc = (src / 'DZStoryNPC.cpp').read_text(encoding='utf-8')
header = (src / 'DZStoryNPC.h').read_text(encoding='utf-8')
tools = project / 'Tools'
importer = (tools / 'D7ImportRealCharactersInUnreal.py').read_text(encoding='utf-8')
downloader = (tools / 'D7PrepareCC0Characters.py').read_text(encoding='utf-8')
checks = {
    'auto_real_mesh_preference': 'D7 REAL NPC' in npc and 'bPreferD7Characters' in npc,
    'old_D6_fallback': 'D6 NPC' in npc and 'bHasImportedStaticMesh' in npc,
    'real_mesh_requires_animations': 'D7Walk->GetSkeleton() == D7Mesh->GetSkeleton()' in npc,
    'hide_blocky_parts': 'LegR->SetVisibility(false)' in npc and 'Body->SetVisibility(false)' in npc,
    'roles_and_fallback': all(token in npc for token in ('RoadWorker','CasualWalker','Hiker','DogWalker')),
    'editor_readiness_bool': 'IsUsingD7Art()' in header,
    'download_four_models': all(slug in downloader for slug in ('casual-walker','hiker','dog-walker','road-worker')),
    'official_license_verified': 'CC0-1.0' in downloader and 'models.json' in downloader,
    'download_SHA256_verified': 'hashlib.sha256()' in downloader and 'lod0["sha256"]' in downloader,
    'download_tls_only': 'https://tevy.dev' in downloader,
    'blender_conversion_present': (tools / 'D7BlenderGLBtoFBX.py').exists(),
    'blender_animation_export': 'bake_anim_use_all_actions=False' in (tools/'D7BlenderGLBtoFBX.py').read_text(),
    'UE_import_is_skeletal': 'FBXIT_SKELETAL_MESH' in importer and 'FBXIT_ANIMATION' in importer,
    'UE_import_non_overwriting': "'replace_existing', False" in importer,
    'UE_checks_skeleton': 'skeleton mismatch' in importer,
    'D7_output_report': 'D7_Character_Import_Report.json' in importer,
    'D7_readme': (project/'README_D7_CZ.md').exists(),
}
for label,ok in checks.items():
    print(('PASS' if ok else 'FAIL'),label)
assert all(checks.values()), 'Some D7 source integration tests failed'
for file in tools.glob('*.py'):
    ast.parse(file.read_text(encoding='utf-8'), filename=file.name)
for file in (src/'DZStoryNPC.cpp',src/'DZStoryNPC.h'):
    data=file.read_text(encoding='utf-8')
    assert data.count('{')==data.count('}'),file.name
print('D7 offline source tests PASS. Unreal C++ compile, Blender FBX conversion, UE import and visual QA NOT verified.')
