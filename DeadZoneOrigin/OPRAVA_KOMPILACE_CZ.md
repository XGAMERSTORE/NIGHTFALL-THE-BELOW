# DEAD ZONE — diagnostika chyby „HorrorGame could not be compiled“

**Z obrázku není vidět přesná chyba C++.** Tato verze neprohlašuje hru za opravenou; přidává průkaznou diagnostiku a připravuje build target na UE5.8.

## Postup pro Windows

1. **Zavři Unreal Editor.** Rozbal celý ZIP do `C:\UnrealProjects\DeadZone\HorrorGame` (nedávej ho na OneDrive ani přímo do složky s enginem).
2. Zkontroluj, že máš v PC Unreal Engine **5.8** a Visual Studio s komponentou **Desktop development with C++** a Windows 10/11 SDK.
3. Poklepej na `SESTAVIT_A_ZJISTIT_CHYBU.bat`. Tento skript se nic nesnaží smazat, jen spustí UnrealBuildTool a zapíše výstup.
4. Pokud sestavení skončí chybou, pošli mi soubor **`BUILD_ERRORS.txt`** z adresáře HorrorGame. Pokud chyby nejsou dostatečné, pošli **`BUILD_FULL_LOG.txt`**.
5. Pokud sestavení proběhne, spusť `HorrorGame.uproject` a pak `Tools/ImportArtInUnreal.py` v editoru, aby se vygenerovaly materiály a dekorace.

Pokud se bat soubor nedostane k enginu, nastav proměnnou `UE_ROOT` na adresář svého `UE_5.8` a spusť ho znovu.

## Co se v této verzi upravilo

- `HorrorGame.Target.cs` a `HorrorGameEditor.Target.cs` používají `BuildSettingsVersion.V7` a `EngineIncludeOrderVersion.Unreal5_8`.
- Import prostředí nyní při opakovaném spuštění nenastavuje materiálový graf přes nejistou verzi Python API.
- Nová Windows diagnostika identifikuje engine, MSVC a SDK a vytáhne chyby kompilátoru.

## Opravdu víme, proč to u tebe spadlo?

Ne. Hláška na screenshotu je obecná. Rozhodující je první konkrétní chyba v build logu, kterou skript poskytne. V tomto prostředí nemáme Unreal Engine / UnrealBuildTool ani Visual Studio pro skutečnou kompilaci projektu.
