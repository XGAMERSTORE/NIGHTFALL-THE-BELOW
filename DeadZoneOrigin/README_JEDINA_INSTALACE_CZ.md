# DEAD ZONE: ORIGIN — jeden BAT + jeden PY pro všechny doplňky

## Co spouštět

### Windows – připravit všechny externí modely
Spusť dvojklikem **`INSTALOVAT_VSE.bat`** ve složce `HorrorGame`.

BAT volá `Tools/DEAD_ZONE_INSTALOVAT_VSE.py --prepare`:
- D7: 4 obyvatelé (stažení, ověření licence a SHA256, převod Blenderem)
- D7 fallback: když Blender odmítá `EXT_meshopt_compression`, automaticky zkusí `npx @gltf-transform/cli copy` a převod opakuje nad nekomprimovaným GLB; původní soubor zůstává
- D8: 6 zombie (pokud FBX už jsou v pořádku, znovu je nestahuje)
- D13: Sabrina (model + animace Idle, Walk, Cast)

### Unreal Engine – importovat úplně všechno do Content Browseru
Otevři `HorrorGame.uproject` a zvol **Tools > Execute Python Script**.
Vyber **`HorrorGame/Tools/DEAD_ZONE_INSTALOVAT_VSE.py`**.

Stejné PY pak spustí v daném pořadí všechny existující pomocné skripty:
1. `InstallRemasterInUnreal.py` (základní 3D modely, vozidla, materiály, vegetace, Poly Haven, řeky, moře, mega hnízda a počasí)
2. `SetupD5TownNavigationInUnreal.py` (navigace, pozor – ukládá právě otevřený level)
3. `D7ImportRealCharactersInUnreal.py` (obyvatelé)
4. `D8ImportInUnreal.py` (zombie)
5. `D6InstallResidentLocomotionInUnreal.py` (Blend Space – je volitelný)
6. `D13ImportSabrinaInUnreal.py`
7. kontrolní skripty D7, D8 a D13

Nepotřebuješ ručně spouštět jednotlivé staré soubory.

## Předpoklady
- Python 3 ve Windows
- Blender 4.x nebo novější
- Unreal Engine 5.8 s aktivním Python Editor Script Pluginem
- Internet pro stažení externích assetů Poly Haven / D7 / D8
- Pro opravu `EXT_meshopt_compression` navíc Node.js LTS (obsahuje npm/npx). Pokud chybí, BAT nezastaví ostatní instalace, ale D7 ohlásí chybu.
- Sestavený C++ projekt před použitím Unreal importní fáze

Node.js oficiálně: https://nodejs.org/
Modely si instalátor stahuje z původních zdrojů. Pokud `npx` nemá glTF Transform v cache, stáhne npm balíček `@gltf-transform/cli` na tvém PC.

## Výsledky a kontrola
- `HorrorGame/Saved/DEAD_ZONE_INSTALACE_VSE_LOG.txt`
- `HorrorGame/Saved/DEAD_ZONE_INSTALACE_VSE_VYSLEDEK.json`
- Detailní Output Log v Unreal Editoru
- Starší D7/D8/D13 kontrolní JSON reporty v `Saved`

Pokud některý krok selže, další kroky se přesto zkusí. V reportu se uvádí stav každé fáze. Samotné spuštění BAT souboru **neznamená**, že Unreal má modely naimportované; druhá fáze v editoru je povinná.

## Instalace ZIP
Rozbal ZIP **do nadřazené složky `HorrorGame`**, takže vzniknou:
- `HorrorGame/INSTALOVAT_VSE.bat`
- `HorrorGame/Tools/DEAD_ZONE_INSTALOVAT_VSE.py`

## Bezpečnost a omezení
- `INSTALOVAT_VSE.bat` spouští Python skript, Blender a případně `npx`; spouštěj jej, jen pokud těmto zdrojům důvěřuješ.
- Pokud ještě nemáš projekt sestavený, nejprve oprav chyby C++ a sestav jej.
- Jde o sjednocení instalace existujících doplňků, **nikoli automatické vygenerování AAA grafiky**. Některé původní 3D objekty budou stále procedurální náhražky.
- Zde byl proveden statický test Python syntaxe a kontroly ZIP; skutečný Unreal/Blender/Windows běh nelze v tomto prostředí potvrdit.
