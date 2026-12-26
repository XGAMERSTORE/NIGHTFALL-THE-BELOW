# DEAD ZONE: ORIGIN — D3: živá městečka

Aktualizace navazuje **přímo na D2**. Nemění se procedurální mapa 10 × 10 km, megahnízda, Sabrina ani počasí.

## Co je nově v C++

1. **22 pojmenovaných NPC** v Greendale a Riverdale; původních 12 zůstává včetně Elar(y) a Eliase. Deset přidaných obyvatel má vlastní jméno a rozhovor.
2. **Samostatné procházky** v blízkosti hráče: malý okruh kolem domovského bodu, různé pauzy, rozdílná rychlost obyvatel a čarodějnic.
3. **Počasí a noc:** během bouře, případně po 23:00, se NPC snaží dojít pod nejbližší městský přístřešek.
4. **Zombie:** NPC vyhodnocují nakažené v blízkosti a snaží se prchnout; to ještě není plný bojový systém NPC proti zombie.
5. **8 skutečných přístřešků** (4 v každém městečku), se sloupky, střechou, lavičkou a teplým světlem.
6. **Poloha na terénu:** kroky NPC následují výšku terénu; při chůzi se provádějí jednoduché výhledové kontroly překážek.
7. **Interakce F6:** při příchodu hráče NPC přestane jít a otočí se k němu. Elara a Elias se drží blíž svým questovým souřadnicím.
8. **Výkon:** vzdálení NPC se neaktualizují plným pohybovým chováním. Vyhledávání hrozeb je časově omezené a rozložené.
9. **Vývojářská klávesa F9** (jen `WITH_EDITOR`): v PIE přepíná Greendale → Riverdale → počáteční úkryt.

## Jak nainstalovat

1. Zazálohuj svůj funkční projekt a složku `Saved/SaveGames`.
2. Zavři Unreal Editor.
3. Rozbal **rychlou záplatu D3** do `HorrorGame` (téže složky, kde je `HorrorGame.uproject`).
4. Potvrď přepsání zdrojových a konfiguračních souborů.
5. Spusť `SESTAVIT_A_ZJISTIT_CHYBU.bat` a ověř, že kompilace prošla.
6. Spusť hru v **Play In Editor (PIE)**.

## Rychlý test (jen editor)

- **F9**: teleport do Greendale; znovu F9 do Riverdale; znovu na začátek.
- **F6**: promluv s blízkým obyvatelem (týká se i questů Sabriny).
- **F7**: cykluj typy počasí, až dojdeš k bouři. **F8**: přivolá zkušební tornádo a bouři.
- Sleduj, jak obyvatelé v bouři opustí obvyklé trasy a zamíří ke střešním přístřeškům. Po 23:00 se aktivuje noční režim.
- Při přiblížení na zhruba 8 metrů obyvatel zastaví, takže s ním lze mluvit.

## Omezení, která ještě musíme opravit

- NPC zatím chodí pomocí lehkého lokálního řízení a **nepoužívají NavMesh**. Na složitých křižovatkách nebo u dveří se mohou zaseknout.
- Pokud není importovaný kvalitní model obyvatele, používá hra náhradní geometrii. **Nejde o plnou kosterní animaci chůze** (skeleton, IK, motion matching, dabing chybí).
- Přístřešky jsou zatím stavebnicová architektura, nikoli profesionální 3D modely.
- Nejsou naprogramované domy obyvatel, plné rutiny práce/spánku, obchodování ani útoky zombie přímo na civilisty.
- Nebylo provedeno sestavení C++ pomocí UE 5.8, test UHT, editorový průchod ani měření FPS.

## Další konkrétní krok D4

1. Test skutečné kompilace a oprava výpisu `BUILD_ERRORS.txt`, pokud nastane.
2. Připojit rigované postavy s animačními blueprinty a kontrolou licencí.
3. NPC animace a navigace přes dynamický NavMesh, kvalitní kolize budov a cesty k úkrytu.
4. Lepší napadení města zombie a ochranné rituály čarodějnic.
5. Osvětlení, materiály, zvuky, VFX a optimalizace podle profilu FPS.
