"""Standalone validation of the terrain C++ source integration (no Unreal required)."""
from pathlib import Path
import json

root = Path(__file__).resolve().parents[1]
source = (root / 'Source/HorrorGame/HorrorWorldDirector.cpp').read_text(encoding='utf-8')
header = (root / 'Source/HorrorGame/HorrorWorldDirector.h').read_text(encoding='utf-8')
build = (root / 'Source/HorrorGame/HorrorGame.Build.cs').read_text(encoding='utf-8')
project = json.loads((root / 'HorrorGame.uproject').read_text(encoding='utf-8'))
checks = {
    'runtime_heightfield_function': 'AHorrorWorldDirector::TerrainHeightAt' in source,
    'procedural_terrain_build': 'AHorrorWorldDirector::CreateTerrain()' in source,
    'terrain_collision': 'Terrain->CreateMeshSection_LinearColor' in source and 'true,false' in source,
    'terrain_created_before_scenery': source.index('CreateTerrain();') < source.index('const TArray<FVector2D> TownCenters'),
    'old_ground_tiles_removed': 'Add(Ground,' not in source,
    'towns_flattened': 'const FVector2D Towns[]' in source,
    'roads_flattened': 'const float RoadX:' in source and 'const float RoadY:' in source,
    'terrain_moves_objectives': 'TerrainHeightAt(NX,NY)' in source,
    'terrain_moves_vehicles': 'TerrainHeightAt(Spot.Position.X,Spot.Position.Y)' in source,
    'terrain_configurable': 'TerrainCellsPerChunk=32' in header,
    'build_module_enabled': '"ProceduralMeshComponent"' in build,
    'plugin_enabled': any(p.get('Name')=='ProceduralMeshComponent' and p.get('Enabled') for p in project.get('Plugins',[])),
}
for key,value in checks.items():
    print(('OK' if value else 'FAIL')+' '+key)
assert all(checks.values()), 'Terrain integration source check failed'
print('Source integration checks OK. Actual UE 5.8 build still required.')
