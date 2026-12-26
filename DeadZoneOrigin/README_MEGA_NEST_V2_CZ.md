# DEAD ZONE: ORIGIN — Průchozí kopule Los Demonios-style (originální herní mechanika)

**Toto je C++ modifikace již existujícího projektu, ne renderovaný obrázek.**

## Hraní
- Průchozí slabě viditelná průsvitná kopule o poloměru 170 m.
- 4 zničitelné venkovní výrůstky, poté se otevře západní brána.
- Centrální místnost s chodbou, stěnami, sloupy, organickými žebry.
- 3 vnitřní organické uzly; zničitelné až po zbourání vnější obrany.
- Odkryté srdce lze potom zničit; nákaza zmizí a zóna se uloží jako vyčištěná.
- Vlny zombie zůstávají spojené s původním spawnerem; oblast u komory má pravidelný infekční puls.
- HUD ukazuje probíhající fázi a Tab mapa odlišuje mega zóny fialově.

## Jak nainstalovat
1. Rozbal ZIP do vlastní projektové složky mimo OneDrive.
2. V Unreal Engine 5.8 nejprve sestav projekt `SESTAVIT_A_ZJISTIT_CHYBU.bat`.
3. Otevři `HorrorGame.uproject` a zapni Python Editor Script Plugin.
4. Tools → Execute Python Script → `Tools/InstallMegaNestArtInUnreal.py`.
5. Po importu zastav a spusť PIE (Play) znovu.

Pro hlavní realistické PBR modely stromů/skal lze navíc spustit
`Tools/InstallRealisticWebAssetsInUnreal.py`, který stahuje modely z Poly Haven do *vašeho* projektu.

## Pokud je kopule neviditelná
Tak to má být, dokud neexistuje opravdu **Translucent** Unreal materiál
`/Game/Production/MegaNest/M_AlmostInvisibleMembrane`.
Skript `InstallMegaNestArtInUnreal.py` ho vytvoří. Bez něj C++ neukáže náhradní bílou kouli.

## Obsah v ZIPu
- C++: `DZMegaNestZone`, `DZNestWeakPoint`, upravené `HorrorSpawner`, `HorrorCore`, `HorrorGameMode`, `HorrorHUD`.
- SourceArt/MegaNest: pět vlastních .obj organických modelů, PBR textury.
- Tools/InstallMegaNestArtInUnreal.py: import OBJ a tvorba neblokující průsvitné membrány.
- `ROADMAP_AAA_CZ.md`: podrobný inventář všech existujících prvků mapy a priorit.

## Omezení
- V tomto prostředí nebyl dostupný Unreal Engine 5.8. Není ověřeno, že C++ build prošel ani že exportované OBJ Unreal skutečně importuje.
- Originální procedurální OBJ jsou lepší podklad než holé kostky, ale nejsou fotogrammetrickou kvalitou. AAA vizuál vyžaduje další profesionální modely, materiály, animace, optimalizaci.
- Mezifáze hnízda nejsou samostatně ukládány; zatím se ukládá pouze dokončení celého hnízda.
