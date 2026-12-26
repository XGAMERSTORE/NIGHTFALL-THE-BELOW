# DEAD ZONE: ORIGIN — D2: Živý hororový svět

**Stav: zdrojový prototyp, nikoli otestovaná hotová AAA hra.**

Tato verze vychází z **D1 (checkpointy mega hnízd a vlny)**. Zachovává předešlé hory, moře, řeky, 3D svět, hnízda, vybavení a základní magii Sabriny.

## Implementované v C++

### Počasí a hrozby
- Automatický cyklus: mlha, zataženo, déšť, bouře, magické zatmění.
- Postupný denní a noční cyklus (výchozí délka celého herního dne 25 minut).
- Změna jasu a zabarvení světla, zahuštění mlhy, krátké bouřkové záblesky.
- Vítr s proměnlivou intenzitou, který aktualizuje materiál listí a větví.
- Lokální 3D pruhy deště kolem hráče (vyžadují import speciálního materiálu).
- Tornádo z procedurální sítě s průsvitným shaderem. V blízkosti uděluje fyzický impuls a poškození. Při chybějícím shaderu je síť skrytá, aby se nezobrazila bílá kuželová náhražka.
- Sabrina: kouzlo „Bouře“ může na 95 s odehnat aktivní bouřku a tornádo; mimo bouřku zachovává předchozí bojový efekt.
- Materiály pro mokrý terén a silnice (PBR textury, dynamicky měněná hrubost a jas).

### Greendale, Riverdale a Sabrina
- Obě městečka jsou nově pojmenovaná na mapě; zůstávají součástí šesti městských oblastí.
- 32 **nových přístupných řadových domků** (16 v každém městě), s otevíratelnými dveřmi a 32 dalšími loot kontejnery.
- Náměstí a osobité předměstské dekorace: v Greendale hřbitovní náhrobky, v Riverdale průmyslové ploty.
- 12 originálních NPC s krátkými dialogy včetně 4 čarodějnických postav, vlastní jména a označení v prostoru.
- Oddělený sedmistupňový úkol Sabriny: setkání, cesta do Greendale, Elara, tři pečetě, Riverdale, útok na mega hnízdo, návrat k Sabrině.
- Postup úkolu a aktivované pečetě se ukládají do existujícího `DeadZoneAutosave` bez vytváření jiného save slotu.
- HUD ukazuje počasí, místní oblast a aktuální krok příběhového úkolu.

## Ovládání

| Klávesa | Akce |
|---|---|
| F6 | Promluvit s nejbližším NPC / aktivovat pečeť / dokončit úkol u Sabriny |
| F7 | Testovací přepnutí počasí |
| F8 | Testovací vyvolání bouře a tornáda |
| J | Sabrina sesílá vybrané kouzlo |
| L | Vybrat další kouzlo |
| Tab | Mapa se jmény Greendale a Riverdale |

Ostatní klávesy (C, Z, X, I, K atd.) zůstávají beze změn.

## Instalace

**Doporučení: předem zálohovat `Saved/SaveGames` a původní projekt.**

1. Zavři Unreal Editor.
2. Rozbal rychlou záplatu do složky `HorrorGame` projektu D1 nebo otevři kompletní nový ZIP.
3. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat`; případnou chybu pošli z `BUILD_ERRORS.txt`.
4. Po kompilaci v UE 5.8 zvol **Tools > Execute Python Script** a spusť `Tools/ImportArtInUnreal.py` (pokud ještě nebylo spuštěno).
5. Spusť `Tools/InstallLivingWeatherShadersInUnreal.py` (vytvoří listový WPO shader, mokré PBR materiály, déšť a tornádo).
6. Případně spusť `Tools/InstallRealisticWebAssetsInUnreal.py`, pokud jsi ještě neimportoval předchozí modely z internetu.
7. Zastav a znovu spusť **Play**. `F7` střídá počasí a `F8` spustí test bouře.

V jednom kroku lze také spustit `Tools/InstallRemasterInUnreal.py`, který D2 shadery nově volá automaticky. Ten však zároveň spustí starší kompletní remaster import včetně internetu.

## Připravené soubory

- `Source/HorrorGame/DZWeatherDirector.{h,cpp}` — počasí, světlo, déšť, vítr.
- `Source/HorrorGame/DZTornado.{h,cpp}` — nebezpečná rotující přírodní událost.
- `Source/HorrorGame/DZStoryDirector.{h,cpp}` — vedlejší příběhová linka a save.
- `Source/HorrorGame/DZStoryNPC.{h,cpp}` — dialogové NPC a čarodějnice.
- `Tools/InstallLivingWeatherShadersInUnreal.py` — editorové grafy materiálů.

## Co ještě NENÍ AAA a je potřeba dodělat

1. **Vyřešit build a PLAY test** na cílové UE 5.8. V tomto prostředí nejde kompilovat UE C++.
2. **Animovaná vegetace:** WPO funguje jen u objektů s novým materiálem; plnohodnotná animace větví/lístí vyžaduje detailní stromové assety a správné váhy.
3. **Počasí:** není zde fyzikálně simulovaný tornádový proud ve vozidlech, předpověď, vrstva bouřkových mraků nebo Niagara dešťové kapky; jde o hratelný prototyp.
4. **Hráč a postavy:** NPC zatím používají jednoduché fallback modely (není zde MetaHuman ani motion-capture). Chybí animace chůze, dabing, celé rodiny, denní rutina a NPC AI.
5. **Městečka:** potřebují unikátní profesionální modely domů, fasády, obchody, školy, historické čtvrti, interiéry, dopravu a desítky vedlejších úkolů.
6. **Hnízda:** přesnější organické modely, biologická destrukce, vlastní bossové, zvuk, Niagara, optimalizace a navigační systémy.
7. **Grafika:** Lumen, Nanite a VSM jsou v konfiguraci povolené, ale vzhled/fps bez reálných modelů a testů nelze zaručit.
8. **Práva:** Greendale/Riverdale/Sabrina jsou známé fikční názvy/postavy. Před veřejným nebo komerčním vydáním by bylo nutné vyřešit licence a ochranné známky; šlo by také převést fanouškovský prototyp na úplně originální fikční univerzum.

## Jak pokračovat v režimu D

Když uživatel napíše **D**, navazovat dalším měřitelným vývojovým krokem. Přednost: kompilace a gameplay chyby -> profes. modely a animace -> zóna a navigace -> atmosférické VFX -> výkon a QA.
