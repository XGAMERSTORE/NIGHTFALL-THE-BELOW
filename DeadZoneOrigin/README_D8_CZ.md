# DEAD ZONE: ORIGIN — D8 / zombie a hratelna postava bez kostek

D8 je zmena skutecneho C++ projektu, ne render.

## Co meni C++

- AHorrorEnemy po importu zkusi 5 lidskych zombie a 1 velkeho mutanta.
- Model se zobrazi jen s kompatibilni kostrou a animacemi Idle, Walk, Attack a Death; jinak zustava puvodni viditelny fallback.
- Zombie maji animace chuze/behu, utoku, zasahu a smrti (pokud je klip naimportovany).
- AHorrorPlayer bez nastaveného vlastniho AnimBlueprintu pouzije 3D model SK_D7_Hiker + Idle/Walk (z predchoziho D7), pokud je importovany.
- Samostatny MetaHuman/model + AnimBlueprint nastaveny v Blueprintu ma prednost pred D7.
- Když je rig hrace aktivni, skryje stare geometricke ruce/nohy/hlavu a docasne i geometricke modely batohu a brneni (stats brneni zustavaji).
- Dog/Deer/Crow zatim nemaji nove realne rigy, zustavaji predchozi modely.

## Instalace

1. Zálohuj složku HorrorGame. Zavri Unreal Engine.
2. Rozbal ZIP do slozky NAD `HorrorGame` nebo pouzij plny projekt.
3. Spus `SESTAVIT_A_ZJISTIT_CHYBU.bat` a over uspesnou kompilaci.
4. Pro obyvatele/hrače musíš mít hotovy import D7: `D7_STAHNOUT_MODELY.bat` + `Tools/D7ImportRealCharactersInUnreal.py`.
5. Dvojklik na `D8_STAHNOUT_ZOMBIE.bat` — stahuje 6 modelů GLB pod CC BY 4.0 a vyuziva Blender 4.x k prevodu na FBX.
6. V Unreal Editoru `Tools > Execute Python Script > Tools/D8ImportInUnreal.py`.
7. Ve stejnem menu spust `Tools/D8CheckInUnreal.py`. V Output Log ma byt `6/6 zombie meshes ready` a `Player ... READY`.
8. Restartuj Play, aby se nahradily již vytvořené postavy.

Vynechané nebo chybné assety se neaktivují. Kdyz Blender nebo FBX import zlyha,
pošli `Saved/D8_Character_Import_Report.json` a posledni zpravy v `Output Log`.

## Licence modelů

Zombií modely jsou od vinish.dev, licence **Creative Commons Attribution 4.0**:
https://vinish.dev/free-3d-models/zombies
https://creativecommons.org/licenses/by/4.0/

Povinne uvedeni autora v titulkach/projektu:
"Zombie Walker", "Zombie Woman", "Zombie Runner", "Zombie Nurse", "Zombie Soldier", "Zombie Brute" by vinish.dev (https://vinish.dev/free-3d-models/), CC BY 4.0.

Pokud se materiály, mesh nebo textury změní, v titulcích uveď i to, že byly upraveny.

Model D7 Hiker je od tevy.dev, CC0 1.0:
https://tevy.dev/models/hiker

D8 zip neobsahuje externi GLB ani jejich binarni data — potrebuje internet k jejich stazeni na PC.

## Stav

- Zdrojove soubory a Python se testuji offline.
- Kompilace v Unreal Engine 5.8, Blender FBX export, import a beh zatim NEJSOU overeny.
- Neni to jeste AAA fotorealismus. Je to realny dalsi krok k postavam se skutecnou geometrii a animacemi.
