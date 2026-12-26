# DEAD ZONE: ORIGIN — oprava UnrealHeaderTool

**Diagnóza podle snímku konzole uživatele:** `Source/HorrorGame/DZSabrinaCompanion.h(46)` — hodnota `AllowedClasses="SkeletalMesh"` není platný dlouhý název třídy v UE5.8.

Oprava: odstranit `meta=(AllowedClasses="SkeletalMesh")`. Vlastnost je deklarována jako `TSoftObjectPtr<USkeletalMesh>`, takže typ už je omezený přímo v C++.

### Jak ověřit na Windows

1. Zavři Unreal Editor.
2. Rozbal tento opravený projekt mimo OneDrive, doporučeno `C:\UnrealProjects\DeadZone\HorrorGame`.
3. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat`, který sestaví projekt přes nainstalovaný UE a zapíše `BUILD_ERRORS.txt` a `BUILD_FULL_LOG.txt`.
4. Pokud sestavení proběhne, otevři `.uproject` a importuj obsah přes `Tools/ImportArtInUnreal.py`.
5. Pokud se objeví nová chyba, pošli konkrétní výpis z logu. Ne každá chyba kompilace se projeví ve stejném kroku.

**Stav ověření:** Přímou kompilaci ani spuštění v Unreal Engine 5.8 nemůžeme potvrdit v tomto prostředí. Ověřena je jen oprava chybných metadat, syntaxe Python nástrojů a integrita balíčku.
