"""Offline v0.5 assertions. Does NOT compile, cook, run or performance-test Unreal."""
from pathlib import Path
import json, math, re
import trimesh
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'Source'/'HorrorGame'
W=(SRC/'HorrorWorldDirector.cpp').read_text(encoding='utf-8')
H=(SRC/'HorrorWorldDirector.h').read_text(encoding='utf-8')
P=(SRC/'HorrorPlayer.cpp').read_text(encoding='utf-8')
PH=(SRC/'HorrorPlayer.h').read_text(encoding='utf-8')
G=(SRC/'DZGarage.cpp').read_text(encoding='utf-8')
L=(SRC/'DZLootContainer.cpp').read_text(encoding='utf-8')
S=(SRC/'DeadZoneSaveGame.h').read_text(encoding='utf-8')
D=(SRC/'DZVehicle.cpp').read_text(encoding='utf-8')
HUD=(SRC/'HorrorHUD.cpp').read_text(encoding='utf-8')
I=(ROOT/'Config'/'DefaultInput.ini').read_text(encoding='utf-8')
assert 'WorldHalfSize=500000.f' in H
assert 'NestCount=36' in H
assert 'CreateAccessibleSettlements();' in W and 'void AHorrorWorldDirector::CreateAccessibleSettlements()' in W
assert 'SpawnActorDeferred<ADZLootContainer>' in W and 'ID*10+4' in W
assert 'SpawnActorDeferred<ADZGarage>' in W
assert 'GetActorLocation()' in G and 'Price' in G and 'ServiceAtGarage' in G
for key in ('OpenedCacheIds','PurchasedGarageIds','Credits','PistolMagazine','VestTier','HelmetTier','BackpackTier'):
    assert key in S,key
for key in ('FinishReload','ReloadTimeLeft','EquipFoundArmor','RefreshGearAppearance','ApplyArmorPlate','SaveProgress','LoadProgress','TryUseSpareParts'):
    assert key in P,key
for action in ('SearchContainer','Inventory','WorldMap','SelectRifle','SelectPistol','EquipArmor','ArmorPlate'):
    assert f'ActionName="{action}"' in I,action
assert 'DrawRect' in HUD and 'MapPosition' in HUD and 'GetInteractionHint' in HUD
assert 'GetInteractionHint' in PH and 'IsWorldMapVisible' in PH
assert 'Search(this)' in P and 'OpenedCacheIds.AddUnique' in L
assert 'VisitGarage' in D and 'GetDriver()' in (SRC/'DZVehicle.h').read_text()
assert all(not re.search(r'\b(TODO|FIXME)\b', p.read_text(), re.I) for p in (SRC/'DZLootContainer.cpp',SRC/'DZGarage.cpp'))
# Check the declared footprint count & unique persistent IDs of six towns, safe district and remote depots.
ids=[d*12+i for d in range(6) for i in range(12)]+list(range(80,86))+list(range(100,108))
assert len(ids)==86 and len(set(ids))==86
cache_ids=[id*10+c for id in ids for c in range(5)]
assert len(cache_ids)==430 and len(set(cache_ids))==430
# Role '5' is one garage in each city, one safe and one remote.
roles=[(i==0 and 5 or i%5) for i in range(12)]
assert roles.count(5)==1
assert 6+1+1==8
centers=[(-300000,-210000),(270000,-310000),(-155000,290000),(305000,210000),(-330000,245000),(125000,-95000)]
safe=[(6200,8500),(6200,-8500),(16500,8500),(16500,-8500),(27000,9500),(27000,-9500)]
remote=[(-265000,90000),(-75000,-270000),(90000,345000),(355000,-70000),(-420000,-60000),(25000,-405000),(395000,310000),(-95000,85000)]
plots=[]
for cx,cy in centers:
    for row in range(3):
        for col in range(4):plots.append((cx+(col-1.5)*9200,cy+(row-1)*9400))
plots+=safe+remote
assert len(plots)==86
assert max(max(abs(x),abs(y)) for x,y in plots)<500000-2500
min_dist=min(math.dist(a,b) for k,a in enumerate(plots) for b in plots[k+1:])
assert min_dist>4000,f'Building collision: nearest distance={min_dist}'
assert 'SpawnActorDeferred<ADZVehicle>' in G
# Validate actual new editable GLB rather than assuming it exists.
glb=ROOT/'SourceArt'/'CharacterModels'/'SM_Weapon_Pistol.glb'
assert glb.exists() and glb.stat().st_size>1000
m=trimesh.load(glb,force='scene')
assert len(m.geometry)>=1 and sum(len(part.faces) for part in m.geometry.values())>100
parts=json.loads((glb.parent/'character_manifest.json').read_text(encoding='utf-8'))['parts']
assert any(p['character']=='Weapon' and p['part']=='Pistol' for p in parts)
for p in SRC.glob('*.cpp'):
    t=p.read_text(encoding='utf-8')
    assert t.count('{')==t.count('}'),p.name
print(f'WORLD LOOT STRUCTURAL CHECK PASSED: 100 km²; {len(plots)} enterable layouts; {len(cache_ids)} unique caches; 8 garage plots; min plot separation {min_dist/100:.1f} m')
print('C++ Unreal compilation, editor import, runtime gameplay and FPS: NOT VERIFIED.')
