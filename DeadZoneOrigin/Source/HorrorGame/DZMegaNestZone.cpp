#include "DZMegaNestZone.h"
#include "DZNestWeakPoint.h"
#include "HorrorWorldDirector.h"
#include "HorrorCore.h"
#include "DeadZoneSaveGame.h"
#include "DeadZoneVisuals.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

ADZMegaNestZone::ADZMegaNestZone()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.25f;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("ZoneRoot"));
    RootComponent=SceneRoot;
    MembraneDome=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("AlmostInvisibleBubble"));
    MembraneDome->SetupAttachment(SceneRoot);
    MembraneDome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MembraneDome->SetCastShadow(false);
    EntrySeal=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InnerChamberSeal"));
    EntrySeal->SetupAttachment(SceneRoot);
    EntrySeal->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    CoreLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("HeartGlow"));
    CoreLight->SetupAttachment(SceneRoot);
    CoreLight->SetRelativeLocation(FVector(0,0,700));
    CoreLight->SetIntensity(18000.f);
    CoreLight->SetAttenuationRadius(6000.f);
    CoreLight->SetLightColor(FLinearColor(.9f,.08f,.13f));
}

void ADZMegaNestZone::BeginPlay()
{
    Super::BeginPlay();
    CachedDirector=Cast<AHorrorWorldDirector>(UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass()));
    CreateDome();
    CreateArena();
    CreateGrowthsAndCore();
    bInitialized=true;
}

FVector ADZMegaNestZone::GroundedOffset(float DX,float DY,float Up) const
{
    float Z=0.f;
    if(CachedDirector)
        Z=CachedDirector->TerrainHeightAt(GetActorLocation().X+DX,GetActorLocation().Y+DY)-GetActorLocation().Z;
    return FVector(DX,DY,Z+Up);
}

void ADZMegaNestZone::CreateDome()
{
    constexpr int32 Longitude=64, Latitude=24;
    TArray<FVector> Vertices;
    TArray<int32> Indices;
    TArray<FVector> Normals;
    TArray<FVector2D> UV;
    const float HeightScale=.76f;
    for(int32 Lat=0;Lat<=Latitude;++Lat)
    {
        const float T=(PI*.5f)*Lat/Latitude;
        for(int32 Lon=0;Lon<=Longitude;++Lon)
        {
            const float Angle=2.f*PI*Lon/Longitude;
            const float Ring=DomeRadiusCm*FMath::Cos(T);
            const float X=Ring*FMath::Cos(Angle);
            const float Y=Ring*FMath::Sin(Angle);
            const float Z=DomeRadiusCm*HeightScale*FMath::Sin(T);
            const float Distortion=1.f+.008f*FMath::Sin(Angle*17.f+T*11.f);
            Vertices.Add(FVector(X*Distortion,Y*Distortion,Z));
            Normals.Add(FVector(FMath::Cos(T)*FMath::Cos(Angle),FMath::Cos(T)*FMath::Sin(Angle),FMath::Sin(T)).GetSafeNormal());
            UV.Add(FVector2D((float)Lon/Longitude*4.f,(float)Lat/Latitude));
            if(Lat<Latitude && Lon<Longitude)
            {
                const int32 A=Lat*(Longitude+1)+Lon;
                const int32 B=A+1;
                const int32 C=A+Longitude+1;
                const int32 D=C+1;
                Indices.Add(A);Indices.Add(B);Indices.Add(C);
                Indices.Add(B);Indices.Add(D);Indices.Add(C);
            }
        }
    }
    TArray<FLinearColor> EmptyColors;
    TArray<FProcMeshTangent> EmptyTangents;
    MembraneDome->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,UV,EmptyColors,EmptyTangents,false,false);
    // NEVER display an opaque fallback sphere. Without the translucent material
    // the dome is intentionally invisible, while its gameplay zone still works.
    UMaterialInterface* DomeMat=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Production/MegaNest/M_AlmostInvisibleMembrane.M_AlmostInvisibleMembrane"));
    if(DomeMat)
    {
        MembraneDome->SetMaterial(0,DomeMat);
        MembraneDome->SetVisibility(true);
    }
    else
    {
        MembraneDome->SetVisibility(false);
        UE_LOG(LogTemp,Warning,TEXT("DEAD ZONE: install Tools/InstallMegaNestArtInUnreal.py to reveal the translucent nest boundary"));
    }
}

UHierarchicalInstancedStaticMeshComponent* ADZMegaNestZone::NewStructure(
    const TCHAR* Name,const TCHAR* MeshName,const TCHAR* ProductionMeshPath,bool bCollide)
{
    UHierarchicalInstancedStaticMeshComponent* Piece=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,FName(Name));
    Piece->SetupAttachment(SceneRoot);
    UStaticMesh* Asset=ProductionMeshPath?LoadObject<UStaticMesh>(nullptr,ProductionMeshPath):nullptr;
    if(!Asset) Asset=DeadZoneVisuals::Shape(MeshName);
    Piece->SetStaticMesh(Asset);
    if(!ProductionMeshPath || !LoadObject<UStaticMesh>(nullptr,ProductionMeshPath))
    {
        UMaterialInterface* Flesh=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Infection.M_Infection"));
        if(!Flesh) Flesh=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.14f,.065f,.08f));
        Piece->SetMaterial(0,Flesh);
    }
    Piece->SetCollisionEnabled(bCollide?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
    Piece->SetCollisionResponseToAllChannels(bCollide?ECR_Block:ECR_Ignore);
    AddInstanceComponent(Piece);
    Piece->RegisterComponent();
    Architecture.Add(Piece);
    return Piece;
}

void ADZMegaNestZone::PlaceStructure(UHierarchicalInstancedStaticMeshComponent* Component,
    const FVector& RelativeLocation,const FVector& Scale,const FRotator& Rotation)
{
    if(Component) Component->AddInstance(FTransform(Rotation,RelativeLocation,Scale));
}

void ADZMegaNestZone::CreateArena()
{
    // The dome marks a *walk-through* biome, not a solid bubble or a blocking shell.
    auto* Tendrils=NewStructure(TEXT("InfestationTendrils"),TEXT("Cone"),
        TEXT("/Game/Production/MegaNest/SM_OrganicTendril.SM_OrganicTendril"),false);
    auto* Columns=NewStructure(TEXT("InfectedColumns"),TEXT("Cylinder"),
        TEXT("/Game/Production/MegaNest/SM_CavernColumn.SM_CavernColumn"),true);
    auto* ChamberWall=NewStructure(TEXT("InfectedChamberWalls"),TEXT("Cube"),
        TEXT("/Game/Production/MegaNest/SM_CavernWall.SM_CavernWall"),true);
    auto* Roof=NewStructure(TEXT("InnerCavernRoof"),TEXT("Cube"),
        TEXT("/Game/Production/MegaNest/SM_CavernCeiling.SM_CavernCeiling"),true);
    auto* Floor=NewStructure(TEXT("RitualFloor"),TEXT("Cylinder"),
        TEXT("/Game/Production/MegaNest/SM_CavernFloor.SM_CavernFloor"),true);

    // Radial corruption pylons outline 170m of contaminated forest.
    for(int32 I=0;I<32;++I)
    {
        const float A=2.f*PI*I/32.f;
        const float R=DomeRadiusCm*.80f;
        const float X=FMath::Cos(A)*R,Y=FMath::Sin(A)*R;
        PlaceStructure(Tendrils,GroundedOffset(X,Y,520.f),FVector(2.2f,2.2f,11.f),FRotator(0,FMath::RadiansToDegrees(A),0));
    }
    // Outer objective yard / gauntlet; natural player entrance on -X.
    for(int32 I=0;I<12;++I)
    {
        const float A=2.f*PI*I/12.f;
        const float R=7500.f;
        PlaceStructure(Columns,GroundedOffset(FMath::Cos(A)*R,FMath::Sin(A)*R,650.f),FVector(1.5f,1.5f,11.f));
    }
    // Three-sided open chamber with actual interior, wide exterior passage and
    // a single inner seal on west approach. Do not cover the player's path.
    const float RoomRadius=2600.f;
    for(int32 I=0;I<16;++I)
    {
        const float A=2.f*PI*I/16.f;
        // Leave a wide door in the west wall; entering from the infestation yard works.
        if(I==8) continue; // one wide west-side entrance
        const float X=FMath::Cos(A)*RoomRadius,Y=FMath::Sin(A)*RoomRadius;
        PlaceStructure(ChamberWall,GroundedOffset(X,Y,650.f),FVector(.65f,9.7f,12.f),
            FRotator(0,FMath::RadiansToDegrees(A)+90.f,0));
    }
    for(int32 I=0;I<12;++I)
    {
        const float A=2.f*PI*I/12.f;
        PlaceStructure(Columns,GroundedOffset(FMath::Cos(A)*RoomRadius,FMath::Sin(A)*RoomRadius,800.f),FVector(.9f,.9f,13.f));
    }
    // A raised hub and ceiling pieces leave a traversable central space.
    PlaceStructure(Floor,GroundedOffset(0,0,12.f),FVector(23.f,23.f,.28f));
    for(int32 I=0;I<8;++I)
    {
        const float A=2.f*PI*I/8.f;
        PlaceStructure(Roof,GroundedOffset(FMath::Cos(A)*1820.f,FMath::Sin(A)*1820.f,1320.f),
            FVector(1.0f,9.f,.60f),FRotator(0,FMath::RadiansToDegrees(A)+90.f,0));
    }
    // Two roughly parallel corridor walls create a grounded western approach.
    for(const float Y : {-620.f,620.f})
    {
        for(int32 I=0; I<4; ++I)
        {
            const float X=-5200.f+I*850.f;
            PlaceStructure(ChamberWall,GroundedOffset(X,Y,500.f),FVector(8.2f,.45f,9.f));
        }
    }
    EntrySeal->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube")));
    EntrySeal->SetRelativeLocation(GroundedOffset(-2630.f,0.f,600.f));
    EntrySeal->SetRelativeScale3D(FVector(.35f,12.f,11.8f));
    UMaterialInterface* SealMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Infection.M_Infection"));
    if(SealMat) EntrySeal->SetMaterial(0,SealMat);
}

void ADZMegaNestZone::CreateGrowthsAndCore()
{
    // The save exists independently of this runtime actor. Destroyed weak points
    // stay destroyed even if the player exits the game before reaching the core.
    const UDeadZoneSaveGame* Saved=Cast<UDeadZoneSaveGame>(
        UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    const float FirstRadius=7800.f;
    for(int32 I=0;I<FMath::Clamp(OuterGrowthCount,2,8);++I)
    {
        const int32 SaveKey=NestId*32+I;
        if(NestId>=0 && Saved && Saved->DestroyedMegaGrowthIds.Contains(SaveKey)) continue;
        const float A=2.f*PI*I/FMath::Clamp(OuterGrowthCount,2,8)+.48f;
        const FVector P=GetActorLocation()+GroundedOffset(FMath::Cos(A)*FirstRadius,FMath::Sin(A)*FirstRadius,330.f);
        const FTransform SpawnTransform(FRotator::ZeroRotator,P);
        ADZNestWeakPoint* Growth=GetWorld()->SpawnActorDeferred<ADZNestWeakPoint>(ADZNestWeakPoint::StaticClass(),SpawnTransform,this);
        if(!Growth) continue;
        Growth->bInnerGrowth=false;
        Growth->NestId=NestId;
        Growth->GrowthIndex=I;
        Growth->MaxHealth=380.f;
        UGameplayStatics::FinishSpawningActor(Growth,SpawnTransform);
        Growth->OnGrowthDestroyed.AddDynamic(this,&ADZMegaNestZone::HandleGrowthDestroyed);
        OuterGrowths.Add(Growth);
    }
    for(int32 I=0;I<FMath::Clamp(InnerGrowthCount,2,6);++I)
    {
        const int32 SaveKey=NestId*32+16+I;
        if(NestId>=0 && Saved && Saved->DestroyedMegaGrowthIds.Contains(SaveKey)) continue;
        const float A=2.f*PI*I/FMath::Clamp(InnerGrowthCount,2,6)+.26f;
        const FVector P=GetActorLocation()+GroundedOffset(FMath::Cos(A)*1550.f,FMath::Sin(A)*1550.f,340.f);
        const FTransform SpawnTransform(FRotator::ZeroRotator,P);
        ADZNestWeakPoint* Growth=GetWorld()->SpawnActorDeferred<ADZNestWeakPoint>(ADZNestWeakPoint::StaticClass(),SpawnTransform,this);
        if(!Growth) continue;
        Growth->bInnerGrowth=true;
        Growth->NestId=NestId;
        Growth->GrowthIndex=I;
        Growth->MaxHealth=520.f;
        UGameplayStatics::FinishSpawningActor(Growth,SpawnTransform);
        Growth->OnGrowthDestroyed.AddDynamic(this,&ADZMegaNestZone::HandleGrowthDestroyed);
        Growth->SetGrowthProtected(true);
        InnerGrowths.Add(Growth);
    }
    const FVector P=GetActorLocation()+GroundedOffset(0.f,0.f,120.f);
    const FTransform SpawnTransform(FRotator::ZeroRotator,P);
    HeartCore=GetWorld()->SpawnActorDeferred<AHorrorCore>(AHorrorCore::StaticClass(),SpawnTransform,this);
    if(HeartCore)
    {
        HeartCore->bEmbeddedNestCore=true;
        HeartCore->MaxHealth=3600.f;
        UGameplayStatics::FinishSpawningActor(HeartCore,SpawnTransform);
        HeartCore->SetVulnerable(false);
    }
}

void ADZMegaNestZone::HandleGrowthDestroyed(ADZNestWeakPoint* Growth, int32 GrowthIndex)
{
    if(!Growth || NestId<0 || GrowthIndex<0 || GrowthIndex>=16) return;
    const int32 SaveKey=NestId*32+(Growth->bInnerGrowth?16:0)+GrowthIndex;
    UDeadZoneSaveGame* Saved=Cast<UDeadZoneSaveGame>(
        UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    if(!Saved) Saved=Cast<UDeadZoneSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UDeadZoneSaveGame::StaticClass()));
    if(!Saved) return;
    Saved->DestroyedMegaGrowthIds.AddUnique(SaveKey);
    const bool bWritten=UGameplayStatics::SaveGameToSlot(Saved,TEXT("DeadZoneAutosave"),0);
    UE_LOG(LogTemp,Display,TEXT("DEAD ZONE: saved mega nest growth %d for nest %d (ok=%d)"),
        GrowthIndex,NestId,bWritten?1:0);
}

int32 ADZMegaNestZone::RemainingOuterGrowths() const
{
    int32 Result=0;
    for(const TObjectPtr<ADZNestWeakPoint>& Weak : OuterGrowths) if(IsValid(Weak.Get())) ++Result;
    return Result;
}

int32 ADZMegaNestZone::RemainingInnerGrowths() const
{
    int32 Result=0;
    for(const TObjectPtr<ADZNestWeakPoint>& Weak : InnerGrowths) if(IsValid(Weak.Get())) ++Result;
    return Result;
}

FVector ADZMegaNestZone::GetObjectiveWorldLocation(const FVector& Observer) const
{
    const TArray<TObjectPtr<ADZNestWeakPoint>>* Targets=nullptr;
    if(Phase==EDZMegaNestPhase::OuterGrowths) Targets=&OuterGrowths;
    else if(Phase==EDZMegaNestPhase::InnerGrowths) Targets=&InnerGrowths;
    if(Targets)
    {
        FVector Best=GetActorLocation();
        float BestDistance=TNumericLimits<float>::Max();
        for(const TObjectPtr<ADZNestWeakPoint>& Growth:*Targets)
        {
            if(!IsValid(Growth.Get())) continue;
            const FVector At=Growth->GetActorLocation();
            const float Dist=FVector::DistSquared2D(Observer,At);
            if(Dist<BestDistance) {BestDistance=Dist; Best=At;}
        }
        if(BestDistance<TNumericLimits<float>::Max()) return Best;
    }
    if(IsValid(HeartCore)) return HeartCore->GetActorLocation();
    return GetActorLocation();
}

FString ADZMegaNestZone::ObjectiveText() const
{
    switch(Phase)
    {
        case EDZMegaNestPhase::OuterGrowths:
            return FString::Printf(TEXT("Hnízdo %d: vnější výrůstky %d"),NestId,RemainingOuterGrowths());
        case EDZMegaNestPhase::InnerGrowths:
            return FString::Printf(TEXT("Hnízdo %d: vstup do komory, znič %d uzlů"),NestId,RemainingInnerGrowths());
        case EDZMegaNestPhase::ExposedCore:
            return FString::Printf(TEXT("Hnízdo %d: ODHALENÉ JÁDRO – znič ho!"),NestId);
        default: return TEXT("Hnízdo osvobozeno");
    }
}

void ADZMegaNestZone::UpdatePhase()
{
    if(!bInitialized || Phase==EDZMegaNestPhase::Liberated) return;
    if(Phase==EDZMegaNestPhase::OuterGrowths && RemainingOuterGrowths()==0)
    {
        Phase=EDZMegaNestPhase::InnerGrowths;
        EntrySeal->SetVisibility(false);
        EntrySeal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        for(const TObjectPtr<ADZNestWeakPoint>& Growth:InnerGrowths) if(IsValid(Growth.Get())) Growth->SetGrowthProtected(false);
        CoreLight->SetLightColor(FLinearColor(.8f,.30f,.1f));
    }
    if(Phase==EDZMegaNestPhase::InnerGrowths && RemainingInnerGrowths()==0)
    {
        Phase=EDZMegaNestPhase::ExposedCore;
        if(IsValid(HeartCore)) HeartCore->SetVulnerable(true);
        CoreLight->SetLightColor(FLinearColor(.25f,1.f,.14f));
    }
    if(Phase==EDZMegaNestPhase::ExposedCore && !IsValid(HeartCore)) MarkLiberated();
}

void ADZMegaNestZone::StartCorruptionPulse()
{
    APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player) return;
    const float Dist=FVector::Dist2D(Player->GetActorLocation(),GetActorLocation());
    if(Dist<6700.f && Phase!=EDZMegaNestPhase::Liberated)
    {
        UGameplayStatics::ApplyDamage(Player,5.f,nullptr,this,nullptr);
        CoreLight->SetIntensity(26000.f);
    }
    else CoreLight->SetIntensity(12000.f);
}

void ADZMegaNestZone::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdatePhase();
    if(Phase==EDZMegaNestPhase::Liberated) return;
    APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player || FVector::DistSquared2D(Player->GetActorLocation(),GetActorLocation()) > FMath::Square(DomeRadiusCm*1.1f)) return;
    CorruptionTimer+=DeltaTime;
    if(CorruptionTimer>5.5f)
    {
        CorruptionTimer=0.f;
        StartCorruptionPulse();
    }
}

void ADZMegaNestZone::MarkLiberated()
{
    if(Phase==EDZMegaNestPhase::Liberated) return;
    Phase=EDZMegaNestPhase::Liberated;
    MembraneDome->SetVisibility(false);
    EntrySeal->SetVisibility(false);
    EntrySeal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CoreLight->SetIntensity(0.f);
    for(const TObjectPtr<ADZNestWeakPoint>& Growth:OuterGrowths) if(IsValid(Growth.Get())) Growth->Destroy();
    for(const TObjectPtr<ADZNestWeakPoint>& Growth:InnerGrowths) if(IsValid(Growth.Get())) Growth->Destroy();
    UE_LOG(LogTemp,Display,TEXT("DEAD ZONE: mega nest %d liberated; bubble collapsed"),NestId);
}
