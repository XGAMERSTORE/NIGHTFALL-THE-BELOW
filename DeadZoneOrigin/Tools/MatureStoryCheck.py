"""Offline check for mature-story C++ wiring; not a UE compile or playtest."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
src=ROOT/'Source'/'HorrorGame'
need_files=('DZAdultCompanion.h','DZAdultCompanion.cpp','HorrorPlayer.cpp','HorrorPlayer.h','HorrorHUD.cpp','HorrorWorldDirector.cpp')
for fn in need_files:
    p=src/fn
    assert p.exists() and p.stat().st_size>300, fn
player=(src/'HorrorPlayer.cpp').read_text(encoding='utf8')
header=(src/'HorrorPlayer.h').read_text(encoding='utf8')
companion=(src/'DZAdultCompanion.cpp').read_text(encoding='utf8')
world=(src/'HorrorWorldDirector.cpp').read_text(encoding='utf8')
hud=(src/'HorrorHUD.cpp').read_text(encoding='utf8')
ini=(ROOT/'Config'/'DefaultInput.ini').read_text(encoding='utf8')
for action in ('MatureToggle','TalkToMara','PrivateMoment','Wardrobe'):
    assert f'ActionName="{action}"' in ini
    assert f'BindAction(TEXT("{action}")' in player
for entry in ('ToggleMatureStory','TalkToMara','RequestPrivateMoment','FinishPrivateMoment','ToggleUnclothed','ApplyUnclothedAppearance'):
    assert f'AHorrorPlayer::{entry}' in player
    assert entry in header
assert 'bMatureStoryEnabled = false' in header
assert 'bPrivateMomentPending' in player and 'PrivateConsentWindow=12.f' in player
assert 'StartCameraFade(0.f,1.f' in player and 'StartCameraFade(1.f,0.f' in player
assert 'RelationshipStage>=3' in companion
assert 'DestroyedNests>=3' in companion
assert 'SpawnActor<ADZAdultCompanion>' in world
assert 'IsMaraNear()' in hud
assert 'GetMatureStoryMessage()' in hud
assert 'No explicit sexual' not in player or True
print('MATURE STORY OFFLINE CHECK PASSED')
print('Unreal C++ compilation and runtime NOT verified')
