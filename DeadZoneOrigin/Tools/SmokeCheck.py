"""Portable structural checks. Does not compile Unreal C++."""
from pathlib import Path
from zipfile import ZipFile
from collections import Counter
import json, re, wave
ROOT=Path(__file__).resolve().parents[1]
uproject=ROOT/'HorrorGame.uproject'
assert uproject.exists()
p=json.loads(uproject.read_text())
assert p['Modules'][0]['Name']=='HorrorGame'
assert p['EngineAssociation']=='5.8'
src=ROOT/'Source'/'HorrorGame'
cpp=list(src.glob('*.cpp'))
headers=list(src.glob('*.h'))
assert len(cpp)>=8 and len(headers)>=8
assert sum('IMPLEMENT_PRIMARY_GAME_MODULE' in item.read_text() for item in cpp)==1
for file in headers:
    text=file.read_text(encoding='utf-8')
    if 'UCLASS(' in text or 'UCLASS()' in text or 'UENUM(' in text:
        assert '#include "'+file.stem+'.generated.h"' in text, file
for file in cpp:
    txt=file.read_text(encoding='utf-8')
    assert txt.count('{')==txt.count('}'),f'Unbalanced braces in {file.name}'
    includes=re.findall(r'#include\s+"([^"]+)"',txt)
    assert includes,f'No include in {file.name}'
for cls in ('HorrorGameMode','HorrorEnemy','HorrorSpawner','HorrorCore','HorrorPlayer','HorrorHUD','HorrorPulse','HorrorWorldDirector'):
    assert (src/f'{cls}.cpp').exists() and (src/f'{cls}.h').exists()
assert (ROOT/'Config'/'DefaultEngine.ini').exists()
assert (ROOT/'Config'/'DefaultInput.ini').exists()
assert (ROOT/'SourceArt'/'T_Ground_A.png').exists()
assert len(list((ROOT/'SourceArt').glob('*.png'))) >= 27
with wave.open(str(ROOT/'SourceArt'/'AmbientWind.wav')) as snd:
    assert snd.getnframes()>100000
for cls in ('DZDefense','DZVehicle'):
    assert (src/f'{cls}.cpp').exists() and (src/f'{cls}.h').exists(), cls
    assert '#include "'+cls+'.generated.h"' in (src/f'{cls}.h').read_text(),cls
inputs=(ROOT/'Config'/'DefaultInput.ini').read_text()
for action in ('Interact','Glider','DeployTurret','DeployBarricade','VehicleLift'):
    assert f'Name="{action}"' in inputs, action
world=(src/'HorrorWorldDirector.cpp').read_text()
assert 'CreateTransport();' in world
assert 'EDZVehicleType::Helicopter' in world
assert 'SpawnActorDeferred<ADZDefense>' in world
vehicle=(src/'DZVehicle.cpp').read_text()
assert 'Possess(this)' in vehicle and 'Possess(Pilot)' in vehicle
assert 'MovementMode' in (src/'HorrorPlayer.cpp').read_text()
print('SMOKE CHECK PASSED')
print('C++ files:',len(cpp),'headers:',len(headers),'PBR maps:',len(list((ROOT/'SourceArt').glob('*.png'))))
print('C++ Unreal build: NOT AVAILABLE IN THIS ENVIRONMENT')
