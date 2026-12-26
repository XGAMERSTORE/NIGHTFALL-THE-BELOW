"""Static source/package coherence check; does NOT substitute an Unreal compile."""
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'Source/HorrorGame'
checks={
    'weather': ('DZWeatherDirector.cpp', 'DebugSummonTornado', 'SetSurfaceWetness'),
    'tornado': ('DZTornado.cpp','LaunchCharacter','CreateMeshSection_LinearColor'),
    'story': ('DZStoryDirector.cpp','SabrinaQuestStage','RitualMask'),
    'npc': ('DZStoryNPC.cpp','CharacterName','Nameplate->SetText'),
    'horror-world': ('HorrorWorldDirector.cpp','CreateStoryTowns','SetFoliageWind'),
    'sabrina': ('DZSabrinaCompanion.cpp','CalmStormByMagic','EDZSabrinaSpell::Weather'),
    'player': ('HorrorPlayer.cpp','InteractStory','SummonTornadoPreview'),
    'hud': ('HorrorHUD.cpp','GetWeatherStatus','GetQuestText'),
    'save': ('DeadZoneSaveGame.h','SabrinaQuestStage','SabrinaRitualMask'),
}
errors=[]
for label,(name,*needles) in checks.items():
    content=(SRC/name).read_text(encoding='utf-8')
    for needle in needles:
        if needle not in content: errors.append(f'{label}: missing {needle}')
    # Strip comments, strings and character literals before counting C++ braces.
    filtered=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'','',content,flags=re.S)
    bal=0
    for char in filtered:
        if char=='{':bal+=1
        if char=='}':bal-=1
        if bal<0:errors.append(f'{label}: extra closing brace');break
    if bal!=0:errors.append(f'{label}: braces balance = {bal}')
config=(ROOT/'Config/DefaultInput.ini').read_text(encoding='utf-8')
for key in ('StoryInteract','WeatherPreview','TornadoPreview'):
    if f'ActionName="{key}"' not in config:errors.append('missing input: '+key)
shader=(ROOT/'Tools/InstallLivingWeatherShadersInUnreal.py').read_text(encoding='utf-8')
for name in ('M_DZLivingFoliage','M_DZWetGround','M_DZRainStreak','M_DZTornadoMist'):
    # Concatenated name for wet materials, so match the prefix plus the stem separately.
    if name.startswith('M_DZWet'):
        if "'M_DZWet'+stem" not in shader:errors.append('missing wet shader generator')
    elif name not in shader:errors.append('missing shader '+name)
if errors:raise SystemExit('\n'.join(errors))
print('D2 STATIC CHECK PASSED: 9 C++ source groups, inputs, shader names, balanced braces. (No UE build run.)')
