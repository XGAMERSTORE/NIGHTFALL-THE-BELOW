# DEAD ZONE: ORIGIN — REMASTER / OPRAVA GRAFIKY

Tohle je **opravený zdrojový projekt pro Unreal Engine 5.8**, ne hotová hra .exe.
Na fotce, kterou jsi poslal, je starý soubor **CHARACTER_MODELS_PREVIEW.png** — náhled generovaných postav, nikoliv běžící hra v Unreal Enginu. A i samotné původní modely byly moc jednoduché.

## Co je skutečně změněno

- **Přegenerovaných 39 GLB částí postav a zbraní:** plynulejší povrchy, zaoblené hrany, drobnější povrchové nerovnosti, vylepšené detaily přilby a obličeje nakaženého člověka. Přiložená pistole zůstává v manifestu (chyba staršího generátoru byla opravena).
- **Méně stylizované barvy a světla:** tlumenější infekce, mírnější zář očí, filmovější nastavení postprocessu bez přepáleného bloomu.
- **Bohatší exteriéry měst:** okna, rámy, zabedněná okna, dveřní rámy, ventilační šachty. Fasády jsou instancované kvůli výkonu.
- **Lepší pohled za zády:** kamera blíž k postavě a užší úhel záběru.
- **Skeletal Mesh upgrade pro zombie:** ve vlastním Blueprint potom nastav `OptionalRiggedEnemy` a `OptionalEnemyAnimClass`. Hráč i Sabrina už mají obdobné sloty.
- **Opraven reimport:** v Unreal Editoru lze přepsat staré statické meshe; předchozí import je už automaticky neponechá jen proto, že asset stejného jména existuje. Opraveno i generování manifestu pistole.
- **Target.cs používá `BuildSettingsVersion.V7`** pro Unreal 5.8.
- **Varování v HUDu**, pokud editor nenahrál vytvořené postavy a hra místo nich zobrazuje základní krychle/koule.

## Instalace v Unreal Engine — důležité

1. **Rozbal celý ZIP do nové složky mimo OneDrive**, například `C:\Games\DeadZoneRemaster`. Neotvírej PNG náhled místo projektu.
2. Spusť `HorrorGame.uproject` v **Unreal Engine 5.8**. C++ projekt vyžaduje Windows C++ toolchain ve Visual Studiu. Potvrď sestavení modulů, pokud se Unreal zeptá.
3. V otevřeném **Unreal Editoru** vyber **Tools → Execute Python Script** a zvol `Tools/InstallRemasterInUnreal.py` v adresáři projektu. Tím se naimportují materiály, postavy, auta, Sabrina a vytvoří se mapa, není-li vytvořená.
4. V **Output Log** vyhledej `DEAD ZONE REMASTER READY`. Když se místo toho vypíše seznam chybějících modelů, neproběhl jejich import.
5. Znovu otevři mapu `/Game/Maps/L_DeadZone` a spusť **Play**. Klávesa **V** střídá pohled za zády a z první osoby.

Jestli jsi už importoval staré modely v dřívější verzi, krok 3 je velmi důležitý — nové GLB soubory v `SourceArt/` samy o sobě stávající Unreal assety nenahradí.

## Co stále není dokončené (abych nelhal)

- **Není to fotorealistický AAA remaster.** Postavy jsou pořád autorské procedurální **statické segmenty**, ne lidské skeny se skutečnou kostrou, skinningem, motion capture, věrohodnou mimikou, vlasy a oděvem. Dílčí úpravy geometrie je zlepší, ale nestačí k realismu typu The Last of Us.
- Pro takovou úroveň je potřeba pořídit či vymodelovat **kvalitní rigované modely** s PBR texturami, kostrou a animacemi a dosadit je do připravených slotů.
- Úroveň 10 × 10 km je stále procedurální prototyp bez profesionálního streamovaného terrainu/World Partition a bez ozkoušeného výkonu.
- **Nemohl jsem projekt zkompilovat ani spustit v Unreal Enginu.** Zde proběhly jen offline testy Pythonu, souborů, modelů a návazností; na tvém PC může být potřeba opravit chyby C++ kompilace či importu. Nejvíc pomůže obsah **Output Log** ze skutečného Unreal Editoru.

Předchozí hratelné systémy zůstávají ve zdrojáku: zombie lidé a zvířata, Sabrina, hnízda/jádro, loot, ekonomika, zbraně s nabíjením, auta, létání, garáže a obranné věže. Jejich runtime funkčnost neověřena.
