# AAA plán DEAD ZONE: ORIGIN (aktualizace D5)

Legenda: **KÓD** = implementace v C++, **IMPORT** = potřebné externí modely/textury, **TEST** = nepotvrzený funkční průchod hrou.

| Oblast | Aktuální stav | Nejbližší kritická práce |
| --- | --- | --- |
| Otevřená mapa 10×10 km | KÓD: výškový terén, lesy, voda | TEST: výkon, kolize, průchodnost cest, streamování |
| Města Greendale, Riverdale | KÓD: budovy, NPC, náměstí a questy | IMPORT: detailní stavby a rekvizity; TEST: navigace |
| Ostatní města | KÓD: procedurální ulice a stavby | IMPORT: variabilní městské sady, interiéry |
| Obyvatelé a čarodějnice | KÓD: 30 NPC, sociální interakce, role a útěky | IMPORT: rigovaná těla, vlasy, oblečení, mocap animace; TEST |
| Sabrina a příběhové úkoly | KÓD: 7fázová vedlejší linie | IMPORT: hlas, mimika a cinematics; TEST |
| Mega hnízda | KÓD: ochranná membrána, slabá místa, komory a jádro | IMPORT: organické mesh/decals/FX; TEST: mise end-to-end |
| Zombie lidé a zvířata | KÓD: nepřátelé a útoky | IMPORT: rigged animace, hit reactions a gore; TEST |
| Počasí | KÓD: déšť, mlha, vítr, tornáda, zatmění | IMPORT: Niagara FX, kvalitní audio; TEST FPS a stabilita |
| Osvětlení a materiály | KÓD: Lumen/Nanite nastavení, některé materiály | TEST: LOD, screen-space, performance; IMPORT detailů |
| Zvuk a hudba | Základ ambientu | PROFESIONÁLNÍ AUDIO: kroky, 3D ambience, hudba, dabing |
| Vozidla | KÓD: prototyp ovládání a rozmístění | TEST: fyzika, modely, animace, optimalizace |
| Ukládání | KÓD: checkpointy a questy | TEST: opakované starty, staré uložené pozice |
| Quality assurance | Statické skripty | PRIORITA: skutečná kompilace UE 5.8, automatizované PIE a profilování |

Pracovní priorita D6: **kompilace a hratelnost**, potom kvalitní postavy + kostry/animace a interiéry, dále stabilita 100 km² světa. Nelze zaručit AAA kvalitu bez skutečných testů a profesionálních assetů.
