# DEAD ZONE: ORIGIN — skutečné kopce a hory (UE 5.8)

**Tato verze skutečně mění geometrii hry a herní C++**, nikoli jen obrázek mapy.

## Co je nově naprogramované

- Původních 400 plochých kostek terénu je nahrazeno **100 procedurálními 3D díly** (10 × 10 mřížka) pokrývajícími stávajících **10 × 10 km**.
- Výšku povrchu vytváří spojitá matematická funkce. Na okrajích mapy vznikají skalnaté vrcholy, mezi nimi nižší kopce a údolí.
- Povrch má normály pro osvětlení, UV souřadnice pro textury a rozdělení na **travnaté a skalnaté** části.
- **Zapnutá kolize** na obou částech umožňuje postavě stát na svahu a autům jezdit po terénu. Je zde automatické vaření kolize (asynchronní, může trvat při prvním načtení).
- Vlivem výšky terénu se **posouvají také stromy, balvany, totemy, zombie hnízda a vzdálená vozidla**.
- Okolí šesti měst, 86 přístupných budov, osmi vzdálených stanovišť, hlavních silnic a finálního jádra je postupně vyrovnáno, aby stavby nelevitovaly.
- Maximální výška kopců je řádově **stovky metrů**. Je to herní prototyp generovaného terénu, ne hotový realistický Landscape s Nanite a komplexními biomy.

## Nová závislost

V souboru `.uproject` je zapnutý standardní plugin Unreal Engine **ProceduralMeshComponent**. V `HorrorGame.Build.cs` je zahrnut stejnojmenný modul. Žádná externí placená knihovna není nutná.

## Instalace

**Varianta A:** rozbal kompletní ZIP jako nový projekt mimo OneDrive, například `C:\UnrealProjects\DeadZoneTerrain\HorrorGame`.

**Varianta B:** rozbal malou záplatu do stávající složky, která obsahuje `HorrorGame.uproject`, a potvrď přepsání 4 souborů.

1. Zavři Unreal Editor, než budeš soubory přepisovat.
2. Otevři projekt v Unreal Engine **5.8**. Pokud Unreal vyžaduje projektové soubory Visual Studia, zvol **Generate Visual Studio project files** (případně klikni pravým tlačítkem na `.uproject`).
3. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat`. Nové C++ potřebuje sestavení, pouhý import obrázků nestačí.
4. Otevři mapu a stiskni **Play**. Terén se generuje při běhu hry.
5. Základní půda a skály fungují i bez importních textur (použijí se náhradní barvy). Pro lepší materiály spusť v Editoru `Tools/ImportArtInUnreal.py`.

## Omezení

- **Kompilaci UE 5.8 zde nelze reálně ověřit.** Staticky jsem ověřil návaznosti, archiv a existenci C++ API v oficiální dokumentaci.
- Generování 100 procedurálních meshů a jejich kolizí může zpomalit první spuštění. Pro slabší PC lze v `HorrorWorldDirector.h` snížit `TerrainCellsPerChunk` z 32 na 24, znovu sestavit a spustit.
- Distant roads zůstávají prototypové a jsou narovnávané do údolí, ne detailně zakřivené po každém svahu. Složitější mosty, tunely a skutečný streamovaný Landscape zatím hotové nejsou.
- Pokud kompilace selže, pošli `BUILD_ERRORS.txt` vygenerovaný skriptem, ne jen dialog „could not be compiled“.
