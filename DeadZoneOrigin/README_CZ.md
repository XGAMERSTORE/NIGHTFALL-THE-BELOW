# AKTUÁLNÍ VERZE — REMASTER / OPRAVA VZHLEDU

**Před spuštěním otevři `README_REMASTER_CZ.md` a v editoru spusť `Tools/InstallRemasterInUnreal.py`.** Staré PNG náhledy nejsou grafika běžící hry. Opravena instalace modelů, geometrie postav, fasády, barvy a C++ nastavení targetu. Fotorealistické postavy vyžadují profesionální assety.

---

# Nejnovější rozšíření: OPEN WORLD & LOOT EDITION (v0.5)

**10 × 10 km, 86 vstupných přízemních budov, 430 skříní/truhlic, 8 garáží, hotovost, dvě zbraně s přebíjením, brnění, batohy a mapa (Tab).**
Všechno je součástí zdrojového projektu; podrobnosti a reálná omezení najdeš v **`README_WORLD_LOOT_CZ.md`**.
K ovládání: **Z** prohledat, **M** inventář, **U** nasadit výstroj, **Y** balistický plát, **1/2** pistole/puška, **R** přebít, **Tab** mapa.

---

> **Novinka — volitelný příběhový režim 18+:** živá přeživší Mara (28), rozhovory, dobrovolná intimita mimo záběr (fade-to-black) a neexplicitní nahá silueta v soukromém úkrytu. Ovládání `F10`, `N`, `O`, `P`. Podrobnosti viz `README_MATURE_STORY_CZ.md`. Režim je výchozím nastavení vypnutý.

# DEAD ZONE: ORIGIN — TRANSPORT & DEFENSE EDITION (v0.3)

**Unreal Engine C++ zdrojový projekt**, který navazuje na v0.2 Character Edition. Hráč má nově k dispozici **vozidla, letecký pohyb a stavitelnou obranu**. Nové funkce jsou naprogramované v C++; zkompilovaná hra ani garantovaně bezchybný Unreal build nejsou součástí ZIPu.

## Co konkrétně přibylo

### Doprava / boj ve vozidlech

- **WRAITH — terénní buggy:** rychlý lehčí průzkumný vůz.
- **TITAN — obrněný náklaďák:** pomalejší, ale nejodolnější. Má kulomet.
- **RAVEN — ozbrojený vrtulník:** vertikální vzlet, let nad zamořeným městem i lesem, otáčející se rotor, kulomet.
- **9 vozidel** rozložených po světě; **3 jsou poblíž výchozí zóny**.
- **X:** nastoupit k nejbližšímu vozidlu (do přibližně 9 m), z vozidla **X** vystoupit.
- Vozidla mají vlastní životy, poškození a zničení. Zombie útočí na vozidlo řízené hráčem.
- **W/S** dopředu/dozadu, **A/D** zatáčení, **Shift** boost/turbo, **LMB** palubní kulomet, **R** doplnění části munice.
- **Vrtulník:** **Space** stoupat, **Left Ctrl** klesat, **W/S** dopředný/zpětný pohyb, A/D a myš směrové řízení.
- Kamera za vozidlem; HUD ukazuje zdraví pancíře, rychlost a munici.
- Vozidla používají **jednoduchou arkádovou fyziku s kolizemi**, nikoli hotovou realistickou simulaci kol, podvozku či aerodynamiky v Chaos Vehicles.

### Létání s postavou

- **Q** ve vzduchu rozvine jednoduchý **kluzák / wingsuit**: zpomalí pád a pohání postavu vpřed.
- Znovu **Q** kluzák sbalí. Na zemi se vypíná sám; není to nekonečný jetpack.
- Při vystoupení z vrtulníku vysoko nad zemí se kluzák aktivuje automaticky.
- Glider má v prototypu jednoduchá statická křídla; filmové animace rozkládání křídel zatím nejsou hotové.

### Obrana proti nakaženým

- **T** postaví **automatickou obrannou věž**: vyhledává nakažené, otáčí hlavu a automaticky střílí na viditelné cíle v dosahu.
- **B** postaví **obrněnou barikádu**, která fyzicky blokuje průchod a má vlastní výdrž.
- Zombie napadají nejbližší obrannou stavbu v dosahu. Věže se tedy můžou rozbít, nejsou nesmrtelné.
- Startovní zásoby: **4 věže a 6 barikád**. Za každé zničené hnízdo dostaneš 1 věž a 2 barikády navíc (se stropy zásob).
- Dvě věže už chrání okolí startovní oblasti.

### Vlastní 3D modely

V `SourceArt/VehicleModels/` je **7 původních GLB meshů**: Wraith, Titan, Raven, samostatný rotor, základna věže, otočná hlavice věže a barikáda. Přiložený náhled `VEHICLE_DEFENSE_PREVIEW.png` je vytvořený přímo z GLB geometrie, **nejde o screenshot hry z Unreal Editoru**. Modely jsou stylizované koncepty (tvrdé povrchy, kola, výstroj a výztuhy), **ne fotorealistická nebo výrobní CAD/AAA grafika**.

Pro přímé použití vlastních modelů v Unreal Editoru spusť **Tools → Execute Python Script → `Tools/ImportArtInUnreal.py`**, který teď postupně připravuje i postavy a 7 modelů vozidel. Lze spustit také přímo `Tools/ImportVehiclesInUnreal.py`. Bez úspěšného importu se ve hře ukážou jednodušší náhradní geometrie vytvořené z základních tvarů enginu.

## Ovládání přidané ve v0.3

| Klávesa | Akce |
|---|---|
| **X** | Nastoupit do vozidla / vystoupit |
| **WASD** | Chůze; ve vozidle jízda / změna směru |
| **Shift** | Sprint pěšky; turbo ve vozidle |
| **LMB** | Střelba / střelba z palubního kulometu |
| **R** | Nabít zbraň / doplnit palubní munici |
| **Q** | Kluzák, pokud je postava ve vzduchu |
| **T** | Postavit automatickou věž |
| **B** | Postavit barikádu |
| **Space / Left Ctrl** | Stoupat / klesat ve vrtulníku |
| **E / V / F / G / H** | Původní hák, kamera, světlo, granát, léčení |

## Jak spustit

1. Rozbal kompletní ZIP.
2. Otevři `HorrorGame.uproject` ve verzi Unreal Enginu určené projektem (5.8) a připrav Windows C++ build pomocí Visual Studia.
3. V Editoru spusť `Tools/ImportArtInUnreal.py` (nejprve se importují materiály prostředí, potom postavy a vozidla).
4. Zavři a znovu spusť Editor, otevři vytvořenou herní mapu a klikni **Play**.
5. Případné chyby importu se hlásí v **Output Log**; zkontroluj `Tools/ImportVehiclesInUnreal.py` a cesty `/Game/Vehicles/SM_...`.

## Co je experimentální

- **Neproběhl build Unreal C++ ani hraní v Editoru**. Strukturální smoke testy a kontrola GLB proběhnou mimo Unreal, ale nahrání projektu může vyžadovat opravu konkrétních problémů kompilace nebo importu.
- Vozidla mají **arkádový pohyb**, nedokonalou detekci terénu a zjednodušené kolize. Vrtulník nepoužívá fyziku listů rotorů, zvuk motoru, palivo ani pohyby pilota.
- Obranné stavby nemají inventář ani ukládání do save game, po restartu se dočasně postavené kusy neobnoví. Ničení hnízd zůstává ukládané jako dříve.
- Rozsáhlý svět je generovaný za běhu, ještě nefinální streamovaný krajinný systém. Bez profilování na skutečném PC nelze slibovat FPS.
- Tento balík obsahuje kód a původní 3D objekty, **nikoli hotovou Windows .exe hru**.

---

## Předchozí vydání v0.2 (postavy / původní svět)

# DEAD ZONE: ORIGIN — CHARACTER EDITION (v0.2)

## Co je uvnitř

**Zdrojový Unreal Engine 5.8 C++ projekt** pro PC survival horor v rozsáhlém postapokalyptickém světě. Zachovává základy z verze v0.1 (6 × 6 km, 21 hnízd infekce, finální jádro, nepřátelé, zbraně a záchytné body ukládání). Tato aktualizace se věnuje hlavně **vzhledu vlastní postavy a nepřátel**.

### Nový vizuál postav

**39 nových, originálních GLB modelů** (dohromady ~138 784 trojúhelníků) v `SourceArt/CharacterModels/`:

- **Hráč / Survivor (6 částí):** taktická bunda a pancíř, maska s respirátorem, helma, batoh, výstroj, kapsy, kovové doplňky a světelné prvky.
- **Zombie člověk (6 částí):** zjizvená tvář, obnažené kosti a poškozené oblečení, asymetrické infekční výrůstky.
- **Zombie pes (7 částí):** špičaté uši, zuby, odkrytá žebra, kostěné výrůstky a ocas.
- **Zombie jelen (7 částí):** velké větvené parohy, kostní výčnělky, rány na těle a detailnější proporce nohou.
- **Zombie vrána (6 částí):** peří, vrstvená křídla, pařáty, zobák a nakažené oči.
- **Mutant / Colossus (6 částí):** mohutný trup, nepravidelné výrůstky, kostěné hroty, deformovaná hlava.
- **Zbraň (1 model):** detailnější automatická puška s doplňky, optikou a hlavní.

Modely mají vlastní vertexové barvy, připravený PBR materiál pro Unreal (metallic/roughness) a zvýrazněné emissive infekční oči / světla. **Jde o vlastní procedurálně vymodelovanou grafiku, nikoli fotogrammetrické 3D skeny.** V Unreal se jednotlivé části animují pomocí kódu a představují **pohyblivé, oddělené statické meshe**, nikoli profesionální kosterně rigované postavy. Jsou propracovanější než základní kostky v předchozím projektu, ale **ještě nedosahují fotorealismu nebo úrovně AAA hry**. Samotné Unreal Engine komponenty se neuvádějí jako důkaz finální grafické kvality.

**Náhled** je `CHARACTER_MODELS_PREVIEW.png`: vlastní softwarový render přímo z přiložených GLB. Nejde o screenshot běžícího Unreal Enginu.

### Hráč a animace

- Výchozí kamera **za ramenem** ukazuje postavu zvenku; tlačítkem **V** přepni mezi třetí a první osobou (FPS).
- Hlavní postava má naprogramované (procedurální) pohyby rukou, nohou, hlavy, dýchání a odezvu zbraně při střelbě.
- Zombie používají druhové, procedurální animace končetin, pohyb křídel, trupu, drobné pohyby hlavy a jednoduchou animaci smrti.
- Nakažení mají blízký červený světelný efekt pro hororovou atmosféru, který se aktivuje jen v dosahu hráče.
- **Pokročilé, rigované postavy lze doplnit později**: v odvozeném Blueprintu hlavního hráče nastav `CinematicSkeletalMesh` a `CinematicAnimationBlueprint`. Tím se zobrazí rigovaný mesh místo procedurálně sestavené postavy. Plnohodnotný MetaHuman se skládá z více komponent, proto může vyžadovat navazující Blueprint body/face/hair setup a přizpůsobení animačního Blueprintu; samotné nastavení tohoto pole neimportuje MetaHumana automaticky.

### Základní svět a úkoly z předchozí verze

Mapa cca **6 × 6 km**, městské ruiny, lesy, skály, ponurá noční atmosféra, mlha a světlo, orientace pomocí HUD. **21 hnízd infekce** (s respektováním již uloženého postupu). Znič všechna hnízda a pak zranitelné hlavní jádro. Zahrnuta je záchrana postupu po zničení hnízd, 5 druhů nepřátel, granáty, střelba, léčení, sprint, svítilna a pohybový hák. Celá mapa je stále prototyp generovaný za běhu, zatím ne plně streamovaný otevřený svět World Partition.

## Spuštění projektu ve Windows

1. Nainstaluj **Unreal Engine 5.8** a Visual Studio s balíčky *Game development with C++*, Windows SDK a nástroji pro Unreal.
2. Rozbal ZIP. Otevři `HorrorGame/HorrorGame.uproject` (případně v Exploreru **Generate Visual Studio project files** a zkompiluj `HorrorGameEditor`/`Development Editor`/`Win64`).
3. V otevřeném Unreal Editoru spusť **Tools → Execute Python Script → `HorrorGame/Tools/ImportArtInUnreal.py`**. Tento skript se postará o původní PBR prostředí, vloží vlastní GLB modely a vygeneruje materiály do `/Game/Characters/`. Import 39 modelů může chvíli trvat a vyžaduje zapnuté vestavěné importéry glTF/GLB Interchange. Pokud import postav selže, můžeš spustit **`Tools/ImportCharactersInUnreal.py` samostatně** nebo importovat příslušné GLB ručně, a zkontrolovat Output Log.
4. Importer má vytvořit persistentní level `/Game/Maps/L_DeadZone` a nastavit jej jako výchozí mapu v `Config/DefaultEngine.ini`. **Restartuj Unreal Editor** a spusť **Play**. Pokud level neexistuje, lze začít v `/Engine/Maps/Entry` jako v původní verzi.
5. Pokud chceš `.exe`, po sestavení a otestování v Editoru použij **Platforms → Windows → Package Project**. ZIP **neobsahuje zkompilovanou hru**.

**Bez importu** se zobrazuje nouzový model z jednoduchých základních Unreal tvarů. Pokud v Editoru vidíš kostky místo nakažených, GLB modely nejsou importované nebo se nenacházejí v `/Game/Characters/<Druh>/SM_<Druh>_<Část>`. Importní skript se pokouší mezery mezi názvy a cestami automaticky odstranit.

### Ovládání

| Klávesa | Akce |
|---|---|
| **WASD** | pohyb |
| Myš | otáčení kamery |
| **V** | přepnutí kamery FPS / přes rameno |
| Levé tlačítko | automatická střelba |
| **R** | přebít |
| **Shift** | sprint |
| **Mezerník** | skok |
| **E** | hák |
| **F** | svítilna |
| **G** | granát |
| **H** | lékárnička |
| **Enter** | restart po smrti |

## Soubory

- `SourceArt/CharacterModels/*.glb` — všech 39 nových 3D částí, včetně vertexových barev a jednoduché geometrie výstroje.
- `SourceArt/CharacterModels/character_manifest.json` — úplný seznam částí a statistik geometrie.
- `Tools/GenerateCharacterModels.py` — zdrojový generátor modelů v Pythonu 3 (`trimesh`, `numpy`), lze upravit / spustit znovu.
- `Tools/ImportCharactersInUnreal.py` — import do Unreal Engine, tvorba materiálů z vertexových barev a připojení emissive světel.
- `Tools/RenderCharacterLineup.py` — vygeneruje náhled z GLB (`trimesh`, `numpy`, `opencv-python`, `Pillow`).
- `CHARACTER_MODELS_PREVIEW.png` — orientační náhled aktuální geometrie.
- `Source/HorrorGame/HorrorPlayer.*` — vlastní viditelná postava, animační úpravy, kamera a volitelný rigovaný mesh.
- `Source/HorrorGame/HorrorEnemy.*` — vizuál a pohyby zombie člověka, psa, jelena, vrány, mutanta.
- `Source/HorrorGame/DeadZoneVisuals.*` — vyhledávání importovaných objektů, fallback základních tvarů.
- `Tools/ImportArtInUnreal.py` — import původních PBR obrázků a nově i postav.
- Ostatní `Source`, `Config` a `SourceArt` tvoří předchozí hratelný prototyp.

## Co ještě není hotové / ověřené

**Unreal Engine nebyl v prostředí, kde byl ZIP vytvořen, nainstalovaný**. Byla zkontrolována konzistence názvů, struktura projektu, validita GLB modelů a syntaxe Python skriptů. **Nebyl proveden C++ build, import v Editoru ani skutečné spuštění hry**, proto může být potřeba další oprava nebo změna importního nastavení. Neoznačuj ZIP za hotovou hru.

Pro opravdu *filmově realistické* hrdiny a zombie v kvalitě nejmodernějších her je stále nutné doplnit **profesionální/legálně licencované fotogrammetrické 3D modely, skeletální rigy, motion-capture animace, obličejovou mimiku, kvalitní skin/hair shadery, realistické zbraně, pokročilejší systém AI a optimalizaci**. Aktuální součásti jsou použitelné jako vlastní vizuální prototyp a základ pro tuto výměnu. V původním projektu byly modely jen geometrické proxy; nyní má hra skutečně importovatelné 3D modely, jejichž vzhled však zůstává stylizovaný.

Veškeré nově vytvořené GLB jsou původní procedurální geometrie, žádné placené modely ani cizí uzavřené assety nebyly zahrnuty. Unreal Engine a samotná knihovna enginu nejsou součástí projektu.

## SABRINA SPELLMAN — magická spojenkyně (nová kapitola)

Do hry přibyla fanouškovská 3D verze Sabriny s 15 herními kouzly, autonomní obranou, léčením a společným bojem proti hnízdům. **K** přivolat, **I** sledovat/hlídat, **L** vybrat kouzlo, **J** seslat. Rozšířená dokumentace a vysvětlení grafických omezení: [README_SABRINA_CZ.md](README_SABRINA_CZ.md).


## River + Interior Edition (2026-11-22)
Nová verze zahrnuje skutečné procedurální řeky vyhloubené v C++ terénu, dvě vodní plochy, a 86 přístupných budov se dvěma oddělenými místnostmi, otočnými dveřmi a otevíratelnými okny. Klávesa C pro interakci, Z pro loot. Více informací v `README_REKY_BUDOVY_CZ.md`. Unreal build nebyl v prostředí asistenta ověřen.


## Nově: rozsáhlá průchozí mega hnízda (listopad 2026)
Podrobnosti: `README_MEGA_NEST_V2_CZ.md`. Kompletní inventář mapy a seznam
všech známých nedodělků: `ROADMAP_AAA_CZ.md`.
Když při dalším pokračování vývoje napíšeš pouze **d**, navazuj na tento plán
a řeš nejvyšší dosud neověřenou prioritu – nejdřív funkčnost a chyby,
pak grafické assety a optimalizaci.
