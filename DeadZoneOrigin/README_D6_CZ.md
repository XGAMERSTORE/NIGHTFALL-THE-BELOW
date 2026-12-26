# DEAD ZONE: ORIGIN — D6: Skeletální postavy a plynulá chůze

## Nové skutečné zdrojové změny

1. **C++ používá 1D Blend Space** `BS_TownLocomotion`, pokud byl správně vytvořen.
2. **Pózy Idle / Walk / Run se míchají podle skutečné rychlosti NPC** (`0..260 cm/s`). Při zrychlování už nemusejí přeskakovat mezi jednotlivými animacemi.
3. Pokud BlenderSpace chybí, ponechává se D4/D5 režim jednotlivých klipů; pokud nejsou ani kompatibilní klipy, zůstává kloubová náhrada z předchozí verze.
4. **Podpora 3 variant postavy:** čarodějnice, strážce a léčitel. Použije se jedině model se stejnou kostrou; jinak bezpečně původní model.
5. **Úspora výkonu:** blízké NPC se aktualizují po 0,15 s; vzdálenější méně často. Skeletální animace se mimo aktivní oblast pozastaví.
6. **Editorový importér** vytvoří Blend Space automaticky z kompatibilních FBX klipů a odmítá jiné skeletony. Nepřepisuje existující úspěšně naimportované modely.

## Co musíte skutečně dodat, aby lidé nevypadali jako geometrie

Provedení kostry a animací musí být kompatibilní a licenčně použitelné. Zdroj **Quaternius Universal Base Characters (CC0)** je zdarma, ale má stylizovaný vzhled. Lze jej použít pro prvotní animaci, **nejde o fotorealistický AAA model**.

- https://quaternius.com/packs/universalbasecharacters.html
- https://quaternius.com/packs/universalanimationlibrary.html
- Dokumentace Blend Spaces: https://dev.epicgames.com/documentation/en-us/unreal-engine/blend-spaces-in-animation-blueprints-in-unreal-engine

Souborům po stažení musíš přiřadit názvy:

| Soubor | Význam |
|---|---|
| `SourceArt/RiggedTownResidents/Resident.fbx` | Kompletní člověk se skeletonem |
| `SourceArt/RiggedTownResidents/Idle.fbx` | Smyčka stání |
| `SourceArt/RiggedTownResidents/Walk.fbx` | Smyčka chůze |
| `SourceArt/RiggedTownResidents/Run.fbx` | Smyčka běhu |
| `SourceArt/RiggedTownResidents/Witch.fbx` | Volitelná čarodějnice na stejném skeletonu |
| `SourceArt/RiggedTownResidents/Guard.fbx` | Volitelný hlídač na stejném skeletonu |
| `SourceArt/RiggedTownResidents/Medic.fbx` | Volitelný léčitel na stejném skeletonu |

**Důležité:** Pojmenování souborů nestačí. Pokud mají animace nebo oblečené postavy jiné skeletony, retargetuj je v Unreal Editoru nebo reexportuj ze stejného rigu. Skript nemůže sám správně retargetovat libovolnou souborovou sadu. Doporučuje se nejdříve importovat **jednu postavu a jeden kompatibilní animační set**, ověřit ho a teprve pak doplňovat kostýmy.

## Instalace D6

1. Zavři Unreal Engine a zálohuj projekt + `Saved/SaveGames`.
2. Rozbal záplatu do **nadřazené složky** projektu. ZIP začíná adresářem `HorrorGame/`.
3. Spusť `HorrorGame/SESTAVIT_A_ZJISTIT_CHYBU.bat`.
4. Otevři `HorrorGame.uproject` v UE 5.8.
5. Do uvedené složky vlož kompatibilní FBX soubory.
6. Z nabídky **Tools → Execute Python Script** spusť `Tools/D6InstallResidentLocomotionInUnreal.py`.
7. Pak spusť `Tools/D6CheckResidentAssetsInUnreal.py`. V Output Log musí být **D6 smooth locomotion ready: YES**.
8. Zastav Play, spusť znovu a přes F9 přejdi do městečka. V Output Log hledej `D6 NPC ... BLEND SPACE`.

Pokud **nejsou** FBX modely, importer jen vypíše jejich absenci a původní hra funguje se starými modely. Instalátor neslibuje automatické stažení licenčně neprověřených souborů.

## Omezení a kontrola

- Testy Python syntaxe a zdrojových kontraktů lze provést offline.
- **Sestavení UE 5.8 a reálný vizuální výsledek nebyly ověřeny** v prostředí tohoto ZIPu.
- Automatický script `BlendSpace1D` používá Python Editor API (může se lišit dle konfigurace UE). Při chybě vytvoření smaže pouze nově vytvořený neplatný Blend Space, nikoli už existující assety.
- Před publikací hry se musí doplnit motion matching, foot IK, vyhýbání kolizím, kvalitní rig a animace všech NPC, optimalizace LOD, materiály a otestovat výkon.
