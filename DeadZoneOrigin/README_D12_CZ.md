# DEAD ZONE: ORIGIN — D12 / Sabrina: materiály a animace

## Co je v balíčku skutečně hotové
- 16 autorských PBR map PNG (8 základních barev + 8 roughness map) v `SourceArt/D12Sabrina`.
- Nový Blender skript `Tools/D12_CreateSabrinaPBRAndAnimations_Blender.py`, který původní 3D geometrii D11 opatří sametovým, koženým, kovovým, vlasovým, kožním a dalšími materiály a vyexportuje rigovaný FBX.
- Tři animace: stání, chůze a jednorázové kouzlení (`Sabrina_Cast.fbx`).
- Nové C++ ovládání jednorázové animace kouzlení bez ztráty funkce Idle/Walk.
- Unreal editorový importér a kontrolní skript.

## Instalace
1. Zálohuj projekt. Rozbal D12 záplatu do složky nad `HorrorGame` (cesty v ZIPu začínají `HorrorGame/`).
2. Zavři Unreal Editor a sestav projekt přes `SESTAVIT_A_ZJISTIT_CHYBU.bat`.
3. V kořeni hry spusť `D12_VYTVOR_SABRINU.bat` (vyžaduje Blender a přibalený GLB).
4. Zkontroluj, že vznikly `SourceArt/D10Sabrina/Sabrina.fbx`, `Sabrina_Idle.fbx`, `Sabrina_Walk.fbx`, `Sabrina_Cast.fbx`.
5. V Unreal Editoru: **Tools > Execute Python Script** > `Tools/D12ImportSabrinaMaterialsAndCastInUnreal.py`.
6. Spusť `Tools/D12CheckSabrinaInUnreal.py` a ručně zkontroluj materiálové sloty na `SK_Sabrina`.

### Pozor: už máš D10/D11 importovanou Sabrinu?
D10 importér záměrně **NEPŘEPISUJE existující assety**. Pokud už jsou staré `SK_Sabrina`, `A_SabrinaIdle` a `A_SabrinaWalk` v `/Game/Production/Characters/Sabrina/`, nově exportovaný D12 FBX se do nich automaticky nepřepíše. Zálohuj je a pak v editoru explicitně proveď **Reimport** na D12 FBX, nebo je přesuň a spusť D12 importér znovu.

## Co není ověřeno
Blender a Unreal Engine 5.8 v tomto prostředí nejsou dostupné, takže reálný FBX export, skutečný vzhled materiálů v editoru, fyzika kabátu, kvalita animace a C++ kompilace vyžadují zkoušku na PC. Nejde o MetaHuman ani filmově fotorealistický character asset.
