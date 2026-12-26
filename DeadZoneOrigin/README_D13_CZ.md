# DEAD ZONE: ORIGIN — D13: pohyblivé vlasy, kabát a mrkání

Toto je **skutečná úprava animační kostry a zdrojového kódu**, nikoli obrázek.

## Obsah
- 6 pomocných kostí: levá/pravá strana vlasů, dva cípy kabátu a dvě mrkací kosti
- doplňkové animované pohyby v klidové, chůzové a kouzelné animaci
- krátké mrknutí v idle smyčce (zjednodušené smrštění očí, nikoli detailní mimika obličeje)
- samostatná cesta `/Game/Production/Characters/SabrinaD13/`, aby import **nepřepsal** D12 kostru
- C++ při úspěšném ověření použije D13, jinak zachová starší D12 model a animace

## Postup
1. Zazálohuj projekt, zavři Unreal Editor.
2. Rozbal záplatu do složky nad `HorrorGame`, aby se zachovaly cesty.
3. Spusť `D13_VYTVOR_SABRINU.bat` (Blender 4.x/5.x).
4. Po exportu musí vzniknout `SourceArt/D10Sabrina/Sabrina.fbx`, `Sabrina_Idle.fbx`, `Sabrina_Walk.fbx`, `Sabrina_Cast.fbx`.
5. Přes `Tools -> Execute Python Script` spusť `Tools/D13ImportSabrinaInUnreal.py` a `Tools/D13CheckSabrinaInUnreal.py`.
6. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat` a Play.

## Omezení
- Vlasy a kabát používají **klíčovanou animaci pomocných kostí**; není to fyzikální simulace látky ani vlasů.
- Mrkání je stylizované, nejde o plnohodnotný facial rig ani lip-sync.
- Model je stále stylizovaný a skutečný Blender/Unreal export **nebyl v tomto prostředí proveden**.
- Při další aktualizaci po D13 je potřeba zachovat nové C++ větvení i všechny čtyři animační soubory.
