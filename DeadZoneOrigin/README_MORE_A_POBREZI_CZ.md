# DEAD ZONE: ORIGIN — MOŘE KOLEM CELÉHO SVĚTA (UE 5.8)

Tato edice je změna **skutečného 3D herního světa v C++**, nikoliv obrázek.

## Co bylo naprogramováno

- Moře kolem všech 4 okrajů ostrova (10 × 10 km pevniny, voda pokračuje dalších 15 km za mapu).
- Výškový terén se u okrajů plynule svažuje pod hladinu, takže pobřeží je skutečně průchozí, nikoliv nalepená kulisa.
- Pobřeží není dokonale rovná čára: mění se podle deterministické pobřežní vlny.
- Pobřežní písek má vlastní sekci terénu; vytváří se i nový PBR materiál a textury.
- Mořská hladina je procedurální 3D síť bez kolize a se zvlněnými normálovými mapami animovanými v materiálu.
- Pod mořem je základní kolizní dno, aby postava po opuštění ostrova nepadala donekonečna.
- Obě dřívější řeky se výškově napojují na okolní moře; při pobřeží se jejich hladina srovnává s oceánem.
- Tráva a stromy se nevytvářejí pod hladinou; balvany se rozmisťují kolem pobřeží.
- Mapa pod TAB zobrazuje modrý mořský okraj (orientační značka, přesný břeh určuje C++ terén).
- Šest měst, 86 přístupných budov, dveře a okna, zombie, Sabrina, auta, garáže, hory a loot zůstávají zachovány.

## Instalace

1. Projekt rozbal mimo OneDrive, např. `C:\UnrealProjects\HorrorGame`.
2. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat` a zkontroluj BUILD_ERRORS.txt.
3. Po úspěšné kompilaci otevři `HorrorGame.uproject` v Unreal Engine 5.8.
4. V editoru spusť `Tools/ImportArtInUnreal.py`; automaticky spustí i `Tools/ImportOceanMaterialsInUnreal.py`.
5. Restartuj editor, spusť Play a dojdi k okraji 10 × 10 km mapy nebo se přibliž vrtulníkem.

## Omezení současného prototypu

**Plavání, lodě, fyzika vln, příliv/odliv a podvodní prostředí zatím nejsou implementovány.**
Voda má normálovou animaci pouze při úspěšném importu materiálu. Bez něj zůstane jednoduchá jednobarevná 3D hladina.
Projekt nebyl zkompilován ani spuštěn v Unreal Engine na tomto serveru, proto není možné potvrdit jeho skutečnou funkčnost v editoru. Kompilace a kontrola konkrétní chyby na Windows jsou stále nutné.
