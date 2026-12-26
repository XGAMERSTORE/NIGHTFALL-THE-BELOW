# DEAD ZONE — postup ke kvalitnímu vzhledu, stav D7

## V této verzi
- Ověřený seznam čtyř CC0 lidských modelů (tevy.dev, pinned GLB verze)
- Nástroj pro bezpečné stažení, kontrolu SHA-256 a konverzi na FBX přes Blender
- Samostatný editorový importér do UE 5.8 (skelet + Idle/Walk)
- Runtime preference nových modelů v Greendale a Riverdale
- Fail-safe fallback D6 při chybě kostry/animace
- D7 source audit + oprava zastaralého očekávání v D6 auditu (SetBlendSpacePosition)

## Následující skutečné kroky (pořadí)
1. Na tvém PC úspěšně zkompilovat D7 a získat screenshoty obyvatel po importu.
2. Ověřit skutečné FBX importované proporce, orientaci, materiály a přehrávání klipů.
3. Nahradit model hráče a zombie realistickými skiny a odpovídajícími animacemi.
4. Pořídit kvalitní samostatnou fantasy modelku pro Sabrinu bez kopírování podoby herců.
5. Dopracovat kostýmy jednotlivých zaměstnání/čarodějnic a obličejové animace.
6. Vylepšit světla, Lumen stíny, mlhu, organické hnízdo, vítr a počasí.
7. World Partition/streaming/LOD + performance testy na cílovém PC.

## Limity
Stav D7 znamená připravený import pipeline a C++ napojení; 4 externí CC0 binární modely se stahují na uživatelově PC. Blender a Unreal Engine zde nejsou, proto nelze potvrdit výsledek ani jej vydávat za otestované AAA.
