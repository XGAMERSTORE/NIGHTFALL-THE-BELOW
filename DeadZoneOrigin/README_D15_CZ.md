# DEAD ZONE: ORIGIN — D15, detailní hratelná čarodějka
26. 12. 2026 | Unreal Engine 5.8 | Windows PC

## Co je nové
- Skutečně stažená, originálně navržená čarodějka Grab3D (CC0 1.0, AI-assisted), nikoli model seriálové postavy či herečky. Má 300 000 trojúhelníků, 24 kostí a čtyři 2048 × 2048 PBR mapy v rigované variantě.
- Zdrojový GLB i připravený FBX jsou přibaleny. Chůze a běh pocházejí ze zdrojového modelu, stání a kouzlení jsou nově vytvořené animace. Nejde o MetaHuman ani plně fotorealistický model s facial rigem; oblečení je fantasy, nikoli filmový kostým.
- Všechny FBX jsem zpětně načetl v Blenderu 4.3.2; skelet shodný s modelem. Náhled je skutečný render nového GLB v Blenderu, ne screenshot z Unreal.
- Import vytváří 4 samostatné PBR mapy s materiálem, mění výchozí postavu pouze při kompatibilních klipových animacích a přiřazeném materiálu. D13/legacy fallback zůstává.
- Salem, původních 15 kouzel, save, vozidla, svět a grafické profily D14 jsou zachovány.

## Pro rychlou instalaci (D15 již obsahuje FBX a textury)
1. Rozbal kompletní ZIP do nové složky. Ponech starý D14 i zálohu save pozic.
2. V HorrorGame spusť SESTAVIT_A_ZJISTIT_CHYBU.bat. Unreal 5.8 a MSVC jsou nutné.
3. Otevři HorrorGame.uproject, Tools > Execute Python Script > Tools/D15ImportWitchInUnreal.py.
4. Výstupní log musí obsahovat READY. Zastav a znovu spusť Play.
5. Úplná instalace prostředí: INSTALOVAT_VSE.bat a Tools/DEAD_ZONE_INSTALOVAT_VSE.py v editoru. F4 Epic, F5 Cinematic, V přepnutí pohledu.
6. Pokud se postava neotočí správně nebo je nesprávná výška/krok, je potřeba ověřit import a orientaci v editoru. D15 model se automaticky nepoužije, pokud jsou klipy či materiál nekompletní.

## Zdroj a licence
- https://grab3d.com/models/characters/witch/
- https://grab3d.com/dl/witch-rigged/witch-rigged.glb
- CC0 1.0: SourceArt/D15Witch/LICENSE.txt; poskytovatel uvádí použití generativní AI (Meshy), následně úpravy v Blenderu. Případné zveřejnění obsahu AI je nutné řešit dle pravidel platformy.
- SHA256 zdrojového GLB: 8e3bfc4c5969ef4b2c88f25a1122709ad3cd728c87b744af60519560d634c63d
- D15DownloadWitch.py ověřuje přesný zdroj; D15PrepareWitch_Blender.py jej převádí na FBX. D15VerifyFBX_Blender.py testuje načtení.
- MetaHuman pro budoucí vlastní photorealistic hero postavu: vyžaduje Unreal Editor s MetaHuman Creator Core Data a dokončení postavy přímo v editoru (https://dev.epicgames.com/documentation/metahuman/metahuman-creator-in-unreal-engine).

## Stav
Statický audit C++ vazeb a Python syntaxe prošel. Blender ověřil geometrii a shodu kostí všech FBX, ale Unreal 5.8 Editor/Windows toolchain tu není. Kompilace, PBR import, výsledná animace ve hře, orientace a FPS nejsou ověřeny. Zdrojová hra není hotové EXE.
