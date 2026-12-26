# DEAD ZONE: ORIGIN — řeky a interaktivní budovy

## Co je skutečně naprogramováno v C++

- **2 vodní toky**: hlavní meandrující řeka zhruba od severu k jihu (10 km) a východní přítok (~5,7 km). Vykreslení jako procedurální trojúhelníková vodní plocha, rozlišení cca 50 m podél toku.
- **Vyhloubené říční koryto** přímo ve výškové funkci `TerrainHeightAt()`. Terénní síť se kolem břehů plynule svažuje pod vodní hladinu; řeka není pouhý obrázek.
- **Kolize terénu včetně dna** zůstává zapnutá, vodní plocha je vizuální a **nemá kolizi**, aby šlo vstoupit do řeky. **Plavání, proud, hloubková fyzika, čluny ani vodní audio zatím nejsou implementované**.
- **86 stávajících přístupných budov** (72 městských, 6 u startu, 8 vzdálených) dostalo dva pokoje s vnitřní příčkou a skutečným vstupem do druhé místnosti.
- **Pohyblivé křídlo dveří a oken**: pro každou budovu 2 vstupní dveřní křídla, 1 vnitřní dveře a 2 otevíratelná okna; **celkem 430 pohyblivých prvků**.
- Dveře/okna mají vlastní kolize a otáčejí se kolem osy pantů; truhly a šatní skříně fungují dál.
- Textura `T_RiverWater_N.png` pro pohyb vody, importovaný materiál `M_RiverWater` s UV animací; při chybě importu použije C++ jednoduchou modrozelenou hladinu.

## Ovládání

- **C** — zaměř dveře nebo okno zblízka a otevři / zavři.
- **Z** — prohledat truhly, skříně, pokladnu nebo garážový terminál.
- **X** — nastoupit do vozidla.

## Instalace

1. Zavři Unreal Editor a rozbal tento ZIP mimo OneDrive, např. `C:\UnrealProjects\DeadZone`.
2. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat` a projdi případný `BUILD_ERRORS.txt`.
3. Po úspěšném sestavení otevři `HorrorGame.uproject`.
4. V Unreal Editoru spusť Python skript `Tools/ImportArtInUnreal.py` v nabídce **Tools → Execute Python Script**.
   Ten automaticky zavolá `Tools/ImportRiverMaterialsInUnreal.py`.
5. Restartuj editor a dej Play. Stará uložená hra může existovat, ale dveře se neukládají; otevřené dveře/okna se při novém spuštění resetují.

## Známá omezení

- Projekt je nadále **prototyp**; nejde o fotorealistický svět ani o potvrzený Windows build. Unreal Engine zde není nainstalovaný, takže se nedá otestovat kompilace či grafika přímo v editoru.
- Terén je procedurální mesh a není kompatibilní s Unreal Water pluginem bez přepracování na Landscape; řeky zde používají vlastní mesh.
- Otevřené okno není simulace rozbití skla; dveře nemají zámky, klíče ani síťovou synchronizaci.
- Silnice přes říční údolí zůstávají na své původní ploché úrovni, což může vizuálně připomínat jednoduché mosty. Nemají ještě pilíře.
