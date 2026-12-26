"""Offline structural checks only; not equivalent to successful Unreal compilation or gameplay QA."""
from pathlib import Path
import re, json, importlib.util, ast
import numpy as np
import trimesh
root=Path(__file__).resolve().parents[1]
src=root/'Source'/'HorrorGame'
model=root/'SourceArt'/'SabrinaModels'
cpp=(src/'DZSabrinaCompanion.cpp').read_text(encoding='utf-8')
h=(src/'DZSabrinaCompanion.h').read_text(encoding='utf-8')
fx=(src/'DZSabrinaMagicFX.cpp').read_text(encoding='utf-8')
assert 'DZSabrinaCompanion.generated.h' in h
assert 'DZSabrinaMagicFX.generated.h' in (src/'DZSabrinaMagicFX.h').read_text()
assert cpp.count('{')==cpp.count('}'), 'C++ brace mismatch'
assert fx.count('{')==fx.count('}'), 'FX brace mismatch'
assert re.search(r'SpellCount\s*=\s*15',cpp)
for match in ['Hellfire','Lightning','Telekinesis','Healing','Protection','Chronostasis','Exorcism','WitchSight','AstralProjection','Teleportation','Levitation','Illusion','Resurrection','Weather','Ritual']:
    assert 'case EDZSabrinaSpell::'+match+':' in cpp,match
for named in ('SabrinaCast','SabrinaFollow','SabrinaSpellNext','SabrinaSummon'):
    assert f'ActionName="{named}"' in (root/'Config'/'DefaultInput.ini').read_text(),named
    assert f'BindAction(TEXT("{named}")' in (src/'HorrorPlayer.cpp').read_text(),named
assert 'SpawnActor<ADZSabrinaCompanion>' in (src/'HorrorWorldDirector.cpp').read_text()
assert 'TryResurrect(this)' in (src/'HorrorPlayer.cpp').read_text()
assert 'AHorrorEnemy::ApplyTimeSnare' in (src/'HorrorEnemy.cpp').read_text()
assert 'AHorrorEnemy::ApplyIllusion' in (src/'HorrorEnemy.cpp').read_text()
assert 'WitchShieldSeconds' in (src/'HorrorPlayer.cpp').read_text()
assert 'DZSabrinaCompanion' in (src/'HorrorHUD.cpp').read_text()
assert 'ImportSabrinaInUnreal.py' in (root/'Tools'/'ImportArtInUnreal.py').read_text()
assert 'ADZAdultCompanion' in (src/'HorrorWorldDirector.cpp').read_text(), 'Older Mara story missing'
assert 'EDZVehicleType::Helicopter' in (src/'HorrorWorldDirector.cpp').read_text(), 'Older vehicles missing'
assert 'AHorrorSpawner' in (src/'HorrorGameMode.cpp').read_text(), 'Older spawn mechanic missing'
manifest=json.loads((model/'sabrina_manifest.json').read_text(encoding='utf-8'))
assert len(manifest['parts'])==8
for entry in manifest['parts']:
    path=model/entry['file']
    assert path.exists() and path.stat().st_size>1000,path
    mesh=trimesh.load(path,force='mesh')
    assert len(mesh.vertices)>150 and len(mesh.faces)>200,entry['part']
    assert np.ptp(mesh.bounds,axis=0).max()<2.1, 'mesh out of scale '+entry['part']
assert len(trimesh.load(model/'SM_WitchSigil.glb',force='mesh').faces)>500
for script in ('GenerateSabrinaModels.py','GenerateSabrinaSigil.py','RenderSabrinaPreview.py','ImportSabrinaInUnreal.py','ImportArtInUnreal.py'):
    ast.parse((root/'Tools'/script).read_text(encoding='utf-8'))
assert (root/'SABRINA_CHARACTER_PREVIEW.png').stat().st_size>100000
print('SABRINA STRUCTURAL CHECK: PASS; parts=8, rune=1, spells=15, preserved adult/transport/nests.')
print('UNREAL COMPILATION AND ACTUAL PLAY TEST: NOT RUN')
