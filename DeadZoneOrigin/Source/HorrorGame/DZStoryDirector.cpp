#include "DZStoryDirector.h"
#include "DZStoryNPC.h"
#include "DZCatFamiliar.h"
#include "HorrorSpawner.h"
#include "HorrorPlayer.h"
#include "HorrorWorldDirector.h"
#include "DeadZoneSaveGame.h"
#include "DeadZoneVisuals.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ADZStoryDirector::ADZStoryDirector()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.5f;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("StoryRoot"));
}
FVector ADZStoryDirector::GroundAt(float X,float Y) const
{
    AHorrorWorldDirector* Director=Cast<AHorrorWorldDirector>(UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass()));
    return FVector(X,Y,(Director?Director->TerrainHeightAt(X,Y):0.f));
}
void ADZStoryDirector::BeginPlay()
{
    Super::BeginPlay();
    if(const UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0)))
    {
        QuestStage=FMath::Clamp(Save->SabrinaQuestStage,0,7);
        RitualMask=Save->SabrinaRitualMask;
        TargetNestId=Save->SabrinaTargetNestId;
    }
    SpawnResidents();
    SpawnRitualStones();
}
FString ADZStoryDirector::GetTownNameAt(const FVector& Position) const
{
    const FVector2D P(Position.X,Position.Y);
    if(FVector2D::Distance(P,GreendaleLocation())<59000.f) return TEXT("GREENDALE");
    if(FVector2D::Distance(P,RiverdaleLocation())<59000.f) return TEXT("RIVERDALE");
    return TEXT("DIVOČINA");
}
FString ADZStoryDirector::GetQuestText() const
{
    switch(QuestStage)
    {
        case 0: return TEXT("RITUÁL: Najdi svého kocoura u úkrytu");
        case 1: return TEXT("RITUÁL: Najdi městečko Greendale");
        case 2: return TEXT("RITUÁL: Promluv s čarodějnicí Elarou [F6]");
        case 3: return FString::Printf(TEXT("RITUÁL: Aktivuj rituální kameny %d/3 [F6]"),
                     (RitualMask&1?1:0)+(RitualMask&2?1:0)+(RitualMask&4?1:0));
        case 4: return TEXT("RITUÁL: Vydej se do Riverdale, najdi svědka [F6]");
        case 5: return TEXT("RITUÁL: Znič označené mega hnízdo");
        case 6: return TEXT("RITUÁL: Promluv s kocourem [F6]");
        default: return TEXT("RITUÁL: Rituál dokončen. Greendale je bezpečnější.");
    }
}
FVector ADZStoryDirector::GetQuestLocation() const
{
    if(QuestStage==1 || QuestStage==2 || QuestStage==3)
        return GroundAt(GreendaleLocation().X,GreendaleLocation().Y);
    if(QuestStage==4) return GroundAt(RiverdaleLocation().X,RiverdaleLocation().Y);
    if(QuestStage==5)
    {
        TArray<AActor*> Nests;
        UGameplayStatics::GetAllActorsOfClass(this,AHorrorSpawner::StaticClass(),Nests);
        for(AActor* A:Nests)
            if(AHorrorSpawner* Spawner=Cast<AHorrorSpawner>(A))
                if(Spawner->NestId==TargetNestId)return Spawner->GetActorLocation();
    }
    if(QuestStage==0 || QuestStage==6)
        if(AActor* Witch=UGameplayStatics::GetActorOfClass(this,ADZCatFamiliar::StaticClass()))return Witch->GetActorLocation();
    return FVector::ZeroVector;
}
void ADZStoryDirector::SaveQuest()
{
    UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    if(!Save)Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::CreateSaveGameObject(UDeadZoneSaveGame::StaticClass()));
    if(!Save)return;
    Save->SabrinaQuestStage=QuestStage;
    Save->SabrinaRitualMask=RitualMask;
    Save->SabrinaTargetNestId=TargetNestId;
    UGameplayStatics::SaveGameToSlot(Save,TEXT("DeadZoneAutosave"),0);
}
void ADZStoryDirector::CompleteStage(int32 NewStage,AHorrorPlayer* Player,const FString& Notice)
{
    QuestStage=NewStage;
    SaveQuest();
    if(Player)Player->ShowLootMessage(Notice);
}
void ADZStoryDirector::ChooseNestTarget()
{
    if(TargetNestId>=0)return;
    TArray<AActor*> Nests;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorSpawner::StaticClass(),Nests);
    float Best=FLT_MAX;
    for(AActor* A:Nests)
    {
        AHorrorSpawner* Spawn=Cast<AHorrorSpawner>(A);
        if(!Spawn || !Spawn->bMegaNest)continue;
        const FVector2D At(Spawn->GetActorLocation().X,Spawn->GetActorLocation().Y);
        const float D=FVector2D::DistSquared(At,RiverdaleLocation());
        if(D<Best){Best=D;TargetNestId=Spawn->NestId;}
    }
    SaveQuest();
}
void ADZStoryDirector::Tick(float Dt)
{
    Super::Tick(Dt);
    AHorrorPlayer* Player=Cast<AHorrorPlayer>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!Player||Player->IsDead())return;
    const FVector Pos=Player->GetActorLocation();
    if(QuestStage==0)
    {
        if(AActor* Witch=UGameplayStatics::GetActorOfClass(this,ADZCatFamiliar::StaticClass()))
            if(FVector::DistSquared(Pos,Witch->GetActorLocation())<1800.f*1800.f)
                CompleteStage(1,Player,TEXT("Kocour: U města se probouzí rituál. Najdi své spojence."));
    }
    else if(QuestStage==1 && FVector2D::DistSquared(FVector2D(Pos.X,Pos.Y),GreendaleLocation())<18000.f*18000.f)
        CompleteStage(2,Player,TEXT("Greendale: Najdi čarodějnici Elaru u náměstí [F6]."));
    else if(QuestStage==5)
    {
        if(TargetNestId<0)ChooseNestTarget();
        const UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
        if(Save && (Save->DestroyedNestIds.Contains(TargetNestId) || TargetNestId<0))
            CompleteStage(6,Player,TEXT("Hnízdo padlo! Promluv s kocourem [F6]."));
    }
}
void ADZStoryDirector::TryInteract(AHorrorPlayer* Player)
{
    if(!Player||Player->IsDead())return;
    const FVector Here=Player->GetActorLocation();
    if(QuestStage==6)
    {
        if(AActor* Witch=UGameplayStatics::GetActorOfClass(this,ADZCatFamiliar::StaticClass()))
            if(FVector::DistSquared(Here,Witch->GetActorLocation())<850.f*850.f)
            {
                CompleteStage(7,Player,TEXT("Kocour: Zvládla jsi to. Rituál dokončen!"));
                Player->AddSupplies();return;
            }
    }
    if(QuestStage==3)
    {
        for(int32 I=0;I<RitualStones.Num();++I)
        {
            if(RitualMask&(1<<I))continue;
            if(AActor* Stone=RitualStones[I])
                if(FVector::DistSquared(Here,Stone->GetActorLocation())<550.f*550.f)
                {
                    RitualMask|=1<<I;
                    if(RitualMask==7)CompleteStage(4,Player,TEXT("Tři pečetě aktivovány. Čeká tě Riverdale."));
                    else{SaveQuest();Player->ShowLootMessage(TEXT("Aktivována čarodějná pečeť."));}
                    Stone->SetActorHiddenInGame(true);
                    return;
                }
        }
    }
    for(ADZStoryNPC* NPC:Residents)
    {
        if(!NPC||FVector::DistSquared(Here,NPC->GetActorLocation())>720.f*720.f)continue;
        Player->ShowLootMessage(NPC->GetNameAndDialogue());
        if(QuestStage==2 && NPC->CharacterName==TEXT("Elara"))
            CompleteStage(3,Player,TEXT("Elara: Aktivuj tři zapomenuté kameny kolem Greendale."));
        else if(QuestStage==4 && NPC->CharacterName==TEXT("Elias"))
        {
            ChooseNestTarget();
            CompleteStage(5,Player,TEXT("Elias: Nákaza vychází z obřího hnízda. Najdi a znič jádro!"));
        }
        return;
    }
    Player->ShowLootMessage(TEXT("F6: Přistup blíž k postavě nebo rituálnímu kameni."));
}
void ADZStoryDirector::SpawnResidents()
{
    struct FResident {const TCHAR* Name;const TCHAR* Talk;bool Witch;bool Greendale;float X;float Y;};
    const FResident People[]={
        {TEXT("Elara"),TEXT("V Greendale praskají staré pečetě. Potřebuji pomoc."),true,true,-150500.f,289000.f},
        {TEXT("Miriam"),TEXT("Knihovna ukrývá rodinné kroniky a nebezpečný grimoár."),true,true,-159000.f,295000.f},
        {TEXT("Rowan"),TEXT("V mlze jsem slyšel křik od kostela."),false,true,-161000.f,283000.f},
        {TEXT("Hazel"),TEXT("Po bouřce na hřbitově mizí světla."),true,true,-147000.f,299000.f},
        {TEXT("Nolan"),TEXT("Nákaza se šíří podél řeky."),false,true,-166000.f,289000.f},
        {TEXT("Ivy"),TEXT("V domě na kopci jsem našla symboly."),false,true,-153000.f,278000.f},
        {TEXT("Elias"),TEXT("Ve staré továrně vzniklo hnízdo; kolem hlídkují monstra."),false,false,310000.f,209000.f},
        {TEXT("Vera"),TEXT("Riverdale se bojí dalšího tornáda."),true,false,303000.f,216000.f},
        {TEXT("Cole"),TEXT("Cestu přes most chrání ozbrojené hlídky."),false,false,295000.f,207000.f},
        {TEXT("June"),TEXT("Dávej pozor na šířící se spory."),false,false,318000.f,214000.f},
        {TEXT("Riley"),TEXT("Důležité stopy jsou v opuštěné škole."),false,false,306000.f,198000.f},
        {TEXT("Maya"),TEXT("Po setmění tu lidé mizí."),false,false,291000.f,218000.f},
        {TEXT("Ada"),TEXT("Náš kostelní zvon ztichl ještě před bouří."),true,true,-151500.f,286500.f},
        {TEXT("Silas"),TEXT("Ztracené děti viděli u řeky, ale teď je tam ticho."),false,true,-157500.f,291500.f},
        {TEXT("Olive"),TEXT("Černé mraky se drží přímo nad hřbitovem."),false,true,-151000.f,292500.f},
        {TEXT("Esther"),TEXT("Našel se další magický symbol na zdi lékárny."),true,true,-159500.f,286000.f},
        {TEXT("Tobias"),TEXT("Večerní hlídku dnes nikdo nevystřídal."),false,true,-156000.f,294500.f},
        {TEXT("Damon"),TEXT("Silnici zablokovalo převrácené auto."),false,false,306500.f,207000.f},
        {TEXT("Sophie"),TEXT("Nikdo neví, co se děje v opuštěném hotelu."),false,false,310000.f,212500.f},
        {TEXT("Felix"),TEXT("Po poslední bouři se nám ztratil generátor."),false,false,304000.f,204000.f},
        {TEXT("Nora"),TEXT("Nemocnice potřebuje léky a čistou vodu."),false,false,302000.f,212000.f},
        {TEXT("Caleb"),TEXT("Ve skladu jsou ještě zásoby. Hlídej si záda."),false,false,308000.f,206000.f},
        // D5 neighbors stand near walkable town squares so social encounters are testable.
        {TEXT("Lena"),TEXT("Ráno je náměstí skoro normální. A pak přijde mlha."),false,true,-154000.f,290500.f},
        {TEXT("Amos"),TEXT("U stánků se scházíme, dokud je světlo."),false,true,-155500.f,289500.f},
        {TEXT("Petra"),TEXT("Dnes otevřu obchod, i kdyby pršelo."),false,true,-156200.f,291400.f},
        {TEXT("Iris"),TEXT("Slyšela jsem hlasy z lesa, ale nikdo tam nebyl."),true,true,-153800.f,288700.f},
        {TEXT("Jack"),TEXT("Staré rádio v dílně pořád zachytává nouzový signál."),false,false,305200.f,210500.f},
        {TEXT("Tessa"),TEXT("Večer se tu radši držíme pohromadě."),false,false,304200.f,209500.f},
        {TEXT("Bea"),TEXT("Ošetřovna je plná. Potřebujeme zásoby."),false,false,306100.f,210900.f},
        {TEXT("Finn"),TEXT("Po cestě jsem zahlédl zelené světlo."),false,false,303900.f,211600.f}
    };
    for(const FResident& R:People)
    {
        const FTransform Transform(FRotator::ZeroRotator,GroundAt(R.X,R.Y));
        ADZStoryNPC* NPC=GetWorld()->SpawnActorDeferred<ADZStoryNPC>(ADZStoryNPC::StaticClass(),Transform);
        if(!NPC)continue;
        NPC->CharacterName=R.Name;NPC->Dialogue=R.Talk;NPC->bWitch=R.Witch;NPC->bGreendale=R.Greendale;
        NPC->bQuestGiver=(NPC->CharacterName==TEXT("Elara") || NPC->CharacterName==TEXT("Elias"));
        if(NPC->bWitch) NPC->Occupation=EDZCitizenRole::Witch;
        else if(NPC->CharacterName==TEXT("Nora") || NPC->CharacterName==TEXT("Bea"))
            NPC->Occupation=EDZCitizenRole::Medic;
        else if(NPC->CharacterName==TEXT("Cole") || NPC->CharacterName==TEXT("Tobias") || NPC->CharacterName==TEXT("Jack"))
            NPC->Occupation=EDZCitizenRole::Guard;
        else if(NPC->CharacterName==TEXT("Petra") || NPC->CharacterName==TEXT("Caleb") || NPC->CharacterName==TEXT("Amos"))
            NPC->Occupation=EDZCitizenRole::Merchant;
        // The two quest-critical characters stay close to their mission position.
        NPC->WanderRadiusCm=(NPC->CharacterName==TEXT("Elara") || NPC->CharacterName==TEXT("Elias"))?470.f:1800.f;
        NPC->WalkingSpeedCm=NPC->bWitch?95.f:120.f;
        UGameplayStatics::FinishSpawningActor(NPC,Transform);
        Residents.Add(NPC);
    }
}
void ADZStoryDirector::SpawnRitualStones()
{
    const FVector2D RitualPositions[]={FVector2D(-164000.f,274000.f),FVector2D(-140000.f,286000.f),FVector2D(-159000.f,306000.f)};
    for(int32 I=0;I<3;++I)
    {
        const FVector P=GroundAt(RitualPositions[I].X,RitualPositions[I].Y);
        AActor* Stone=GetWorld()->SpawnActor<AActor>(P,FRotator::ZeroRotator);
        if(!Stone)continue;
        USceneComponent* Root=NewObject<USceneComponent>(Stone,TEXT("RitualRoot"));
        Stone->SetRootComponent(Root);Root->RegisterComponent();
        UStaticMeshComponent* Pedestal=NewObject<UStaticMeshComponent>(Stone,TEXT("RitualStone"));
        Pedestal->SetupAttachment(Root);
        Pedestal->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cylinder")));
        Pedestal->SetRelativeScale3D(FVector(2.f,2.f,4.8f));
        Pedestal->SetRelativeLocation(FVector(0,0,210));
        Pedestal->SetMaterial(0,DeadZoneVisuals::ColorMaterial(Stone,FLinearColor(.13f,.09f,.17f)));
        Pedestal->RegisterComponent();
        UPointLightComponent* Light=NewObject<UPointLightComponent>(Stone,TEXT("RitualGlow"));
        Light->SetupAttachment(Root);Light->SetRelativeLocation(FVector(0,0,430));
        Light->SetLightColor(FLinearColor(.4f,.1f,.8f));Light->SetIntensity(5000.f);Light->SetAttenuationRadius(1200.f);
        Light->RegisterComponent();
        if(RitualMask & (1<<I))Stone->SetActorHiddenInGame(true);
        RitualStones.Add(Stone);
    }
}
