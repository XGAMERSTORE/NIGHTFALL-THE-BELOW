# DEAD ZONE: ORIGIN — D7: postavy bez geometrických náhražek

## Co se změnilo

C++ postav `DZStoryNPC` nyní přednostně vyhledá čtyři rozdílné **skeletální** lidské modely:

- `SK_D7_CasualWalker` — civilista v mikině
- `SK_D7_Hiker` — žena v outdoorovém oblečení, zatím dočasná náhrada pro některé role
- `SK_D7_DogWalker` — starší obyvatel v bundě a čepici
- `SK_D7_RoadWorker` — muž v pracovní vestě a helmě

Každá postava se **přepne pouze v případě**, že v Unreal Content Browseru existují její skeletální model a animace `Idle`, `Walk` se shodnou kostrou. Jinak D6 zůstane jako fallback — *nikdy neúmyslná T-póza*. Při útěku zatím běží urychlená animace chůze, ne nový motion capture běh.

## Instalace v pěti krocích

1. Rozbal D7 záplatu do stejné struktury projektu `HorrorGame`. Nejprve zazálohuj původní zdroje.
2. Zavři editor a spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat` (C++ změny).
3. **Dvojklikem** spusť `HorrorGame/D7_STAHNOUT_MODELY.bat`. Ten stáhne 4 CC0 GLB s **ověřením SHA-256 z tevy.dev/models.json** a převede je přes nainstalovaný Blender na FBX. Počítač musí mít internet, Python 3 a Blender 4.x (případně `BLENDER_EXE` nastavenou na úplnou cestu k blender.exe).
4. V **Unreal Editor → Tools → Execute Python Script** vyber `HorrorGame/Tools/D7ImportRealCharactersInUnreal.py`.
5. Spusť `D7CheckCharactersInUnreal.py`. V Output Logu hledej 4x `READY` a ve `Saved/D7_Character_Import_Report.json` ověř výsledky. Potom **Play** a **F9** do Greendale nebo Riverdale. Při úspěšném načtení je v Output Logu `D7 REAL NPC`.

Některé verze Unreal Interchange/FBX importéru pojmenují importované animace jinak. Instalační skript se snaží názvy sjednotit, **ale pokud nepoužije správnou kostru, nezapne nový model**. Pošli Output Log + `D7_Character_Import_Report.json`.

## Ověřené zdroje

- https://tevy.dev/models/casual-walker
- https://tevy.dev/models/hiker
- https://tevy.dev/models/dog-walker
- https://tevy.dev/models/road-worker
- https://tevy.dev/models.json

Tevy v době přípravy označuje tyto modely jako `CC0-1.0`, s 56kosterní humanoidní kostrou, 4 klipy `idle`, `walk`, `wave`, `look_around`. Modely z katalogu jsou externí a **v tomto ZIPu nejsou přibalené**. Stáhnou se až na uživatelově počítači; zdrojová data se kontrolují proti oficiálním SHA-256.

## Co zatím NENÍ hotové

- Model hlavního hráče, zombie, mutantů a Sabriny není touto záplatou automaticky nahrazen novým externím modelem.
- U čarodějnic jde zatím o turistický outfit, ne seriálový kostým; pro skutečnou vizuální identitu bude potřeba samostatný asset a animační rig.
- Nejde o AAA fotorealismus. D7 přidává konkrétní modelový pipeline a možnost vyměnit NPC bez dalších geometrických figurín.
- Python import a C++ kompilaci zatím nelze v našem prostředí ověřit v Unreal Engine 5.8. Skripty obsahují kontrolní výpisy a nikdy nevynucují T-pózu.
