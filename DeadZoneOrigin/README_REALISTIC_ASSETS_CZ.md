# DEAD ZONE: ORIGIN — příprava realistických modelů (UE 5.8)

## Co tato verze umí

C++ automaticky zkusí najít rigovaný Skeletal Mesh podle druhu postavy v `/Game/Production/Characters/`. Pokud je tam platný rigovaný model, nahradí procedurální figurku. Když není, hra zůstane u původního náhradního modelu. Nic se samo nestahuje a žádné modely MetaHuman/Fab nejsou přibalené.

## Přesné cesty v Content Browseru

- Hráč: `Content/Production/Characters/Survivor/SK_Survivor`
- Sabrina / magická spojenkyně: `Content/Production/Characters/Sabrina/SK_Sabrina`
- Člověk zombie: `Content/Production/Characters/ZombieHuman/SK_ZombieHuman`
- Zombie pes: `Content/Production/Characters/ZombieDog/SK_ZombieDog`
- Zombie jelen: `Content/Production/Characters/ZombieDeer/SK_ZombieDeer`
- Zombie vrána: `Content/Production/Characters/ZombieCrow/SK_ZombieCrow`
- Mutant: `Content/Production/Characters/Mutant/SK_Mutant`

**Pozor:** Skeletal Mesh je jiný typ než Static Mesh. FBX/GLTF model musí obsahovat správnou kostru a skinning. U MetaHuman mohou být tělo, hlava a animace rozdělené: pro plný vzhled a mimiku používej sestavený MetaHuman Blueprint a napojení jeho komponent; samotné přiřazení těla do slotu nestačí k identické kvalitě.

## Nejrychlejší postup

1. Nainstaluj do Unreal 5.8 MetaHuman Creator Core Data a zapni plugin MetaHuman Creator.
2. V Unreal Editoru vytvoř vlastní realistickou postavu pro přeživšího; exportuj/sestav ji podle MetaHuman dokumentace.
3. Zdarma dostupný příklad zombie `Zombie Female: Nurse` z Fab si přidej do vlastní knihovny a importuj (ověř aktuální nabídku a licenci).
4. V Content Browseru přesuň vybraný Skeletal Mesh do jedné z uvedených složek a přejmenuj jej podle názvu slotu.
5. Animace (Idle, Walk, Run, Attack, Death) připoj přes vhodný Animation Blueprint; odlišné kostry retargetuj přes IK Rig / IK Retargeter. Zatím se nenastavují automaticky.
6. Stejně nahraď další zvířata. Mixamo funguje pro dvounohé humanoidy, ne pro psa, jelena nebo vránu.
7. Pro zdi, podlahy a kov použij PBR z Poly Haven: Base Color, Normal (DirectX), Roughness, případně Metallic a AO.

## Zdroje a licence

Viz `PRODUCTION_ASSET_MANIFEST.json`. MetaHuman a Fab balíčky vyžadují získání přes účet / přijetí licence. Nešíř raw obsah Fab/Mixamo ve veřejném GitHub repozitáři. Poly Haven uvádí CC0.

## Stav a omezení

Offline statické testy kontrolují přítomnost kódu a názvů cest, ale bez skutečného editoru Unreal nelze ověřit kompilaci, retargeting, rig, vzhled ani FPS. Tato verze je **asset-ready**, ne fotorealistický hotový build. Vylepšení směřuje k reálným modelům, ne k další syntetické figurce.

## Kandidáti pro nakažená zvířata

- Zombie pes: https://www.fab.com/listings/da3dfd97-2466-4f9d-ba58-3d29c85df972 (59 animací podle autora)
- Jelen: https://www.fab.com/listings/1e34db43-5c21-4dd2-b3cd-5c4a799b01f1 (34 animací)
- Vrána: https://www.fab.com/listings/2adf0937-5554-4dc4-993c-ef1b3a1f5525 (rigovaný pták)

Kvalita i cena se mění; stáhni přes svůj Fab účet a teprve pak uprav vzhled na nakažené varianty. Tyto binární modely nejsou v tomto ZIPu.
