#include "DZDefense.h"
#include "HorrorEnemy.h"
#include "HorrorPulse.h"
#include "DeadZoneVisuals.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ADZDefense::ADZDefense()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .1f;
    BaseCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("DefenseCollision"));
    RootComponent = BaseCollision;
    BaseCollision->SetBoxExtent(FVector(95.f,95.f,105.f));
    BaseCollision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Pedestal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DefenseBody"));
    Pedestal->SetupAttachment(BaseCollision);
    Pedestal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TurretHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RotationHead"));
    TurretHead->SetupAttachment(BaseCollision);
    TurretHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GunBarrel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GunBarrel"));
    GunBarrel->SetupAttachment(TurretHead);
    GunBarrel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Indicator = CreateDefaultSubobject<UPointLightComponent>(TEXT("ActiveIndicator"));
    Indicator->SetupAttachment(TurretHead);
    Indicator->SetAttenuationRadius(550.f);
    Indicator->SetIntensity(700.f);
    Indicator->SetCastShadows(false);
}
void ADZDefense::BeginPlay()
{
    Super::BeginPlay();
    UStaticMesh* Cube = DeadZoneVisuals::Shape(TEXT("Cube"));
    UStaticMesh* Cylinder = DeadZoneVisuals::Shape(TEXT("Cylinder"));
    UMaterialInterface* Steel = DeadZoneVisuals::ColorMaterial(this,FLinearColor(.12f,.17f,.18f));
    UMaterialInterface* Armor = DeadZoneVisuals::ColorMaterial(this,FLinearColor(.20f,.27f,.22f));
    UMaterialInterface* Core = DeadZoneVisuals::ColorMaterial(this,FLinearColor(.03f,.70f,.55f));
    Pedestal->SetMaterial(0,Armor);
    TurretHead->SetMaterial(0,Steel);
    GunBarrel->SetMaterial(0,Steel);
    Indicator->SetLightColor(FLinearColor(.1f,1.f,.6f));
    if (DefenseType==EDZDefenseType::AutoTurret)
    {
        MaxHealth=420.f;
        BaseCollision->SetBoxExtent(FVector(90,90,100));
        Pedestal->SetStaticMesh(Cylinder);
        Pedestal->SetRelativeLocation(FVector(0,0,-24));
        Pedestal->SetRelativeScale3D(FVector(1.f,1.f,1.18f));
        TurretHead->SetStaticMesh(Cube);
        TurretHead->SetRelativeLocation(FVector(0,0,74));
        TurretHead->SetRelativeScale3D(FVector(1.30f,.86f,.50f));
        GunBarrel->SetStaticMesh(Cylinder);
        GunBarrel->SetRelativeLocation(FVector(100,0,2));
        GunBarrel->SetRelativeRotation(FRotator(0,90,0));
        GunBarrel->SetRelativeScale3D(FVector(.16f,.16f,1.40f));
        Indicator->SetRelativeLocation(FVector(0,0,62));
        TurretHead->SetMaterial(1,Core);
    }
    else
    {
        MaxHealth=1300.f;
        DetectionRadius=0.f;
        BaseCollision->SetBoxExtent(FVector(220,46,145));
        Pedestal->SetStaticMesh(Cube);
        Pedestal->SetRelativeScale3D(FVector(4.4f,.76f,2.5f));
        Pedestal->SetRelativeLocation(FVector(0,0,0));
        TurretHead->SetStaticMesh(Cube);
        TurretHead->SetRelativeLocation(FVector(0,0,145));
        TurretHead->SetRelativeScale3D(FVector(4.6f,.92f,.34f));
        GunBarrel->SetVisibility(false);
        Indicator->SetIntensity(80.f);
    }
    if (DefenseType==EDZDefenseType::AutoTurret)
    {
        UStaticMesh* BaseMesh=DeadZoneVisuals::VehicleMesh(TEXT("Turret_Base"));
        UStaticMesh* HeadMesh=DeadZoneVisuals::VehicleMesh(TEXT("Turret_Head"));
        if(BaseMesh && HeadMesh)
        {
            Pedestal->SetStaticMesh(BaseMesh);
            Pedestal->SetRelativeLocation(FVector::ZeroVector);
            Pedestal->SetRelativeScale3D(FVector::OneVector);
            Pedestal->SetMaterial(0,nullptr);
            TurretHead->SetStaticMesh(HeadMesh);
            TurretHead->SetRelativeScale3D(FVector::OneVector);
            TurretHead->SetMaterial(0,nullptr);
            GunBarrel->SetVisibility(false);
        }
    }
    else if(UStaticMesh* BarrierMesh=DeadZoneVisuals::VehicleMesh(TEXT("Barricade_Body")))
    {
        Pedestal->SetStaticMesh(BarrierMesh);
        Pedestal->SetRelativeLocation(FVector::ZeroVector);
        Pedestal->SetRelativeScale3D(FVector::OneVector);
        Pedestal->SetMaterial(0,nullptr);
        TurretHead->SetVisibility(false);
    }
    Health=MaxHealth;
}
void ADZDefense::Tick(float Dt)
{
    Super::Tick(Dt);
    if (DefenseType != EDZDefenseType::AutoTurret || Health<=0.f) return;
    FireClock-=Dt;
    if (FireClock<=0.f)
    {
        FireClock=FireInterval;
        AcquireAndFire();
    }
}
void ADZDefense::AcquireAndFire()
{
    TArray<AActor*> Enemies;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
    AHorrorEnemy* Closest=nullptr;
    const FVector Muzzle=TurretHead->GetComponentLocation()+GetActorForwardVector()*115.f;
    float BestDistSq=DetectionRadius*DetectionRadius;
    for (AActor* Candidate:Enemies)
    {
        AHorrorEnemy* Enemy=Cast<AHorrorEnemy>(Candidate);
        if (!Enemy || Enemy->IsDead()) continue;
        const float DistSq=FVector::DistSquared(GetActorLocation(),Enemy->GetActorLocation());
        if (DistSq>=BestDistSq) continue;
        FHitResult Hit;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(DeadZoneTurretSight),false,this);
        const FVector Aim=Enemy->GetActorLocation()+FVector(0,0,55);
        const bool bHit=GetWorld()->LineTraceSingleByChannel(Hit,Muzzle,Aim,ECC_Visibility,Params);
        if (!bHit || Hit.GetActor()==Enemy)
        {
            Closest=Enemy;
            BestDistSq=DistSq;
        }
    }
    if (!Closest) { Indicator->SetIntensity(200.f); return; }
    Indicator->SetIntensity(2000.f);
    const FVector Aim=Closest->GetActorLocation()+FVector(0,0,55);
    TurretHead->SetWorldRotation((Aim-TurretHead->GetComponentLocation()).Rotation());
    UGameplayStatics::ApplyDamage(Closest,58.f,nullptr,this,nullptr);
}
float ADZDefense::TakeDamage(float Damage,const FDamageEvent& E,AController* EventInstigator,AActor* Causer)
{
    if (Health<=0 || Damage<=0) return 0;
    const float Applied=FMath::Min(Damage,Health);
    Health-=Applied;
    Indicator->SetLightColor(Health<MaxHealth*.3f?FLinearColor(1,.06f,.01f):FLinearColor(.1f,1.f,.6f));
    if (Health<=0.f)
    {
        if (AHorrorPulse* Pulse=GetWorld()->SpawnActor<AHorrorPulse>(GetActorLocation(),FRotator::ZeroRotator))
            Pulse->SetBlastColor(FLinearColor(1,.12f,.03f));
        Destroy();
    }
    return Applied;
}
