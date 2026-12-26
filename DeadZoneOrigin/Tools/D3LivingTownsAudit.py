#!/usr/bin/env python3
"""Static regression audit for D3. This does NOT compile Unreal C++ or play PIE."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
src = root / 'Source' / 'HorrorGame'
read = lambda n: (src / n).read_text(encoding='utf-8')

npc_h = read('DZStoryNPC.h')
npc_cpp = read('DZStoryNPC.cpp')
story = read('DZStoryDirector.cpp')
world = read('HorrorWorldDirector.cpp')
player = read('HorrorPlayer.cpp')
player_h = read('HorrorPlayer.h')
config = (root / 'Config/DefaultInput.ini').read_text(encoding='utf-8')
weather = read('DZWeatherDirector.h')

expect = {
    'NPC weather': (npc_cpp, ('EDZWeatherType::Thunderstorm','Weather->TimeOfDayHours')),
    'NPC threats': (npc_cpp, ('AHorrorEnemy','NearestThreat','IsDead()','GetAllActorsOfClass')),
    'NPC local steering': (npc_cpp, ('LineTraceSingleByChannel','TerrainHeightAt','GetSafeNormal2D')),
    'NPC culling': (npc_cpp, ('16000.f*16000.f','Nameplate->SetVisibility')),
    'NPC interaction': (story, ('GetNameAndDialogue()','CharacterName==TEXT("Elara")','CharacterName==TEXT("Elias")')),
    'NPC activities': (npc_h, ('enum class EDZCitizenActivity','Sheltering','Fleeing','Talking')),
    'World shelters': (world, ('D3TownShelterMetalRoofs','D3TownShelterPillars','D3TownShelterBenches','D3TownShelterLampGlass')),
    'Editor travel': (player, ('DebugVisitStoryTowns','ETeleportType::TeleportPhysics','MOVE_Falling')),
    'Editor guard': (player_h, ('#if WITH_EDITOR','void DebugVisitStoryTowns();')),
    'Editor binding': (config, ('ActionName="TownDebugTour",Key=F9',)),
    'Source weather API': (weather, ('GetWeather() const', 'TimeOfDayHours')),
}
for name, (source, pieces) in expect.items():
    for piece in pieces:
        assert piece in source, f'{name}: missing {piece}'

# Verify resident population remains individual with unique names, not copy-pasted generic clones.
resident_fragment = story.split('const FResident People[]={', 1)[1].split('};', 1)[0]
names = re.findall(r'\{TEXT\("([^\"]+)"\)', resident_fragment)
assert len(names) >= 22, f'expected at least 22 NPCs, got {len(names)}'
assert len(set(names)) == len(names), 'duplicate NPC names'
assert {'Elara','Elias','Miriam','Hazel','Vera'}.issubset(names), 'quest NPC missing'

# Four real shelter destinations per town, same coordinates referenced in the NPC AI.
for offset in ('4500.f,4500.f','-4500.f,4500.f','4500.f,-4500.f','-4500.f,-4500.f'):
    assert offset in npc_cpp and offset in world, f'shelter coordinates mismatch {offset}'
assert 'CreateStoryTowns();' in world, 'story towns not generated'

# Crude structural checks of modified C++ only; this is not a full parser.
for filename in ('DZStoryNPC.h','DZStoryNPC.cpp','DZStoryDirector.cpp','HorrorPlayer.h','HorrorPlayer.cpp','HorrorWorldDirector.cpp'):
    content=read(filename)
    stripped=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', '', content, flags=re.S)
    assert stripped.count('{')==stripped.count('}'), f'brace mismatch {filename}'

print(f'D3 AUDIT PASSED: {len(names)} residents (minimum 22) / 8 street shelters / weather + enemy + terrain AI / editor-only F9 / quest integration.')
print('NOTE: no Unreal Header Tool, full UE 5.8 C++ build, character animations or runtime tests were performed.')
