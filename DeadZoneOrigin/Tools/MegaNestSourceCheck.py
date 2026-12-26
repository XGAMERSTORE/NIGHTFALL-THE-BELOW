"""Offline structural sanity checks; does not compile the Unreal C++ project."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
src=root/'Source'/'HorrorGame'
required=[
    'DZMegaNestZone.h','DZMegaNestZone.cpp','DZNestWeakPoint.h','DZNestWeakPoint.cpp',
    'HorrorSpawner.h','HorrorSpawner.cpp','HorrorCore.h','HorrorCore.cpp',
    'HorrorWorldDirector.cpp','HorrorGameMode.cpp','HorrorHUD.cpp'
]
assert all((src/name).exists() for name in required), 'Missing C++ files'
spawner=(src/'HorrorSpawner.cpp').read_text(encoding='utf-8')
zone=(src/'DZMegaNestZone.cpp').read_text(encoding='utf-8')
mode=(src/'HorrorGameMode.cpp').read_text(encoding='utf-8')
core=(src/'HorrorCore.cpp').read_text(encoding='utf-8')
hud=(src/'HorrorHUD.cpp').read_text(encoding='utf-8')
checks={
    'spawner uses ADZMegaNestZone':'SpawnActorDeferred<ADZMegaNestZone>' in spawner,
    'spawner cleanup after inner core':'MegaZone->IsLiberated()' in spawner,
    'hemispherical dome mesh':'MembraneDome->CreateMeshSection_LinearColor' in zone,
    'no opaque bubble fallback':'MembraneDome->SetVisibility(false)' in zone,
    'outer and inner weakpoint stages':'RemainingOuterGrowths()==0' in zone and 'RemainingInnerGrowths()==0' in zone,
    'damageable organic weak points':'TakeDamage' in (src/'DZNestWeakPoint.cpp').read_text(encoding='utf-8'),
    'dedicated embedded core flag':'bEmbeddedNestCore' in core,
    'main world core selected instead of nest cores':'!Found->bEmbeddedNestCore' in mode,
    'mega objective text in HUD':'Zone->ObjectiveText()' in hud,
    'mega map marker':'FIALOVÁ: mega hnízda' in hud,
    'translucent material installer':"BLEND_TRANSLUCENT" in (root/'Tools'/'InstallMegaNestArtInUnreal.py').read_text(encoding='utf-8'),
}
for name,ok in checks.items():
    print(('PASS' if ok else 'FAIL')+': '+name)
assert all(checks.values())
art=root/'SourceArt'/'MegaNest'
for name in ('OrganicTendril','CavernColumn','CavernWall','CavernCeiling','CavernFloor'):
    assert (art/('SM_'+name+'.obj')).is_file()
for suffix in ('A','N','R'):
    assert (art/('T_Organic_'+suffix+'.png')).is_file()
manifest=json.loads((root/'PRODUCTION_ASSET_MANIFEST.json').read_text(encoding='utf-8'))
assert manifest['mega_nest_v2']['outer_growths']==4
assert manifest['mega_nest_v2']['inner_growths']==3
print('PASS: five OBJ source meshes, three texture maps, JSON manifest, source wiring')
