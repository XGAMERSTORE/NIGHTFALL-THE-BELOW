# DEAD ZONE: ORIGIN — Mega hnízda a chatrče

Tato úprava přidává do hry dvě hlavní věci:

## 1) Obří monster hnízda
- část běžných hnízd se mění na **mega hnízda**
- kolem mega hnízda je velká zóna s pylony, žebry a organickými strukturami
- uvnitř je **vnitřní jádro** (`AHorrorCore`)
- dokud stojí obranné uzly, jádro není zranitelné
- po zničení obranných uzlů se jádro odemkne a lze ho zničit
- mega hnízda spawnují víc nepřátel, rychleji a z větší plochy

## 2) Více staveb a chatrčí
- přidány malé chatrče / shacky v odlehlých částech světa
- každá má dveře, okno a loot kontejnery
- hlavní města a přístupné budovy zůstávají zachované

## Změněné soubory
- `Source/HorrorGame/HorrorSpawner.h`
- `Source/HorrorGame/HorrorSpawner.cpp`
- `Source/HorrorGame/HorrorWorldDirector.cpp`

## Instalace
1. Rozbal ZIP do složky `HorrorGame`.
2. Potvrď přepsání souborů.
3. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat`.
4. Otevři `HorrorGame.uproject` v UE 5.8.

## Poznámka
Tato verze přidává hlavně **gameplay strukturu a rozložení**. Pokud ještě nejsou naimportované realistické assety z webového instalátoru, Unreal stále použije fallback tvary.


## Inspirace směrem
Nejde o kopii konkrétní mise, ale o podobný pocit: velká nepřátelská zóna, vrstvená obrana, útok dovnitř a zničení jádra.
