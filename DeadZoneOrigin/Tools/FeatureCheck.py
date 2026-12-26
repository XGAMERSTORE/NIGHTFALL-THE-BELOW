"""Offline feature/asset consistency test; does not replace Unreal build and play-testing."""
from pathlib import Path
import json
import trimesh
ROOT=Path(__file__).resolve().parents[1]
ART=ROOT/'SourceArt'/'VehicleModels'
manifest=json.loads((ART/'vehicle_manifest.json').read_text())
models=manifest['models']
assert len(models)==7
for item in models:
    path=ART/item['file']
    assert path.exists() and path.stat().st_size>1000
    mesh=trimesh.load(path,force='mesh')
    assert len(mesh.faces)==item['triangles'] and len(mesh.faces)>100
    assert mesh.bounds.shape==(2,3)
    assert mesh.visual.vertex_colors is not None
    assert len(mesh.visual.vertex_colors)==len(mesh.vertices)
    assert bool((mesh.extents>0).all())
assert (ROOT/'VEHICLE_DEFENSE_PREVIEW.png').exists()
source=(ROOT/'Source'/'HorrorGame')
code='\n'.join(p.read_text() for p in source.glob('*.cpp'))
for token in ('CreateTransport','Enter(AHorrorPlayer','Exit()','ActivateGlider','PlaceDefense','AcquireAndFire','EDZVehicleType::Helicopter','SetRelativeRotation'):
    assert token in code,token
assert '7 původních GLB' in (ROOT/'README_CZ.md').read_text()
print('FEATURE CHECK PASSED: 7 valid GLBs, feature wiring, authoring preview')
print('Unreal C++ compile / gameplay: not tested, Unreal not installed')
