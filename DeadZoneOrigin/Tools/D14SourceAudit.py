"""Static source integrity checks; not an Unreal build or gameplay test."""
from pathlib import Path
import ast, json, re
root=Path(__file__).resolve().parents[1]
src=root/'Source'/'HorrorGame'
checks={}
def check(label,test):
    checks[label]=bool(test)
def read(n):return (src/n).read_text(encoding='utf-8')
p=read('HorrorPlayer.cpp');h=read('HorrorPlayer.h');m=read('HorrorPlayerMagic.cpp');c=read('DZCatFamiliar.cpp')
w=read('HorrorWorldDirector.cpp');q=read('DZStoryDirector.cpp');hud=read('HorrorHUD.cpp')
check('Unreal 5.8',json.loads((root/'HorrorGame.uproject').read_text())['EngineAssociation']=='5.8')
check('Original pawn retains survival implementation',all(f'AHorrorPlayer::{n}' in p for n in ('Fire','SaveProgress','InteractVehicle','Grapple','PlaceTurret')))
check('Witch playable rig', 'SabrinaD13/SK_Sabrina' in p and 'D8PlayerCast' in p)
check('Familiar only runtime companion', 'SpawnActor<ADZCatFamiliar>' in w and 'SpawnActor<ADZSabrinaCompanion>' not in w)
check('15 active spells', len(re.findall(r'case\s+\d+\s*:',m))==15)
check('direct player magic', 'MagicCharge-=Spell.Cost' in m and 'TickMagic(Dt)' in p)
check('familiar navigation, safety and support', all(x in c for x in ('FindPathToLocationSynchronously','OverlapBlockingTestByChannel','GrantWitchShield','GetDriver','AidCooldown=45')))
check('story and HUD familiar integration', 'ADZCatFamiliar::StaticClass()' in q and 'ADZCatFamiliar::StaticClass()' in hud)
check('input bindings have unique definitions', all((p+m).count('void AHorrorPlayer::'+x+'(')==1 for x in ('CycleSabrinaSpell','CommandSabrinaCast','CommandSabrinaFollow','CommandSabrinaSummon','GraphicsEpic','GraphicsCinematic')))
check('graphics profiles', '[ShadowQuality@Cine]' in (root/'Config/DefaultScalability.ini').read_text() and 'SetOverallScalabilityLevel(4)' in p)
for f in root.joinpath('Tools').glob('*.py'):
    try:ast.parse(f.read_text(encoding='utf-8-sig'))
    except Exception as e:check('Python syntax: '+f.name,False);print(e)
    else:check('Python syntax: '+f.name,True)
for f in ('Familiar.fbx','Familiar_Idle.fbx','Familiar_Walk.fbx'):
    path=root/'SourceArt/D14Familiar'/f
    check('FBX header: '+f, path.exists() and path.read_bytes()[:18]==b'Kaydara FBX Binary')
bad=[k for k,v in checks.items() if not v]
print(json.dumps({'passed':sum(checks.values()),'failed':bad,'scope':'static only; UE compile and gameplay not tested'},ensure_ascii=False,indent=2))
raise SystemExit(bool(bad))
