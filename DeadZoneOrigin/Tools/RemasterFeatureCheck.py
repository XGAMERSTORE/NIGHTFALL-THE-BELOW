"""Offline-only validation. Not an Unreal compilation or runtime test."""
from pathlib import Path
import json, ast, trimesh
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source'/'HorrorGame'
models=ROOT/'SourceArt'/'CharacterModels'
for target in ['HorrorGame.Target.cs','HorrorGameEditor.Target.cs']:
    assert 'DefaultBuildSettings = BuildSettingsVersion.V7;' in (ROOT/'Source'/target).read_text(), target
assert 'FactoryGlassWindows' in (SRC/'HorrorWorldDirector.cpp').read_text()
assert 'FactoryBoardedShutters' in (SRC/'HorrorWorldDirector.cpp').read_text()
assert 'OptionalRiggedEnemy' in (SRC/'HorrorEnemy.h').read_text()
assert 'bUsingRiggedArt' in (SRC/'HorrorEnemy.cpp').read_text()
assert 'InstallRemasterInUnreal.py' in (SRC/'HorrorHUD.cpp').read_text()
assert 'task.replace_existing=True' in (ROOT/'Tools/ImportCharactersInUnreal.py').read_text()
assert 'M_Infected_RemasterPBR' in (ROOT/'Tools/ImportCharactersInUnreal.py').read_text()
parts=json.loads((models/'character_manifest.json').read_text())['parts']
assert len(parts)==40, len(parts)
assert len({e['file'] for e in parts})==40
for entry in parts:
    path=models/entry['file']
    assert path.is_file() and path.stat().st_size>1000,entry
    mesh=trimesh.load(path,force='mesh')
    assert len(mesh.vertices)>0 and len(mesh.faces)>0,entry
    assert mesh.bounds[0].shape==(3,),entry
for code in (ROOT/'Tools').glob('*.py'):
    ast.parse(code.read_text(encoding='utf-8'))
# Geometry really changed compared with the original low-poly mesh.
assert next(e for e in parts if e['character']=='ZombieHuman' and e['part']=='Head')['triangles']>10000
assert next(e for e in parts if e['character']=='Survivor' and e['part']=='Head')['triangles']>10000
print('PASS: 40 valid GLB assets, refreshed manifest, UE5.8 V7 targets, procedural facades, import overwrite, editable rig slots, and Python syntax.')
print('NOT VERIFIED: Unreal C++ compilation / Editor asset import / shaders / game runtime / FPS / AAA realism.')
