# DEAD ZONE D4 — rychlý návod

D4 je pokračování D3. Nahradí pouze animaci a pohyb obyvatel městeček, nemaže počasí, hnízda ani příběh Sabriny.

## Instalace
1. Zálohuj složku `HorrorGame`.
2. Rozbal **D4 rychlou záplatu** do složky, kde je `HorrorGame.uproject`; přepiš stejnojmenné soubory.
3. Zavři Unreal Editor, spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat`.
4. Po úspěšné kompilaci otevři projekt v Unreal Engine 5.8 a vyzkoušej F9 (Greendale → Riverdale → základna).
5. Pro vizuálně lepší již vložené segmentované modely v Tools → Execute Python Script spusť `Tools/ImportCharactersInUnreal.py`.
6. Pro plnohodnotné skeletální animace potřebuješ FBX rig + klipy. Viz `README_D4_CZ.md`. Připrav soubory v `SourceArt/RiggedTownResidents`, potom spusť `Tools/ImportD4RiggedNPCInUnreal.py` a `Tools/D4CheckRiggedAssetsInUnreal.py`.
7. Pro skutečné plánování cest dej do herní mapy NavMeshBoundsVolume (nad ulicemi) a nastav Dynamic. Bez navmesh běží fallback pohybu.

## Co lze ověřit hned
- obyvatelům se během chůze hýbou paže a nohy, nemají jen pohupující se trup
- při zombie přepnou na rychlejší útěk a při bouři se schovávají
- F6 dialogy a F9 teleport nadále fungují
- v UE Output Log zkontroluj výsledek `D4CheckRiggedAssetsInUnreal.py`

## Důležité
Tady proběhly jen offline testy syntaxe a návazností. **Unreal 5.8 build, import FBX, animace a NavMesh je třeba ověřit na PC.** Quaternius CC0 zdroje (viz detailní README) jsou stylizované, ne fotorealistické.
