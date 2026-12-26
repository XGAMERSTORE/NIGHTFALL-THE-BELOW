# DEAD ZONE: ORIGIN — D4 / ANIMOVANÍ OBYVATELÉ A POHYB PO MĚSTECH

## Co je nové v C++

- Obyvatelé Greendale a Riverdale mají pohyblivé klouby rukou a nohou a používají existující modely `SM_Survivor_*`, pokud byly naimportovány z předchozího `ImportCharactersInUnreal.py`.
- Pokud v UE existuje kompatibilní `SkeletalMesh` **a všechny tři animační sekvence** (idle, walk, run), zapne se skutečná skeletální animace. V opačném případě zůstává funkční jednoduchá kloubová animace.
- Pro pohyb se vyhledává cesta přes `UNavigationSystemV1` (Recast NavMesh) a používají se waypointy. Bez NavMesh se automaticky použije původní jednoduché vyhýbání překážkám a nově i kapslové testy kolize.
- Při útěku před zombie se přepíná animace běhu; při rozhovoru nebo zastavení je animace idle. Zůstávají D3 dialogy a úkoly.

## Pozor: profesionální rigy nejsou součástí ZIPu

D4 obsahuje funkční C++ konektor, instalační skript a kloubovou náhradní animaci; **neobsahuje filmově realistickou rigovanou postavu**. Kvalitní externí modely a kompatibilní animační klipy je nutné legálně získat a naimportovat.

CC0 zdroje vhodné jako výchozí prototypy:
- Quaternius Universal Base Characters: https://quaternius.com/packs/universalbasecharacters.html
- Quaternius Universal Animation Library: https://quaternius.com/packs/universalanimationlibrary.html

Tyto zdroje jsou stylizované, nikoli fotorealistické; po importu bude třeba retargeting a materiálové úpravy.

## Jak zapnout skutečné animace z FBX

1. Vyber rigovaný model postavy `Resident.fbx` a vytvoř nebo vyexportuj ze **stejného skeletonu** `Idle.fbx`, `Walk.fbx`, `Run.fbx`. V UE musí jít o animace *in-place* (pohyb herní postavy řídí C++).
2. Vlož tyto čtyři FBX do `HorrorGame/SourceArt/RiggedTownResidents`.
3. Otevři `HorrorGame.uproject` a v Unreal Editoru vyber **Tools → Execute Python Script → `Tools/ImportD4RiggedNPCInUnreal.py`**.
4. Ověř výsledek pomocí `Tools/D4CheckRiggedAssetsInUnreal.py` a znovu spusť Play.
5. C++ očekává konkrétní Unreal assety v `/Game/Production/Characters/`: `SK_TownResident`, `A_TownIdle`, `A_TownWalk`, `A_TownRun`. Všechny musí odkazovat na jeden skeleton.
6. Při odlišných kostrách použij UE IK Retargeter a exportuj výsledné tři sekvence na skeleton obyvatel.

## Navigace

**NavMesh není automaticky součástí ZIP projektu.** Pro skutečnou navigaci po navmesh v Unreal Editoru otevři herní level, přidej **NavMeshBoundsVolume** nad ulicemi Greendale a Riverdale a nastav Recast Runtime Generation = Dynamic. Klávesa **P** v editoru zobrazuje navigační plochy. Pokud neexistuje NavMesh, obyvatelé používají fallback řízení pohybu (funkční, ale omezené).

**Pro test městeček stiskni F9 v PIE:** Greendale → Riverdale → základna.

## Stav ověření

Statická kontrola změněných souborů a Python syntaxe může proběhnout offline. Kompilaci ani skutečnou animaci v Unreal Engine 5.8 tady ověřit nelze; jejich úspěch musí potvrdit build a test v Unreal Editoru.
