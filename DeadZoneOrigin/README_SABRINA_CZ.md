# DEAD ZONE: ORIGIN — SABRINA MAGIC COMPANION (fan projekt)

Sabrina Spellman ze seriálového světa *Chilling Adventures of Sabrina* je **fiktivní magická bojová spojenkyně**. Objeví se u úvodního úkrytu, po zbytek hry doprovází hráče, automaticky chrání jeho život a lze jí dávat ruční příkazy. Je oddělena od volitelných 18+ scén příběhu s Marou; Sabrina nemá žádný sexuální obsah.

## Jak spustit

1. Rozbal ZIP a otevři `HorrorGame.uproject` v UE 5.8 s Windows C++ toolchainem.
2. Úspěšně sestav modul `HorrorGame` (UE Editor a MSVC jsou nutné; tato příloha není EXE).
3. V editoru zapni `Python Editor Script Plugin` a spusť `Tools/ImportArtInUnreal.py`. Skript na závěr zavolá `Tools/ImportSabrinaInUnreal.py` (8 GLB součástí + 3D runa + PBR materiály).
4. Ulož mapu, restartuj editor, otevři mapu a Play. Postava se spawnne přibližně 10 m od startu. Pokud mapu nevidíš, spusť `L_DeadZone` z `/Game/Maps/` po prvním importu.
5. Během hraní můžeš Sabrinu přivolat `K`. Bez importu artu funguje fallback geometrie, ne ale vizuální výsledek z náhledu.

## Ovládání Sabriny

| Klávesa | Funkce |
| --- | --- |
| `K` | Magicky přivolat Sabrinu k sobě |
| `I` | Přepnout následuj / hlídej místo |
| `L` | Vybrat další kouzlo (celkem 15) |
| `J` | Seslat vybrané kouzlo |

Automatická magie: útočí na nejbližší zombie telekinezí/blesky, uzdravuje tě při nízkém zdraví, chrání bariérou. Jednou přibližně za 160 s může odvrátit smrtelný úder v okruhu 48 m, pokud má dost magie. Magie se postupně obnovuje. Po vyčerpání vlastního zdraví se Sabrina na 26 s ukryje v astrální sféře.

## 15 kouzel

| Kouzlo | Implementované herní chování |
| --- | --- |
| Pekelný oheň | Zásah oblasti a blízkých nepřátel; poškozuje hnízda |
| Řetězové blesky | Poškození až 4 zombie |
| Telekineze | Odhození a zranění nepřítele |
| Uzdravení | Obnova zdraví hráče |
| Ochranná bariéra | 15 s absorbuje 75 % zranění |
| Zastavení času | Na 7 s zastaví blízké zombie (ne celý herní svět) |
| Vymítání | Silný útok na zombie nebo spawner |
| Čarodějný zrak | Najde a označí vzdálenost nejbližšího hnízda |
| Astrální projekce | Magická projekce směrem k hnízdu, oznámí polohu (náhled, nikoli samostatně ovládaný duch) |
| Teleportace | Přenese Sabrinu k hráči |
| Levitace | Na 10 s levituje a následuje hráče |
| Iluze | Přesměruje blízké zombie k falešnému cíli |
| Vzkříšení | Manuální záchrana při nízkém zdraví / automatická prevence smrtelného úderu |
| Bouře | Série magických blesků do blízkých zombie |
| Velký rituál | Velký zásah spawneru, případně již odkrytého jádra |

**Rozsah:** To jsou herní reprezentace významných typů Sabrininy magie, nikoli všechny schopnosti a jednotlivá zaklínadla ze všech epizod. Konkrétní efekty a omezení vznikly pro hratelný horor; například zastavení času je lokální a vzkříšení má cooldown.

## Grafika a realistická verze

- **Součástí ZIPu:** 8 originálních procedurálních barevných GLB dílů (celkem cca 24 000 vrcholů), modely vlasů, pleti, kabátu a knihy, rituální sigil, emissivní materiál a jednoduché animace pohybu končetin. Náhled `SABRINA_CHARACTER_PREVIEW.png` je vytvořen z původních 3D dat.
- **Zatím chybí pro opravdovou AAA fotorealistiku:** přesně skulptovaný anatomický obličej, digitální vlasové prameny (groom), filmové materiály pokožky, facální rig, licencovaná kvalitní 3D postava, motion capture, plnohodnotné animace, profesionální Niagara VFX a test v engine.
- **Cesta k fotorealismu:** vytvoř (nebo získej oprávnění k použití) propracovanou rigovanou postavu ve vlastním Unreal projektu, vytvoř Blueprint child `ADZSabrinaCompanion`, v jeho detailech přiřaď `OptionalCinematicMesh` a `OptionalAnimationClass`; projekt pak skryje segmentovaný model a použije animovaný mesh. Animace je nutné vytvořit/napojit na daný skeleton.
- K projektu **nejsou** přibaleny fotografie, hlas, skeny ani MetaHuman podobizna herečky; jde o fan tvorbu, nikoli oficiální licencovaný obsah.

## Vývojářské soubory

- `Source/HorrorGame/DZSabrinaCompanion.h/.cpp` — companion AI, kouzla a helper
- `Source/HorrorGame/DZSabrinaMagicFX.h/.cpp` — magické světlo, 3D runa a paprsky
- `SourceArt/SabrinaModels/*.glb` — autorské mesh díly a runový sigil
- `Tools/GenerateSabrinaModels.py` / `Tools/GenerateSabrinaSigil.py` — znovuvytvoření GLB mimo Unreal
- `Tools/ImportSabrinaInUnreal.py` — import materiálů a dílů v UE Editoru
- `Tools/RenderSabrinaPreview.py` — offline náhled, ne screenshot ze hry
- `Tools/SabrinaFeatureCheck.py` — kontrola souborů, nikoli sestavení enginu

## Důležitá omezení

Tento archiv je **C++ zdrojový projekt**, který neprošel kompilací ani hratelným testem v Unreal Enginu v tomto prostředí. Není to hotový Windows EXE a nové schopnosti mohou při prvním sestavení vyžadovat opravy. Podoba a jméno Sabriny Spellman jsou postava chráněného díla; pro veřejné komerční vydání by bylo třeba řešit práva a licence. Všechny nové modely a kód jsou autorskými doplňky tohoto fan prototypu.
