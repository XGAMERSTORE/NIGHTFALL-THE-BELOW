"""Offline source-only sea integration smoke check, not an Unreal compile."""
from pathlib import Path
import math
root=Path(__file__).resolve().parents[1]
src=(root/'Source/HorrorGame')
cpp=(src/'HorrorWorldDirector.cpp').read_text(encoding='utf-8')
h=(src/'HorrorWorldDirector.h').read_text(encoding='utf-8')
hud=(src/'HorrorHUD.cpp').read_text(encoding='utf-8')
imp=(root/'Tools/ImportArtInUnreal.py').read_text(encoding='utf-8')
checks={
    'sea_level_adjustable': 'SeaLevelCm=-500.f' in h,
    'ocean_extent_adjustable': 'OceanBeyondMapCm=1500000.f' in h,
    'ocean_method_declared': 'void CreateOcean();' in h,
    'runtime_ocean_created': 'CreateOcean();' in cpp and 'AHorrorWorldDirector::CreateOcean()' in cpp,
    'surface_mesh_created': 'BuildPlane(TEXT("OceanSurface"),SeaLevelCm,false,Water);' in cpp,
    'underwater_floor_collision': 'BuildPlane(TEXT("OceanSeabed"),SeaLevelCm-3600.f,true,SeabedMaterial);' in cpp,
    'coast_scultped': 'SmoothPlateau(EdgeDistance+ShoreNoise,8000.f,58000.f)' in cpp,
    'seabed_below_water': 'SeaLevelCm-1850.f' in cpp,
    'coastal_sand': 'BeachTriangles' in cpp and 'M_CoastalSand.M_CoastalSand' in cpp,
    'river_north_south_meets_sea': 'return SeaLevelCm+(Y+WorldHalfSize)*.0006f*Inland;' in cpp,
    'river_east_meets_sea': 'FMath::Lerp(SeaLevelCm,JunctionLevel+.00045f*(X-Junction),Inland)' in cpp,
    'trees_not_underwater': 'Elevation<SeaLevelCm+280.f' in cpp,
    'shore_rocks_not_ring': 'const int32 Edge=I%4' in cpp,
    'map_ocean_border': 'DrawRect(SeaTint' in hud,
    'ocean_material_import_hook': 'ImportOceanMaterialsInUnreal.py' in imp,
}
for n in ['T_CoastalSand_A.png','T_CoastalSand_N.png','T_CoastalSand_R.png','T_OceanWater_N.png']:
    checks[f'texture_{n}']=(root/'SourceArt'/n).exists()
for name,value in checks.items():
    print(('PASS' if value else 'FAIL'),name)
assert all(checks.values()),'Missing one or more ocean integration features'
# Analytic coast blend changes smoothly from submerged edge to dry core.
def smooth(d,a,b):
    t=max(0.,min(1.,(d-a)/b))
    return t*t*(3.-2.*t)
sea=-500.
for interior in [0.,2500.,20000.,76000.]:
    z=sea-1850+(0-(sea-1850))*smooth(interior,8000.,58000.)
    print(f'Coast sample {interior/100:.0f}m inland: {z/100:.1f}m terrain, water {sea/100:.1f}m')
assert smooth(0,8000,58000)==0.
assert smooth(76000,8000,58000)==1.
print('Offline ocean source integration checks PASSED; UE 5.8 C++ compilation and appearance NOT verified')
