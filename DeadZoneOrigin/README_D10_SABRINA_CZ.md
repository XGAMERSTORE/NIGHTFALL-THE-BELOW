# DEAD ZONE: ORIGIN — D10 Sabrina (SKUTEČNÝ 3D MODEL)

## Co je D10
- Opravené načítání skeletální Sabriny: nová postava se aktivuje **pouze když existují kompatibilní animace Idle a Walk**.
- Nový systém animuje skutečný lidský skelet, přepíná stání/chůzi s hysterezí a skryje staré hranaté části těla.
- Pokud je nainstalovaný D7 Hiker (rig+Idle+Walk), může se použít jako **dočasná, realisticky proporční náhrada člověka**.
- Vlastní model Sabriny má vždy přednost před dočasným D7 Hiker.
- Kouzla, AI, dialogy, příběhová linka a možnost přivolat Sabrinu zůstávají zachované.

## Co D10 není
PNG obrázek Sabriny není skinned 3D mesh, a nejde ho prostě vložit do Unreal jako animovanou postavu.
D7 Hiker není filmová Sabrina ani model podle herečky. Pro shodu s vizuální předlohou je potřeba **samostatný kompatibilní humanoidní model s krátkými blond vlasy a červeným kabátem**, ke kterému máš právo použití, a vlastní skinning / animace.
Ani tento ZIP nemá hotový fotorealistický filmový mesh; kód ho umí bezpečně převzít po importu.

## Ověření v Unreal Engine
1. Otevři `HorrorGame.uproject` v UE 5.8.
2. Tools > Execute Python Script > `Tools/D10CheckSabrinaInUnreal.py`.
3. Jestli je READY u custom cinematic outfit, hra použije tuto postavu.
4. Jestli je READY pouze u D7 Hiker, použije prozatím generickou lidskou postavu.
5. Jestli jsou obě NOT READY, zůstane stará procedurální postava bez rizika T-pózy.

## Import vlastní podoby
Vlož kompatibilní FBX do `SourceArt/D10Sabrina/`:
- Sabrina.fbx (skinned rig, vlastní/legálně získaný model)
- Sabrina_Idle.fbx (Idle animace se stejnou kostrou)
- Sabrina_Walk.fbx (Walk animace se stejnou kostrou)

Pak spusť `Tools/D10ImportSabrinaInUnreal.py` v Unreal Editoru a následně kontrolní skript.

## Instalace záplaty
Rozbal ZIP tak, aby složka HorrorGame obsahovala `Source/HorrorGame/DZSabrinaCompanion.cpp` a `.h`.
Zavři Editor, spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat`, po úspěšné kompilaci otevři projekt.

## Stav ověření
D10 prošlo pouze statickou kontrolou skriptů, zdrojového kódu a integrity ZIPů. Build a animace v běžícím UE 5.8 nebyly ověřeny.

## Referenční návrh
`SourceArt/References/D10_Sabrina_Vizualni_Predloha_POUZE_PNG.png` je ilustrace žádaného vzhledu (blond mikádo, vínový kabát, tmavé oblečení, kniha). **Není to 3D mesh, není animovaná a automatický import ji nepřevede na model.**
