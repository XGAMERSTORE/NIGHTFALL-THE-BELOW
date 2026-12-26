# DEAD ZONE D11 — nový originální 3D model Sabriny

## Co je skutečně v ZIPu
- `SourceArt/D11Sabrina/D11_Sabrina_Original.glb`: 3D model se 75 částmi a PBR/barvami
- `Tools/D11_CreateRiggedSabrinaFBX_Blender.py`: vytvoří kostru a dva animační klipy pomocí Blenderu
- `D11_VYTVOR_SABRINU.bat`: automatizuje převod do FBX na Windows
- D10 importér v `Tools/D10ImportSabrinaInUnreal.py` načte FBX do UE 5.8

## Postup
1. Rozbal kompletní projekt nebo malou záplatu do složky s `HorrorGame.uproject`.
2. Nainstaluj Blender (pokud ho nemáš), ideálně verzi 4.x.
3. Spusť `D11_VYTVOR_SABRINU.bat`.
4. Zkontroluj `SourceArt/D10Sabrina/Sabrina.fbx`, `Sabrina_Idle.fbx` a `Sabrina_Walk.fbx`.
5. Otevři Unreal Engine a zvol Tools → Execute Python Script → `Tools/D10ImportSabrinaInUnreal.py`.
6. Spusť `Tools/D10CheckSabrinaInUnreal.py` a vyhledej READY.
7. Spusť hru a zkontroluj Sabrinu ve skutečném herním prostředí.

## Stav kvality
Nový 3D GLB soubor obsahuje skutečnou vlastní polygonální geometrii: obličej, oči, nos, rty,
blond vlasy, vínový kabát, tmavé oblečení, vysoké boty a knihu kouzel. Jde o kvalitativní
krok oproti základním kouli/válcům, ale stále je to ručně sestavený stylizovaný model.
Není to profesionální fotorealistický sken ani přesná herecká podoba.
Blender krok vytvoří jednoduchý humanoidní rig s Idle/Walk klipy, nikoliv profesionální
motion capture nebo pokročilou simulaci látky.

## Ověření
Zdrojový model GLB a Python syntaxi lze ověřit offline. Blender převod a import do
Unreal Engine je nutné ověřit přímo na počítači, kde jsou tyto programy dostupné.
