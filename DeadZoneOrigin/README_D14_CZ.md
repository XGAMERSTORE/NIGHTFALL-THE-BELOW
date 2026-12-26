# DEAD ZONE: ORIGIN — D14: čarodějka a familiár
26. 12. 2026 | Unreal Engine 5.8 | Windows PC

## Instalace
1. Rozbal kompletní D14 ZIP do nové složky. Starý D13 si ponech.
2. V adresáři HorrorGame spusť SESTAVIT_A_ZJISTIT_CHYBU.bat. Pokud kompilace selže, přilož BUILD_ERRORS.txt.
3. Spusť INSTALOVAT_VSE.bat pro zbývající externí CC0 / CC BY zdroje, jejichž podmínky musíš dodržet (Poly Haven / D7 / D8). Blender FBX čarodějky a familiára už jsou v ZIPu.
4. Otevři HorrorGame.uproject, v Unreal Editoru: Tools > Execute Python Script > Tools/DEAD_ZONE_INSTALOVAT_VSE.py. Zastav Play a spusť znovu po importu.
5. F4 = Epic (doporučený začátek), F5 = Cinematic (nejvyšší detail), V = přepnutí pohledu. Cinematic používá více VRAM a náročnější volumetrickou mlhu, není změřený na konkrétním GPU. Profil je volba, nikoli garantovaný výkon.

## Hra
Hráč ovládá vlastní čarodějku přímo. Import D13 používá už existující originální model, nikoli sken herečky. Kocour Salem je originální procedurální čtyřnohý model.
- L: vyber jedno z 15 kouzel; J: seslat z vlastní magie (ne automatická pomoc původního NPC).
- I: kocour následuje / čeká; K: přivolat na bezpečné místo. Pokud je příliš daleko, zkusí se přesunout k hráči. Ve vozidle je schovaný. Varování a ochranné pouto mají samostatný interval.
- F6: příběhová interakce, včetně začátku a zakončení s familiárem.
- Z, M, X, Q, E, C, 1/2, R a levé tlačítko myši: původní loot, inventář, vozidla, kluzák, hák, dveře a zbraně; zachovány.
- Ukládání původního postupu je zachováno; nová magie se po restartu obnoví. Staré quest identifikátory zůstávají kvůli kompatibilitě.
- Původní volitelný dospělý NPC režim se v nové hře nespouští.

## Grafické změny
Lumen GI/reflections, Virtual Shadow Maps, TSR, DX12 SM6 a Nanite projektová podpora; kvalitnější volumetrická mlha, sky atmosphere, dynamické snímání nebe, výraznější magie, filmové barevné ladění, mírné zrno a plynulejší kamera. Epic/Cinematic profily lze přepnout bez restartu.
Nanite v projektu není totéž co Nanite na každém modelu. Procedurální terén a geometrické náhražky nejsou fotorealistické produkční assety.

## Ověření a omezení
- Blender 4.3.2 skutečně vytvořil 4 FBX čarodějky a 3 FBX kocoura, včetně idle/walk/cast (u kočky idle/walk).
- Tools/D14SourceAudit.py: statická kontrola vazeb a syntaxe Pythonu; obsahuje také kontrolu hlavičky FBX.
- Unreal Editor 5.8 ani kompilátor Windows zde nejsou; engine build, import do Unreal a herní výkon NEJSOU ověřené.
- Tato verze není AAA hotová hra. Pro skutečný fotorealismus vyžaduje profesionální art (vlastní či řádně licencované modely, materiály, animace) a profilování v editoru.
- GitHub obsahuje C++, konfiguraci a instalační/generační skripty. Binární modely a původní SourceArt jsou v odděleném kompletním instalačním ZIPu.
