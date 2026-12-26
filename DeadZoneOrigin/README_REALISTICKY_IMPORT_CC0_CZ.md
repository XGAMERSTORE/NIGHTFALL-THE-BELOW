# DEAD ZONE — Realistic Web Assets Edition (UE 5.8)

## Co tato edice SKUTEČNĚ obsahuje

Přímo ve zdrojovém kódu Unreal projektu je nyní zapojeno načítání **profesionálních PBR materiálů a skutečných FBX 3D modelů** z jejich pevných cest v Content Browseru. Načítání funguje tak, že importované modely mají přednost před původními válci/kužely/kostkami. Pokud import neproběhne, zůstávají původní náhradní modely, aby bylo možné projekt spustit.

Projekt **neobsahuje stažené soubory Poly Haven**. Tady v prostředí asistenta nebylo možné stáhnout jejich binární soubory (síťové omezení). Připravený skript je skutečně stáhne z oficiálních zdrojů **na počítači uživatele**, kde poběží Unreal Editor s internetem.

## Instalace do hry na Windows

1. Vypni Unreal Editor. Rozbal ZIP do nové složky mimo OneDrive, např. `C:\UnrealProjects\HorrorGame`.
2. Když se před sestavením zobrazí hláška chyby, spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat` a uchovej `BUILD_ERRORS.txt`.
3. Po úspěšném sestavení otevři `HorrorGame.uproject` v Unreal Engine 5.8.
4. V Unreal Editoru povol **Python Editor Script Plugin** (v .uproject je aktivní).
5. Spusť základní import `Tools/ImportArtInUnreal.py` (jen pokud ještě nemáš v Content Browseru `Generated/Materials/M_Ground`).
6. Vyber **Tools → Execute Python Script** a pak **`Tools/InstallRealisticWebAssetsInUnreal.py`**.
7. Sleduj **Window → Developer Tools → Output Log**. Nástroj stáhne oficiální CC0 assety Poly Haven, provede import FBX a z PBR map sestaví Unreal materiály.
8. Ujisti se, že se v Content Browseru nachází `Production/Environment/SM_IslandTree01` a `Production/Materials/M_Prod_Ground`.
9. Zastav a znovu spusť Play (PIE), protože C++ aktéři načítají modely při generování světa. Nové stromy a skály se zobrazí až po restartu PIE.

Stažení vyžaduje připojení k internetu na uživatelově počítači. Soubory a stav najdeš ve složce `SourceArt/PolyHavenDownloads/DOWNLOAD_REPORT.json`. Soubory se ukládají lokálně a do veřejného GitHub repozitáře se neposílají.

## Ověřené zdroje / skutečné modely

| Role | Poly Haven | Typ | Cílový model/materiál |
|---|---|---|---|
| Celé stromy | https://polyhaven.com/a/island_tree_01 | FBX (1K) | `/Game/Production/Environment/SM_IslandTree01` |
| Mechové balvany | https://polyhaven.com/a/rock_moss_set_01 | FBX (1K) | `/Game/Production/Environment/SM_RockMossSet01` |
| Opuštěná auta jako kulisa | https://polyhaven.com/a/covered_car | FBX (1K) | `/Game/Production/Environment/SM_CoveredCar` |
| Rezavé sudy | https://polyhaven.com/a/Barrel_01 | FBX (1K) | `/Game/Production/Environment/SM_Barrel01` |
| Mrtvé stromy | https://polyhaven.com/a/dead_tree_trunk_02 | FBX (1K) | `/Game/Production/Environment/SM_DeadTrunk02` |
| Tráva/lesní zem | https://polyhaven.com/a/leafy_grass | Diffuse+Normal+Roughness | `/Game/Production/Materials/M_Prod_Ground` |
| Skály a kamenitý terén | https://polyhaven.com/a/rock_ground_02 | PBR | `/Game/Production/Materials/M_Prod_Rock` |
| Silnice | https://polyhaven.com/a/asphalt_02 | PBR | `/Game/Production/Materials/M_Prod_Road` |
| Budovy a omítka | https://polyhaven.com/a/cracked_concrete_wall | PBR | `/Game/Production/Materials/M_Prod_Concrete` |
| Pláž | https://polyhaven.com/a/coast_sand_rocks_02 | PBR | `/Game/Production/Materials/M_Prod_CoastalSand` |
| Druhá půda | https://polyhaven.com/a/sparse_grass | PBR | `/Game/Production/Materials/M_Prod_Soil` |

Všechny uvedené **Poly Haven** assety jsou **CC0**. Oficiální licence: https://polyhaven.com/license . Pro použití jejich živého API uvádíme zdroj: **Powered by Poly Haven**. Oficiální podmínky API: https://polyhaven.com/our-api.

## Co to NENÍ

- Není to automaticky celá hotová AAA hra. Stažené modely se objeví **až po spuštění importního skriptu v Unreal Editoru na PC**.
- PBR textura opravuje detail povrchů, ale nezlepší tvar kostkových domů. Pro ty je nutná další výměna 3D architektury.
- Opuštěná zakrytá auta jsou statické kulisy, ne nové fyzikálně řízené vozidlo. Staré herní buggy/náklaďák/vrtulník zůstávají, dokud nezískáme kompatibilní modely.
- Hlavní postavu, Sabrinu a zombie stále nelze nahradit pouze statickými objekty. Vyžadují vlastní **Skeletal Mesh s rigem a Animation Blueprintem**, např. MetaHuman a licencované Fab modely. Hra už pro ně má připravené importní sloty; nepoužívej nelegálně získané herní/seriálové modely.
- Zde nebyla testována kompilace v Windows Unreal Engine, shader compilation ani živý import z internetu. Skripty byly staticky zkontrolovány, ale použité Unreal API může vyžadovat úpravu podle konkrétní instalace.

### Co dělat, když import selže

Otevři `Output Log` a najdi řádky `DEAD ZONE` nebo pošli soubor `SourceArt/PolyHavenDownloads/DOWNLOAD_REPORT.json`. Pokud chybí model v `Production/Environment`, hra stále ukáže náhradní kužely. Pokud chybí `M_Prod_Ground`, použije starý `M_Ground`.

### Výkon

Fotogrammetrické stromy jsou podstatně těžší než jednoduché kužely. Kód proto používá **HISM**, dosahové culling nastavení a automatický limit 1700 instancí vysoce detailních stromů. Na menších GPU snižuj počet stromů a kvalitu stínování.
