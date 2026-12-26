# DEAD ZONE: ORIGIN — Inventář světa a plán k realismu / AAA

Stav: 23. listopadu 2026. Auditem byly prošlé **zdrojové soubory Unreal projektu**. Údaje znamenají *naprogramováno v C++*, nikoliv potvrzeno funkční či vizuálně realistické ve hře. Projekt nelze v tomto prostředí spustit v Unreal Engine 5.8. Záměrný cíl je AAA úroveň, aktuální artefakt je technický prototyp.

## Vizuální inspirace

**Just Cause 4: Los Demonios** (nikoliv automaticky základní hra JC4): obří zamořené zóny s jemnou hranicí nákazy, výrůstky, útočícími potvorami a odhalovaným zdrojem infekce. Cílem je podobná dramatická struktura misí, ale vlastní světy, příběh a modely. Nekopírovat cizí assety.

## Aktuální mapa podle zdrojového kódu

| Oblast | Co je v projektu | Co ještě doladit |
| --- | --- | --- |
| Svět | Parametr 10 × 10 km (100 km²) | World Partition a streamování oblastí, profiling RAM/VRAM, foliage HLOD |
| Terén | Výšková procedurální síť 100 chunků (předvolba), kopce a horské hřebeny | PBR směs terénních vrstev, detailní skály, vegetace, správná kolize v prudkém svahu |
| Voda | Dvě řeky + hladina moře kolem ostrova | Water System, vlny, pěna, břehy, plavání, lodě, kolize a ozvučení |
| Silnice | Procedurální silniční tahy napříč mapou | Navázání na reálné reliéfy, mosty přes řeky, svodidla, značky, opotřebení povrchů |
| Města | 6 městských oblastí a velký počet dekorativních fasád | Modulární výstavba, rozmanitost, LOD, uvěřitelné ulice |
| Přístupné budovy | 86 budov (72 ve městech + 6 u startu + 8 odlehlých) | Realistické interiéry, okna, dveře, interakce, NPC, zvuk, navigace |
| Chatrče | 18 chatrčí s dveřmi, oknem a truhlami | Dřevěné/plechové 3D assety, výrazná variabilita, rozpadající se detaily |
| Úložiště | 430 kontejnerů v 86 budovách + 54 v chatrčích = 484 definovaných | PBR modely skříní, otevření, fyzické předměty na policích, inventář/ikony |
| Garáže | 8 servisních terminálů | Budovy garáží, vjezd/výjezd, mechanik, UI nákupu, parkování a ukládání vozidel |
| Vozidla | 14 počátečních vozidel + vozidla z garáží (buggy, obrněný truck, vrtulník) | Chaos Vehicle fyzika, reálné modely, kola, kabina, zvuky, ovládání, poškození |
| Zombie | Lidé, psi, jeleni, vrány a mutanti | Rig/skeleton, animace, deformace, realistické materiály, AI, pathfinding, zvuky |
| Spawnery | Až 36 hnízd dle nastavení (zápisy ze save a zóna finálního jádra mohou počet snížit) | Variabilní vzory, režim ohrožení, hnízda na správném terénu, škálování obtížnosti |
| Mega hnízda | V základním seedu až 5 kandidátů (indexy 0, 9, 18, 27, 35). Průchozí kopule, venkovní/vnitřní výrůstky, otvor do komory a chráněné jádro | Detailní biomechanické modely, boss, více komor, fáze, efekty, zničení, checkpointy |
| Finální jádro | 1 velká pevnost na severovýchodě | Přístup, filmový souboj, unikátní mechaniky, odměny a konečná sekvence |
| Stromy | Konfigurováno 6 100 procedurálních pokusů o výsadbu | Skutečné stromové modely, větve, listí, větrné animace, hustota a výkon |
| Kameny/dekorace | Procedurálně rozmístěné kameny, zamořené zeminy, totemy | Skeny/asset pack, nepravidelné rozmístění, vegetační biome, ne geometrické primitivy |
| Magie | Bojová spojenkyně Sabrina, HUD magie | Realistický rig, přechody, VFX Niagara, animace čarování, AI asistence |
| Postava hráče | Kamera, střelba, pohyb, léčení, inventář | MetaHuman/rig, locomotion, IK, animace rukou a zbraní, realistický vzhled |
| Zbraně | Pistole, puška, granáty, přebíjení | Kvalitní 3D modely, zvuky, zpětný ráz, nábojnice, ballistika, hit reakce |
| Obrana | Stavitelné věže a barikády | Lepší AI, přidělení cílů, vizuály, opravování, obranné události |
| Save/Load | Zničená hnízda, otevřené úložiště, část ekonomiky/výstroje | Ukládat mezifáze mega hnízd, stav vozidel, pozici, zničené objekty, rollback |
| HUD/Mapa | Tab mapa, výzbroj, Sabrina, nejbližší cíle, nyní i fáze mega hnízd | Moderní UI, navigace, minimapa, 3D značky, taktické plánování |
| Grafický renderer | Základní Unreal render, fallbacky primitiv | Nanite, Lumen, PBR, VSM/SM6, osvětlení, skutečné aktéry a materiály |
| Výkon/testy | Kompilace v uživatelově UE už dříve prošla do PIE, ale nové změny nejsou otestovány | Build automatizace, testovací mapa, FPS/memory budget, packaged .exe |

## Typy předmětů (skutečně uvedené v enum `EDZLootItem`)

1. Hotovost / Credits
2. Puškové náboje / RifleRounds
3. Pistolové náboje / PistolRounds
4. Lékárničky / FirstAid
5. Granáty / Grenade
6. Balistické pláty / ArmorPlate
7. Ochranná vesta / Vest
8. Helma / Helmet
9. Batoh / Backpack
10. Souprava automatické věže / TurretKit
11. Souprava barikády / BarrierKit
12. Náhradní díly / SpareParts

**Úložiště:** skříňka, šatní skříň, zdravotnická skříň, trezor se zbraněmi, vojenská bedna, zásobovací bedna, pokladna, bedna s nářadím.

## Mega hnízda — nová herní smyčka

1. Vstoupit do ~170m průchozí membránové kopule (bez kolize). Zvenku se zobrazí jen jemné fialové okraje, pokud je nainstalován materiál `M_AlmostInvisibleMembrane`.
2. Zneškodnit 4 velké vnější organické výrůstky (s vlastním zdravím). Zombie útočí ve vlnách.
3. Otevře se západní vchod do centrální komory. Vnější bariéra zmizí i kolizně.
4. Zničit 3 chráněné vnitřní výrůstky; jsou zranitelné teprve po vnější fázi.
5. Finální jádro komory se stane zranitelným. K jeho zničení potřebuje hráč munici a přežití dalších vln.
6. Zánik jádra: kopule se vypne, hnízdo se označí jako zničené a uloží se prostřednictvím původního GameMode/SaveGame.

**Implementováno jako C++ logika, ne testované v PIE.** Vnitřní `AHorrorCore` je odlišený od jediného finálního jádra celého světa.

## AAA plán – prioritizované kroky

### P0: Hra musí fungovat
- [ ] Dokončit build Windows + Unreal Engine 5.8, opravit skutečný `BUILD_ERRORS.txt`
- [ ] Ověřit, že se všech 5 mega hnízd spawnulo, že vnitřní jádra nejsou omylem považována za finální
- [ ] Ověřit průchod každým vchodem, střelbu na výrůstky, odemykání vnitřní komory a ukládání dokončené zóny
- [ ] Opravit měřítko všech skutečných FBX/OBJ modelů, kolize a propadání terénem
- [ ] Vypnout zobrazení starých bílých koulí a hranatých placeholderů po instalaci modelů

### P1: Realistický herní vizuál
- [ ] Importovat legálně dostupné skutečné modely domů, chatrčí, aut, vegetace, zombie a zvířat
- [ ] MetaHuman + animační blueprint pro hráče a Sabrinu
- [ ] Náročnější unikátní sculpt organických stěn / výrůstků / jádra, PBR textury ve 2–4K
- [ ] Niagara efekty membrány, růst infekce, kouř, kapky, částice a exploze
- [ ] Sound design zón, hnízd a nepřátel; hororová hudba a prostorový zvuk

### P2: Velký otevřený svět a gameplay
- [ ] World Partition, HLOD, culling, streaming a density/LOD rozpočty pro 100 km²
- [ ] Obohatit města, garáže, vícepodlažní budovy, funkční okna a dveře
- [ ] Vylepšit rozložení kopců, řek, moře, pláží a horských průsmyků, mosty
- [ ] AI navigace přes procedurální krajinu, skupinové chování a interakce se Sabrinou
- [ ] Stav interiérů a fází hnízd ukládat, nepřátele obnovovat citlivě
- [ ] Chaos Vehicles, letecká fyzika vrtulníku, plavání, lodě, reálné cestování

### P3: Produkční kvalita
- [ ] Cinematic sekvence a boss fight, questy, vyprávění a světové události
- [ ] Nastavení kvality, accessibility, české titulky, hudba/hlasové herectví
- [ ] Automatické testy, regresní buildy, profiling FPS, memory, stutter a loading
- [ ] Packaging Windows `.exe`, QA na různých GPU, crash reporting

## Bezpečné licenční zdroje

- Poly Haven CC0 pro materiály, vegetaci a některé 3D modely: https://polyhaven.com/
- Epic Fab pro legálně zakoupené/získané komplexní modely: https://www.fab.com/
- MetaHuman pro vlastní lidské postavy: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-creator

Zakoupené Fab ani licencované MetaHuman/Mixamo surové modely neukládat veřejně na GitHub, pokud to licence neumožňuje. Pět malých organických OBJ v `SourceArt/MegaNest` je vytvořeno originálně v tomto projektu a není to kopie modelů z Just Cause.


## D1 — aktualizace 23. 11. 2026

- [x] Naprogramované průběžné ukládání zničených vnějších a vnitřních výrůstků mega hnízda, včetně obnovy po loadu.
- [x] Naprogramované tři úrovně intenzity vln zombie během jednotlivých fází.
- [x] Naprogramované vyhledávání výšky terénu při spawnování monster a omezení spawnu těsně u hráče.
- [ ] Skutečné sestavení projektu UE 5.8 a validace ve hře (checkpoint, fáze, průchod, výkon).
- [ ] PBR modely, kostry/animace nepřátel, detailní interiéry, streamování a optimalizace.

## D2 — Živé počasí a Sabrina příběh (23. listopadu 2026)

**Připraveno ve zdrojovém kódu, zatím neověřeno kompilací ani hraním:**

- `ADZWeatherDirector`: 5 stavů počasí, den/noc, hustota mlhy, světlo, lokální procedurální déšť, vítr a efekty blesku.
- `ADZTornado`: viditelná procedurální rotující nálevka *po instalaci průsvitného materiálu*, odpuzování/přitahování hráče a damage.
- `M_DZLivingFoliage`: editorový shader, vrcholy se ve větru pohybují (aktuálně na fallback větvích). Použij skutečně listové modely pro realistický výsledek.
- `M_DZWet*`: 5 mokrých PBR materiálů, programová změna `Wetness` a drsnosti povrchů.
- `ADZStoryDirector`: samostatná sedmistupňová linie Sabriny, uložená do standardního savů, bez zásahu do hlavního endgame.
- `ADZStoryNPC`: 12 obyvatel a čarodějnic ve městech, krátké dialogy; zatím jednoduché náhradní figury.
- Dvě jmenovaná města Greendale/Riverdale, po 16 nových přístupných domech, po jednom kontejneru v každém, označení v mapě.

**D2 QA blokery (prioritní další kroky):**
1. Na cílovém PC potvrdit **C++ build** UE5.8 bez UHT, C4458 a C2445 chyb.
2. Spustit `InstallLivingWeatherShadersInUnreal.py` a potvrdit material editor API a výsledné shader grafy.
3. Ověřit F7/F8, tornádo, damage, dešťové částice a reakci stromů na větrné nárazy.
4. Ověřit F6, NPC, rituální kameny, přechod Greendale → Riverdale a save/load u Sabriny.
5. Nahradit fallback postavy a domy licencovanými modely, doplnit skeletální animace a interaktivní interiéry.
6. Přidat fyziku počasí na auta/vrtulník, navigaci NPC, zvukové vrstvy a skutečnou vegetaci s vyváženým LOD.
7. Testovat výkon open world mapy 100 km², zavést streamování oblastí/World Partition.

**Hranice realismu:** Cíl AAA je vývojový směr. Aktuální prototyp není hotové AAA. Používat původní grafické a hudební assety nebo licencované balíčky. Komerční distribuce postav a prostředí z Chilling Adventures of Sabrina / Riverdale vyžaduje vyřešení práv.

---

## D3 — živá městečka (23. 11. 2026)

**Přidáno do zdrojů, bez testu Unreal Editoru:** 22 jedinečně pojmenovaných obyvatel ve dvou městech, lokální pohyb a vyhýbání se překážkám, reakce na bouřku/noční dobu, útěk při detekci zombie, animace mírného pohupování statického modelu při pohybu, rozhovory F6 a 8 přístřešků s teplými světly. Editorové F9 přenáší hráče mezi městy pro rychlý test.

**P0 — první test D3:** zkompilovat Windows C++ / UHT v UE 5.8, v PIE ověřit všechny 3 polohy F9, spawn všech NPC, chůzi bez propadání, přepnutí na bouři klávesou F7/F8, fungování F6 a quest postav Elara/Elias. Chybový log případně použít k dalším opravám.

**P1 — další kvalita:** přírodní animace skeletu (Mixamo/Fab či vlastní rig dle licence), animace rukou a chůze, lipsync, volitelné hlasové zvuky, profesionální městské assety a Lumen noční osvětlení, robustní NavMesh pathfinding.

**P2 — živost města:** pracovní a domácí rutiny, bezpečné budovy a ukrytí do interiéru, zombie útočící na civilisty, léčitelé/čarodějnice, alarm při nákaze, lokální obchodníci, proměnlivé questy.

**Výkonnostní podmínka:** modely a AI aktivovat podle vzdálenosti; World Partition a Data Layers u velké krajiny. Statické testy kódu nedokazují schopnost vyrobit AAA hru, stabilitu ani dosažené FPS.

## D4 — Animovaní obyvatelé a navigace (23. 11. 2026)

**Přidáno do zdrojového kódu, bez potvrzeného sestavení UE 5.8:**
- [x] `ADZStoryNPC` nově obsahuje samostatné paže/nohy s klouby. Při pohybu se střídavě rozhýbávají místo původního klouzání nepohyblivého trupu.
- [x] Používá existující `SM_Survivor_*` importované části, pokud existují; při chybě importu použije základní segmenty. Tato náhradní animace je technická, nikoli motion capture.
- [x] `USkeletalMeshComponent` aktivuje `SK_TownResident` a skutečné animace `A_TownIdle`, `A_TownWalk`, `A_TownRun`, pouze pokud jsou v Content Browseru přítomné a všechny sdílejí skeleton.
- [x] Cesta přes `UNavigationSystemV1` + waypointy tam, kde je platný Recast NavMesh; při chybě / absenci NavMesh zůstává fallback s vyhýbáním a kapslovým testem překážek.
- [x] Volitelný Python importer FBX (`Tools/ImportD4RiggedNPCInUnreal.py`) a ověřovač importu (`Tools/D4CheckRiggedAssetsInUnreal.py`).
- [ ] Dodat reálné rigované FBX postavy a kompatibilní animační klipy (nejsou součástí projektu), otestovat jejich UE import a retarget.
- [ ] Autorské realistické modely, mimika, synchronizace dialogů, blendspace, interakce a komplexní AI.
- [ ] Zajistit NavMeshBoundsVolume nad městy a v UE Play ověřit skutečný routing i výkon.
- [ ] Ověřit reálný UE5.8 build, vizuál a chování NPC při runtime.

**Pozor:** volné Quaternius CC0 postavy/animace jsou stylizované a bez importu/retargetingu automaticky nevytvářejí fotorealistickou postavu.
