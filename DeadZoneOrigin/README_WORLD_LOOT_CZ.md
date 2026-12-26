# DEAD ZONE — OPEN WORLD & LOOT EDITION (v0.5)

**Rozšíření předchozí hry se Sabrinou.** Unreal Engine 5.8, C++ zdrojový projekt.

> DŮLEŽITÉ: Jde o propracovanější herní prototyp, ne hotovou fotorealistickou AAA hru nebo ověřené `.exe`.
> V tomto prostředí nebyl Unreal Editor dostupný, proto bylo možné ověřit strukturu projektu,
> assety a statické testy, **ne kompilaci, výkon ani hratelnost**.

## Co nového je přímo v kódu

- **Svět 10 × 10 km = 100 km²**: 400 podkladových polí 500×500 m, 6 městských zón, okrajové sklady,
  přístupové komunikace, lesy a skalnaté oblasti. Původní betonové mrakodrapy zůstávají **nepřístupnou kulisou**.
- **86 nových přístupných budov**: 72 v šesti městských zónách, 6 u výchozího úkrytu,
  8 roztroušených dep a skladů. Mají vchod, podlahu, stěny, střechu, interiérové vybavení a kořist.
  Jsou **přízemní a procedurálně sestavené z jednoduchých meshů**, ne ručně navržené vícepatrové domy.
- **430 prohledávatelných úložišť** (5 v každé budově): skříně, šatní skříně, lékárenské skříňky,
  policejní trezory, vojenské truhly, bedny, pokladny, skříně s nářadím. Inventář se mění podle budovy.
  Každá skříň má pevné ID; otevření se ukládá a zůstane otevřená i po opětovném načtení hry.
- **Výstroj, kterou můžeš obléknout**: vesta, helma a batoh, každé až do úrovně 3.
  Nalezené vybavení si uložíš a klávesou `U` nasadíš nejlepší dostupné.
  Vesta a helma snižují příchozí poškození, opotřebovávají se a mají viditelné 3D doplňky.
  Balistické pláty (`Y`) opravují vestu. Batoh zvyšuje limit munice a léčiv.
- **Dvě zbraně**: pistol 9 mm (15 ran) a puška (32 ran), oddělená munice v zásobnících a zásobách.
  `R` zahajuje časované přebití; střelba při přebíjení není možná. Přepínání zbraní přeruší přebíjení.
  Součástí ZIP je nový originální GLB model pistole (pouze vizuální prop).
- **Peníze a servis**: kořist a hnízda přidávají hotovost. 8 servisních garáží nabízí nákup
  buggy (650 Kč), obrněného vozu (1 450 Kč), vrtulníku (2 600 Kč).
  Servis doplní zdraví vozidla a munici za **180 Kč nebo 3 náhradní díly**.
  Zakoupené garáže zůstávají odemčené po restartu hry; jejich vozidla se v prototypu obnoví na místě.
  **Neukládá se však přesná poloha ani poškození každého odstaveného vozidla.**
- **Mapa světa** (`Tab`) ukazuje skutečné pozice hráče, měst, garáží, nepřátelských hnízd a jádra.
- **Autosave**: otevřená úložiště, peníze, vybavení, zásoby, zakoupená garážová vozidla a původně zničená hnízda
  sdílejí slot `DeadZoneAutosave`. Stav ekonomiky se ukládá také periodicky, ne každou vystřelenou ranou.
  Původní save bez ekonomiky použije startovní zásoby.
- **36 hnízd nepřátel**, finální jádro na vzdáleném severovýchodě; zůstávají zombie lidé, zvířata,
  Sabrina, obrana, buggy, náklaďák, vrtulník i ostatní starší funkce.

## Ovládání nové verze

| Klávesa | Funkce |
|---|---|
| WASD / myš | pohyb, rozhlížení |
| **Z** | prohledat skříň/truhlu/pokladnu nebo použít terminál garáže |
| **M** | otevřít/zavřít inventář |
| **Tab** | mapa světa |
| **U** | nasadit nalezenou vestu, helmu a batoh |
| **Y** | opravit vestu balistickým plátem |
| **1** | přepnout na pistoli |
| **2** | přepnout na pušku |
| **R** | dobít zbraň (časované) |
| **X** | nastoupit/vystoupit z vozidla |
| **Z ve vozidle** | servis, když stojíš u garáže |
| E / Q | pohybový hák / kluzák |
| T / B | věž / barikáda |
| K / I / L / J | Sabrina: přivolat / následovat / změnit kouzlo / kouzlit |
| F / H / G | svítilna / léčení / granát |

## Jak to skutečně otevřít

1. Rozbal ZIP a otevři `HorrorGame/HorrorGame.uproject` v Unreal Engine 5.8.
2. Sestav C++ modul hry v Unreal Editoru (na Windows musí být nainstalované C++ build tools).
3. V editoru spusť skript `Tools/ImportArtInUnreal.py`. Převede dostupné textury a modely
   do `/Game`, včetně nově přidané pistole. Zkontroluj výstup importu.
4. Restartuj editor a otevři mapu `L_DeadZone` (pokud ji importní skript vytvořil).
5. Stiskni `Play` a testuj první budovy poblíž startu.
6. Chceš-li čistou ekonomiku od začátku, vytvoř si zálohu a pak smaž save slot `DeadZoneAutosave`
   přes nástroje Unreal/SaveGames. Nemaž ho, pokud si chceš zachovat již zničená hnízda.

## Limity

- Svět a místnosti vznikají při startu. Toto **není optimalizované World Partition streamování**
  včetně aktivního/dynamického vypínání vzdálených místností. Na slabším PC může úvodní generování trvat.
- Budovy nejsou plně detailní skeny; interiéry a řada objektů jsou zatím jednoduché procedurální meshe.
- Animace otevírání truhly je jen jednoduché pootočení víka, není přidána profesionální animace rukou.
- Není hotová multiplayerová ekonomika, obchodování mezi hráči ani vozidlový fyzikální simulátor.
- UE5 není dostupný v tomto pracovním prostředí: kompilace, kolize, runtime, přebíjení a garáže
  jsou **neotestované při běhu** a mohou při prvním otevření vyžadovat opravy.

## Kde upravovat

- `Source/HorrorGame/HorrorWorldDirector.cpp`: velikost a umístění zón, budov a hnízd.
- `Source/HorrorGame/DZLootContainer.*`: typy a loot tabulky.
- `Source/HorrorGame/HorrorPlayer.*`: inventář, zbraně, brnění a ukládání.
- `Source/HorrorGame/DZGarage.*`: ceny, opravy, nákup vozidel.
- `Source/HorrorGame/DeadZoneSaveGame.h`: data ukládání.
- `Source/HorrorGame/HorrorHUD.cpp`: HUD a interaktivní mapa.
- `Tools/WorldLootFeatureCheck.py`: offline strukturální a prostorové kontroly (nikoli Unreal runtime).
