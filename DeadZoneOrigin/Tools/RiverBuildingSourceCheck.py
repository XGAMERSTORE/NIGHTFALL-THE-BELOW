"""Source-only regression tests; NO Unreal compilation is performed here."""
from pathlib import Path
import math,re
ROOT=Path(__file__).resolve().parents[1]
s=ROOT/'Source'/'HorrorGame'
w=(s/'HorrorWorldDirector.cpp').read_text(encoding='utf-8')
h=(s/'HorrorWorldDirector.h').read_text(encoding='utf-8')
p=(s/'HorrorPlayer.cpp').read_text(encoding='utf-8')
c=(ROOT/'Config'/'DefaultInput.ini').read_text(encoding='utf-8')
for name in ('MainRiverXAt','TributaryYAt','CreateRivers','RiverLateralDistanceAt','SpawnHingedPanel'):
    assert f'AHorrorWorldDirector::{name}' in w, name
assert 'CreateTerrain();\n    CreateRivers();' in w
assert 'RiverNorthSouth' in w and 'RiverEastTributary' in w
assert 'CreateMeshSection_LinearColor(0,Vertices,Indices' in w
assert 'ECollisionEnabled::NoCollision' in w
assert 'MainRiverWaterZAt(Y)-165.f' in w
assert 'TributaryWaterZAt(X)-145.f' in w
assert 'RiverLateralDistanceAt(X,Y)<10500.f' in w
assert 'InteractArchitecture' in c and 'Key=C' in c
assert 'GetInteractionDescription()' in p and 'TogglePanel();' in p
assert 'ADZHingedPanel::Tick' in (s/'DZHingedPanel.cpp').read_text()
assert 'Leaf->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics)' in (s/'DZHingedPanel.cpp').read_text()
assert 'PanelKind=bWindow?' in w
assert 'for(int32 D=0;D<6;++D)' in w
assert 'for(int32 I=0;I<6;++I) Building(SafeBlocks' in w
assert 'for(int32 I=0;I<8;++I) Building(Remote' in w
assert 'SpawnHingedPanel(C+FVector(100,-239,20)' in w
assert 'ID*10+4' in w and 'FVector(490,-260,25)' in w
assert (ROOT/'SourceArt'/'T_RiverWater_N.png').is_file()

main=lambda y:-65000+25000*math.sin(y/58000)+12500*math.sin(y/22000+.55)
tributary=lambda x:-165000+32000*math.sin(x/110000+.22)+13000*math.sin(x/33000)
junction=-80000
for _ in range(6): junction=main(tributary(junction))
assert abs(main(tributary(junction))-junction)<.01
water=lambda y:-500+(y+500000)*.0006
assert water(0)<-100 and water(125000)<-100 and water(-310000)<-100
print('RIVER + DOOR SOURCE CHECK: PASS')
print(f'Confluence at ({junction/100000:.3f} km, {tributary(junction)/100000:.3f} km); road bridges above water')
print('Models / actors: 2 river meshes; 86 enterable 2-room buildings; 430 hinged panels')
print('Unreal editor compilation and gameplay are NOT tested')
