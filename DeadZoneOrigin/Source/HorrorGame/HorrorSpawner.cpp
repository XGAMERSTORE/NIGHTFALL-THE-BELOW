#include "HorrorSpawner.h"
#include "HorrorPulse.h"
#include "DZMegaNestZone.h"
#include "HorrorWorldDirector.h"
#include "DeadZoneVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

AHorrorSpawner::AHorrorSpawner()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .2f;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("NestRoot"));

    Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InfectedRoots"));
    Base->SetupAttachment(RootComponent);
    Base->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cylinder")));
    Base->SetRelativeScale3D(FVector(3.5f,3.5f,3.f));

    Tumor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Heart"));
    Tumor->SetupAttachment(RootComponent);
    Tumor->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Sphere")));
    Tumor->SetRelativeLocation(FVector(0,0,200));
    Tumor->SetRelativeScale3D(FVector(2.5f));

    OuterShell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OuterShell"));
    OuterShell->SetupAttachment(RootComponent);
    OuterShell->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Sphere")));
    OuterShell->SetRelativeLocation(FVector(0,0,380));
    OuterShell->SetRelativeScale3D(FVector(8.f,8.f,4.3f));
    OuterShell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OuterShell->SetVisibility(false);

    InnerChamber = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InnerChamber"));
    InnerChamber->SetupAttachment(RootComponent);
    InnerChamber->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cylinder")));
    InnerChamber->SetRelativeLocation(FVector(0,0,260));
    InnerChamber->SetRelativeScale3D(FVector(6.f,6.f,5.3f));
    InnerChamber->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InnerChamber->SetVisibility(false);

    SpineCrown = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpineCrown"));
    SpineCrown->SetupAttachment(RootComponent);
    SpineCrown->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cone")));
    SpineCrown->SetRelativeLocation(FVector(0,0,1030));
    SpineCrown->SetRelativeScale3D(FVector(9.f,9.f,13.f));
    SpineCrown->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SpineCrown->SetVisibility(false);

    Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("CorruptedLight"));
    Glow->SetupAttachment(RootComponent);
    Glow->SetRelativeLocation(FVector(0,0,240));
    Glow->SetIntensity(16000.f);
    Glow->SetAttenuationRadius(2200.f);
    Glow->SetLightColor(FLinearColor(1.f, .012f, .01f));
}

void AHorrorSpawner::BeginPlay()
{
    Super::BeginPlay();
    TerrainDirector=Cast<AHorrorWorldDirector>(UGameplayStatics::GetActorOfClass(
        this,AHorrorWorldDirector::StaticClass()));
    Health = MaxHealth;
    Base->SetMaterial(0, DeadZoneVisuals::ColorMaterial(this, FLinearColor(.16f,.09f,.08f)));
    UMaterialInterface* Infection=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Infection.M_Infection"));
    UMaterialInstanceDynamic* FleshMat = Infection ? nullptr : DeadZoneVisuals::ColorMaterial(this,FLinearColor(.8f,.025f,.03f));
    Tumor->SetMaterial(0,Infection?Infection:FleshMat);
    OuterShell->SetMaterial(0,Infection?Infection:DeadZoneVisuals::ColorMaterial(this,FLinearColor(.28f,.07f,.05f)));
    InnerChamber->SetMaterial(0,Infection?Infection:DeadZoneVisuals::ColorMaterial(this,FLinearColor(.07f,.03f,.03f)));
    SpineCrown->SetMaterial(0,Infection?Infection:DeadZoneVisuals::ColorMaterial(this,FLinearColor(.20f,.18f,.12f)));
    if (SpeciesPool.IsEmpty()) SpeciesPool = { EEnemySpecies::ZombieHuman, EEnemySpecies::ZombieHuman, EEnemySpecies::ZombieDog, EEnemySpecies::ZombieDeer, EEnemySpecies::ZombieCrow, EEnemySpecies::Mutant };

    if (bMegaNest)
    {
        MaxHealth = FMath::Max(MaxHealth, 5000.f);
        Health = MaxHealth;
        SpawnInterval = FMath::Min(SpawnInterval, 2.1f);
        MaxAlive = FMath::Max(MaxAlive, 13);
        SpawnRadius = FMath::Max(SpawnRadius, 2800.f);
        ActivationRange = FMath::Max(ActivationRange, 26000.f);
        Base->SetRelativeScale3D(FVector(9.f,9.f,2.8f));
        Tumor->SetRelativeLocation(FVector(0,0,520));
        Tumor->SetRelativeScale3D(FVector(4.5f));
        // Deprecated opaque egg/ball meshes are kept invisible. The new
        // semi-transparent dome and interior are built by ADZMegaNestZone.
        OuterShell->SetVisibility(false);
        InnerChamber->SetVisibility(false);
        SpineCrown->SetVisibility(false);
        Glow->SetIntensity(56000.f);
        Glow->SetAttenuationRadius(7800.f);
        InitializeMegaNest();
    }

    GetWorldTimerManager().SetTimer(SpawnTimer, this, &AHorrorSpawner::SpawnTick, SpawnInterval, true, FMath::FRandRange(0.2f,3.f));
}

void AHorrorSpawner::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bMegaNest)
    {
        UpdateMegaNestState();
    }
}

void AHorrorSpawner::InitializeMegaNest()
{
    const FTransform ZoneTransform(FRotator::ZeroRotator,GetActorLocation());
    MegaZone=GetWorld()->SpawnActorDeferred<ADZMegaNestZone>(ADZMegaNestZone::StaticClass(),
        ZoneTransform,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if(MegaZone)
    {
        MegaZone->NestId=NestId;
        MegaZone->DomeRadiusCm=FMath::Max(17000.f,ZoneRadius);
        MegaZone->OuterGrowthCount=4;
        MegaZone->InnerGrowthCount=3;
        UGameplayStatics::FinishSpawningActor(MegaZone,ZoneTransform);
    }
}

bool AHorrorSpawner::IsMegaNestLocked() const
{
    return bMegaNest && IsValid(MegaZone) && !MegaZone->IsLiberated() &&
        MegaZone->CurrentPhase()!=EDZMegaNestPhase::ExposedCore;
}

void AHorrorSpawner::UpdateMegaNestState()
{
    if(!IsValid(MegaZone)) return;
    if(MegaZone->IsLiberated())
    {
        DestroySpawner();
        return;
    }
    const int32 CurrentPhase=static_cast<int32>(MegaZone->CurrentPhase());
    if(CurrentPhase==LastMegaPhase) return;
    LastMegaPhase=CurrentPhase;
    // Defense pressure rises as the player approaches the central heart.
    float PhaseInterval=SpawnInterval;
    if(MegaZone->CurrentPhase()==EDZMegaNestPhase::InnerGrowths)
    {
        PhaseInterval=FMath::Min(SpawnInterval,1.6f);
        MaxAlive=FMath::Max(MaxAlive,17);
    }
    else if(MegaZone->CurrentPhase()==EDZMegaNestPhase::ExposedCore)
    {
        PhaseInterval=FMath::Min(SpawnInterval,1.2f);
        MaxAlive=FMath::Max(MaxAlive,19);
    }
    GetWorldTimerManager().SetTimer(SpawnTimer,this,&AHorrorSpawner::SpawnTick,
        FMath::Max(.8f,PhaseInterval),true);
    UE_LOG(LogTemp,Display,TEXT("DEAD ZONE: nest %d stage %d wave interval %.2fs cap %d"),
        NestId,CurrentPhase,PhaseInterval,MaxAlive);
}

void AHorrorSpawner::SpawnTick()
{
    if (Alive >= MaxAlive) return;
    APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!Player || FVector::DistSquared2D(Player->GetActorLocation(), GetActorLocation()) > ActivationRange*ActivationRange) return;

    // Avoid popping enemies directly on the player, and anchor all spawned
    // creatures to the same heightfield as roads, vegetation and structures.
    FVector SpawnLocation=GetActorLocation()+FVector(0.f,0.f,250.f);
    bool bFoundSpawn=false;
    for(int32 Attempt=0;Attempt<8;++Attempt)
    {
        const float Angle=FMath::FRandRange(-PI,PI);
        const float Radius=FMath::Sqrt(FMath::Lerp(FMath::Square(SpawnRadius*.32f),
            FMath::Square(SpawnRadius),FMath::FRand()));
        const float X=GetActorLocation().X+FMath::Cos(Angle)*Radius;
        const float Y=GetActorLocation().Y+FMath::Sin(Angle)*Radius;
        const float Z=TerrainDirector?TerrainDirector->TerrainHeightAt(X,Y)+170.f:
            GetActorLocation().Z+250.f;
        const FVector Candidate(X,Y,Z);
        if(FVector::DistSquared2D(Player->GetActorLocation(),Candidate)>
            FMath::Square(bMegaNest?1300.f:750.f))
        {
            SpawnLocation=Candidate;
            bFoundSpawn=true;
            break;
        }
    }
    if(!bFoundSpawn) return;
    const FTransform SpawnTransform(FRotator(0,FMath::FRandRange(0.f,360.f),0),SpawnLocation);
    UClass* ClassToSpawn = AHorrorEnemy::StaticClass();
    if (!EnemyClasses.IsEmpty())
    {
        const int32 ChosenIndex = FMath::RandRange(0, EnemyClasses.Num() - 1);
        if (UClass* CustomEnemyClass = EnemyClasses[ChosenIndex].Get())
        {
            ClassToSpawn = CustomEnemyClass;
        }
    }
    AHorrorEnemy* Enemy = GetWorld()->SpawnActorDeferred<AHorrorEnemy>(ClassToSpawn, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
    if (Enemy)
    {
        Enemy->Species = SpeciesPool[FMath::RandRange(0, SpeciesPool.Num()-1)];
        Enemy->DetectionRange = bMegaNest ? 7000.f : 5500.f;
        UGameplayStatics::FinishSpawningActor(Enemy, SpawnTransform);
        ++Alive;
        Enemy->OnEnemyDied.AddDynamic(this, &AHorrorSpawner::HandleEnemyDied);
    }
}

void AHorrorSpawner::HandleEnemyDied(AHorrorEnemy*) { Alive = FMath::Max(0,Alive-1); }

float AHorrorSpawner::TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer)
{
    if (Damage <= 0) return 0;
    if (bMegaNest) return 0.f; // mega nests only fall when the inner core is destroyed
    float Applied = Super::TakeDamage(Damage, Event, EventInstigator, Causer);
    Health -= Applied;
    if (Health <= 0) DestroySpawner();
    return Applied;
}

void AHorrorSpawner::DestroySpawner()
{
    GetWorldTimerManager().ClearTimer(SpawnTimer);
    if(IsValid(MegaZone)) MegaZone->MarkLiberated();
    OnSpawnerDestroyed.Broadcast(this);
    if (AHorrorPulse* Pulse = GetWorld()->SpawnActor<AHorrorPulse>(GetActorLocation()+FVector(0,0,200), FRotator::ZeroRotator)) Pulse->SetBlastColor(FLinearColor(1.f,.02f,.01f));
    Destroy();
}
