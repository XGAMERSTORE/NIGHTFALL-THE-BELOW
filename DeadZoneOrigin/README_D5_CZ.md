# DEAD ZONE: ORIGIN — D5: Živí obyvatelé a náměstí

## Co tato aktualizace skutečně upravuje

- **30 jedinečně pojmenovaných NPC** (D4 mělo 22; přibylo 8 sousedů blízko náměstí obou městeček).
- **Večerní rozhovory NPC mezi sebou**: blízcí obyvatelé se mohou dát do krátkého společného rozhovoru, otočit se k sobě a gestikulovat (v jednoduchém kloubovém fallback režimu).
- **Pracovní role** (`Guard`, `Medic`, `Merchant`, `Witch`, `Resident`) a denní pracovní režim; v noci hledají přístřešek. Nejde o kompletní ekonomiku ani o simulaci skutečného povolání.
- **Plynulejší pohyb**: rozjezd a zastavení rychlosti; kloubová animace respektuje skutečný pohyb. Postava už nemá simulovat chůzi při nárazu do zdi.
- **Náměstí**: jednoduché fyzické stánky, lavičky a lampy v Greendale i Riverdale. Lampy se automaticky zeslabují za denního světla a rozsvěcují při setmění, bouři či zatmění. Jsou to procedurální prototypy, nikoli realistické fotogrammetrické modely.
- **NavMesh nástroj** připravující editorové `NavMeshBoundsVolume` kolem obou městeček; v editoru je stále nutné ověřit zelenou navigační plochu.
- Zachovává questové NPC Elaru a Eliase i všechny systémy D4 (Sabrina, hnízda, počasí, moře, terén).

## Instalace

1. Zazálohuj projekt i `Saved/SaveGames`.
2. Zavři Unreal Editor a rozbal D5 záplatu do **kořene obsahujícího `HorrorGame`**. Pokud jsi přímo v `HorrorGame`, kopíruj **obsah** podsložky `HorrorGame` ze záplaty.
3. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat`.
4. Po úspěšné kompilaci otevři projekt a hratelný level.
5. V **Tools → Execute Python Script** spusť `Tools/SetupD5TownNavigationInUnreal.py`.
6. Ověř na zeleném povrchu klávesou **P**, že se v editoru generuje NavMesh. Pokud ne, v nastavení RecastNavMesh nastav **Runtime Generation = Dynamic** a přegeneruj navigaci.
7. Spusť **Play**, klávesa **F9** umožní rychle přepínat Greendale / Riverdale / základnu (jen editor).
8. Přes **F7** vyzkoušej bouři a sleduj útěk obyvatel do přístřešku. **F6** zachovává rozhovory a příběhové úkoly.

## Stav realismu

Nové chování a náměstí jsou zdrojový kód prototypu. Reálné vizuální modely lidí jsou stále závislé na importu rigovaných assetů z D4. Samotný fallback zůstává segmentovaný model, ne AAA postava. Pro opravdu plynulé crossfade animace bude třeba Animation Blueprint s BlendSpace, mocap klipy a jejich retargeting.

## Omezení kontroly

Offline testy kontrolují syntax Pythonu a strukturu zdrojů, ale **nemohou nahradit C++ sestavení v UE 5.8 ani herní testy**. Pokud build selže, přilož `Saved/Logs` nebo `BUILD_ERRORS.txt`; oprava musí vycházet z konkrétní chyby.
