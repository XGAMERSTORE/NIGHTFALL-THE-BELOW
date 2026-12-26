# DEAD ZONE — D1: Hratelnost, checkpointy a terénní spawning

## Co bylo přímo opraveno

1. **Průběžné ukládání mega hnízd:** každé zničené vnější a vnitřní slabé místo má unikátní klíč a uloží se do původního slotu `DeadZoneAutosave`. Načtení už nebude obnovovat zničené výrůstky. Jde o rozšíření původního SaveGame, starší uložené hry s prázdným polem zůstávají použitelné.
2. **Tři úrovně obrany:** hnízdo spawnuje rychlejší vlny po průniku do komory a při odhalení jádra. Limit živých nepřátel brání nekonečnému hromadění na mapě.
3. **Přesnější spawn:** zombie se umisťují podle `TerrainHeightAt`, nikoliv pevně k výšce hnízda, a nespawnují se hráči přímo pod nohama.
4. **Směrová navigace:** HUD ukazuje směrem k nejbližšímu aktuálnímu výrůstku nebo jádru, ne jen ke středu kopule.
5. **Kontrola stavu hry:** přidán nezávislý test `Tools/MegaNestD1Audit.py` a záznam událostí ve výstupním logu.

## Test na tvém PC

1. Zálohuj složku `HorrorGame/Saved/SaveGames` (uložené pozice) před prvním spuštěním nové verze.
2. Zavři Unreal Engine, rozbal ZIP do kořenové složky `HorrorGame` a přepiš uvedené soubory.
3. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat`.
4. Ve hře najdi mega hnízdo, znič **jeden vnější výrůstek**, ukonči hru a znovu spusť. Po načtení musí zůstat zničený.
5. Pokračuj do vnitřní komory: intenzita nepřátel se zvýší a jádro se odemkne po zničení vnitřních uzlů.
6. Ve `Output Log` hledej zprávy `DEAD ZONE: saved mega nest growth ...` a `DEAD ZONE: nest ... stage ...`.

## Omezení

Offline kontrola Pythonem není kompilace ani běh Unreal Engine 5.8. Animace zombie, kvalita skenovaných modelů a FPS zůstávají úkolem dalších kroků. D1 netvrdí, že jde o hotovou AAA hru.
