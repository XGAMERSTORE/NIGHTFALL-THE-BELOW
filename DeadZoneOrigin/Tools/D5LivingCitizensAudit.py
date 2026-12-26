"""Offline source regression check for D5; cannot compile UE C++ or run gameplay."""
from pathlib import Path
import ast
import re

project=Path(__file__).resolve().parents[1]
src=project/'Source'/'HorrorGame'
read=lambda name:(src/name).read_text(encoding='utf-8')
h=read('DZStoryNPC.h')
c=read('DZStoryNPC.cpp')
story=read('DZStoryDirector.cpp')
world=read('HorrorWorldDirector.cpp')
residents=re.findall(r'\{TEXT\("([^"]+)"\)',story.split('const FResident People[]={',1)[1].split('};',1)[0])
assert len(residents)==30, ('Expected 30 residents',len(residents))
assert len(residents)==len(set(residents)), 'Duplicate resident names'
assert {'Elara','Elias','Lena','Iris','Bea','Finn'} <= set(residents)
checks={
    'roles': all(x in h for x in ['EDZCitizenRole','Guard','Medic','Merchant','Witch']),
    'socialization': all(x in c for x in ['FindSocialPartner()','UpdateSocialInteraction(Dt)','EDZCitizenActivity::Socializing']),
    'weather_and_threats_preempt_social': c.index('if(NearestThreat.IsValid() && FleeMemory>0.f)')<c.index('if(SocialClock>0.f && SocialPartner.IsValid()'),
    'grounded_work_routine': 'MoveToWork(Dt)' in c and 'WorkAnchor=GroundPoint(Home)' in c,
    'animation_uses_displacement': 'Actual.Size2D()/Dt' in c and 'const bool bActuallyMoving' in c,
    'capsule_sweep': 'FCollisionShape::MakeCapsule' in c,
    'rigged_asset_path_preserved': all(x in c for x in ['SK_TownResident','A_TownIdle','A_TownWalk','A_TownRun']),
    'street_market_geometry': all(x in world for x in ['D5MarketWoodBenches','D5MarketMetalRoofs','D5MarketWoodPosts']),
    'dynamic_town_lamps': 'DZTownNightLamp' in world and 'UpdateTownLamps(Daylight)' in read('DZWeatherDirector.cpp'),
    'quest_giver_guard': 'NPC->bQuestGiver=(NPC->CharacterName==TEXT("Elara")' in story,
    'prior_systems': all((src/x).exists() for x in ['DZTornado.cpp','DZMegaNestZone.cpp','DZStoryDirector.cpp','DZWeatherDirector.cpp']),
    'editor_navmesh_script': (project/'Tools/SetupD5TownNavigationInUnreal.py').exists(),
}
for key,success in checks.items():
    print(('PASS ' if success else 'FAIL ') + key)
assert all(checks.values()), 'D5 source contract check failed'
for file in src.glob('*.cpp'):
    content=file.read_text(encoding='utf-8')
    # This is not a C++ parser; it helps catch gross editing mistakes only.
    assert content.count('{')==content.count('}'),file.name
for file in src.glob('*.h'):
    content=file.read_text(encoding='utf-8')
    assert content.count('{')==content.count('}'),file.name
for file in (project/'Tools').glob('*.py'):
    ast.parse(file.read_text(encoding='utf-8'),filename=str(file))
print('D5 source audits OK. NOT TESTED: Unreal 5.8 compilation, navigation rebuild, actual movement, frame rate.')
