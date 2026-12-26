# DEAD ZONE: ORIGIN — volitelný příběhový režim 18+

Tento balíček rozšiřuje předchozí **Transport & Defense Edition**. Zachovává 6 × 6 km svět, zombie, nakažená zvířata, 21 hnízd, zničitelné jádro, vozidla, vrtulník, kluzák, obranné věže a barikády.

## Co je skutečně implementováno

- **Mara (28 let)** — živá, dospělá přeživší v malém přístřešku u začátku mapy (přibližně X=350, Y=350). Má označení nad hlavou.
- **Rozhovory a dobrovolný vztah** — rozhovor se odvíjí od postupu hlavní mise. První rozhovor je možný ihned. Další příběhové milníky se odemknou po zničení 1 a 3 hnízd. Opakované mačkání klávesy progres neurychlí.
- **Intimita jen mezi dospělými** — po navázání vztahu Mara dobrovolně nabídne soukromý večer. Hráč ho musí výslovně dvakrát potvrdit. Scéna proběhne přes zatmavení obrazu (fade-to-black); nedochází k zobrazení sexuálního aktu.
- **Neexplicitní nahota** — u Mary v úkrytu lze takticky oblečenou postavu dočasně přepnout na genderově neutrální, neanatomickou nahou siluetu v barvě kůže (bez genitálií, bradavek či sexuálních animací). Při opuštění úkrytu se výstroj automaticky obnoví. Není to realistický naskenovaný model.
- **Volitelné nastavení** — režim 18+ je při spuštění **vypnutý**. Příběhové rozhovory fungují i bez něj. Lze kdykoli vypnout.
- **Bez nebezpečných kombinací** — zombie, zvířata a jejich nakažené varianty nejsou součástí intimních scén. Všechny intimní scény jsou dobrovolné, neexplicitní a pouze mezi dospělými lidmi.

## Ovládání

| Klávesa | Funkce |
|---|---|
| `N` | Promluvit s Marou (v úkrytu) |
| `F10` | Zapnout/vypnout volitelný režim 18+ |
| `O` | Převléknutí / neexplicitní nahá silueta (v úkrytu, s režimem 18+) |
| `P` | Nabídka soukromého večera; opět `P` pro potvrzení během 12 sekund |

## Instalace

1. Rozbalte ZIP a otevřete `HorrorGame/HorrorGame.uproject` v Unreal Engine 5.8.
2. Sestavte C++ projekt a importujte původní grafické modely pomocí `HorrorGame/Tools/ImportArtInUnreal.py`. Importy postav a vozidel spouštějte podle hlavního README.
3. Spusťte `Play` a jděte k úkrytu u startu. Ovládání a titulky jsou součástí HUDu.

## Omezení

- Tento výstup je **zdrojový projekt**, ne hotová exe hra.
- Kompilaci a spuštění přímo v Unreal Editoru nelze v tomto prostředí ověřit.
- Nahá postava má jednoduchý neexplicitní tvar, nikoli detailní lidskou anatomii, fotorealistickou kůži nebo profesionální animace.
- Ve hře není renderovaný explicitní sex, sexuální násilí ani interakce se zvířaty nebo zombie.
- Vztahový příběh je malý prototyp, nikoli propracovaný RPG systém dialogů.
