#include "HorrorEnemy.h"
#include "DeadZoneVisuals.h"
#include "DZDefense.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AHorrorEnemy::AHorrorEnemy()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.05f;
    AIControllerClass = AAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 380, 0);
    GetCapsuleComponent()->SetCapsuleSize(38, 88);
    GetMesh()->SetVisibility(false);
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InfectedBody"));
    Body->SetupAttachment(GetCapsuleComponent());
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InfectedHead"));
    Head->SetupAttachment(GetCapsuleComponent());
    Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InfectionGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("DiseaseEyeGlow"));
    InfectionGlow->SetupAttachment(Head);
    InfectionGlow->SetRelativeLocation(FVector(15,0,4));
    InfectionGlow->SetIntensity(85.f);
    InfectionGlow->SetAttenuationRadius(145.f);
    InfectionGlow->SetLightColor(FLinearColor(1.f,.015f,.006f));
    InfectionGlow->SetCastShadows(false);
    InfectionGlow->SetVisibility(false);
    for (int32 I = 0; I < 6; ++I)
    {
        UStaticMeshComponent* Limb = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("BodyPart%d"), I));
        Limb->SetupAttachment(GetCapsuleComponent());
        Limb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Limbs.Add(Limb);
    }
}

void AHorrorEnemy::BeginPlay()
{
    Super::BeginPlay();
    ConfigureSpecies();
    // D8: the original C++ could show an imported rig in T-pose (no animation).
    // Only activate a new rig when matching Idle/Walk/Attack/Death clips exist.
    // D8 licensed character meshes are downloaded separately; see Tools/D8*.py.
    FString AssetKey;
    if (Species == EEnemySpecies::Mutant)
    {
        AssetKey = TEXT("Brute");
    }
    else if (Species == EEnemySpecies::ZombieHuman)
    {
        static const TCHAR* Variants[] = {
            TEXT("Walker"), TEXT("Woman"), TEXT("Runner"), TEXT("Nurse"), TEXT("Soldier")
        };
        AssetKey = Variants[FMath::RandRange(0, 4)];
    }
    if (!AssetKey.IsEmpty())
    {
        const FString RootPath = TEXT("/Game/Production/D8Characters/");
        const auto MeshPath = RootPath + TEXT("SK_D8_") + AssetKey;
        USkeletalMesh* CandidateRig = LoadObject<USkeletalMesh>(nullptr,
            *(MeshPath + TEXT(".") + TEXT("SK_D8_") + AssetKey));
        const auto LoadClip = [&RootPath,&AssetKey](const TCHAR* Label)->UAnimSequence*
        {
            const FString Name = TEXT("A_D8_") + AssetKey + TEXT("_") + Label;
            return LoadObject<UAnimSequence>(nullptr, *(RootPath + Name + TEXT(".") + Name));
        };
        UAnimSequence* Idle = LoadClip(TEXT("Idle"));
        UAnimSequence* Walk = LoadClip(TEXT("Walk"));
        UAnimSequence* Attack = LoadClip(TEXT("Attack"));
        UAnimSequence* Death = LoadClip(TEXT("Death"));
        if (CandidateRig && CandidateRig->GetSkeleton() && Idle && Walk && Attack && Death &&
            Idle->GetSkeleton() == CandidateRig->GetSkeleton() &&
            Walk->GetSkeleton() == CandidateRig->GetSkeleton() &&
            Attack->GetSkeleton() == CandidateRig->GetSkeleton() &&
            Death->GetSkeleton() == CandidateRig->GetSkeleton())
        {
            GetMesh()->SetSkeletalMeshAsset(CandidateRig);
            GetMesh()->SetRelativeLocation(FVector(0.f,0.f,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
            GetMesh()->SetRelativeRotation(FRotator(0.f,-90.f,0.f));
            GetMesh()->SetRelativeScale3D(FVector::OneVector);
            GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            GetMesh()->PlayAnimation(Idle, true);
            GetMesh()->SetVisibility(true);
            Body->SetVisibility(false); Head->SetVisibility(false);
            for (UStaticMeshComponent* Limb : Limbs) Limb->SetVisibility(false);
            bUsingRiggedArt = true; bD8AnimatedRig = true;
            D8Idle=Idle; D8Walk=Walk; D8Attack=Attack; D8Death=Death;
            UAnimSequence* Run = LoadClip(TEXT("Run"));
            UAnimSequence* Hit = LoadClip(TEXT("Hit"));
            D8Run = Run && Run->GetSkeleton()==CandidateRig->GetSkeleton() ? Run : Walk;
            D8Hit = Hit && Hit->GetSkeleton()==CandidateRig->GetSkeleton() ? Hit : nullptr;
            D8Current=Idle;
            UE_LOG(LogTemp,Display,TEXT("D8 RIGGED ENEMY: %s, 4 essential animations validated"),*AssetKey);
        }
    }
    // Blueprint override is supported only when it has an animation class.
    // Without animations we intentionally retain the articulated fallback.
    if (!bD8AnimatedRig && !OptionalRiggedEnemy.IsNull() && OptionalEnemyAnimClass)
    {
        if (USkeletalMesh* ManualRig=OptionalRiggedEnemy.LoadSynchronous())
        {
            GetMesh()->SetSkeletalMeshAsset(ManualRig);
            GetMesh()->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
            GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
            GetMesh()->SetAnimInstanceClass(OptionalEnemyAnimClass);
            GetMesh()->SetVisibility(true);
            Body->SetVisibility(false); Head->SetVisibility(false);
            for (UStaticMeshComponent* Limb : Limbs) Limb->SetVisibility(false);
            bUsingRiggedArt=true;
        }
    }
    Health = MaxHealth;
}

void AHorrorEnemy::PlayD8RigAnimation(UAnimSequence* Clip, bool bLoop)
{
    if (!bD8AnimatedRig || !Clip || !GetMesh()) return;
    if (Clip != D8Current)
    {
        GetMesh()->PlayAnimation(Clip, bLoop);
        D8Current=Clip;
    }
}
void AHorrorEnemy::UpdateD8RigAnimation(float DeltaTime)
{
    if (!bD8AnimatedRig || bDead) return;
    D8ActionSeconds=FMath::Max(0.f,D8ActionSeconds-DeltaTime);
    if (D8ActionSeconds>0.f) return;
    const float Speed=GetVelocity().Size2D();
    UAnimSequence* Clip=Speed>310.f ? D8Run.Get() : (Speed>28.f ? D8Walk.Get() : D8Idle.Get());
    PlayD8RigAnimation(Clip,true);
    if (GetMesh()) GetMesh()->SetPlayRate(Speed>310.f ? FMath::Clamp(Speed/385.f,.85f,1.65f) : 1.f);
}

void AHorrorEnemy::ConfigureSpecies()
{
    if (ConfigureDetailedArt()) return;
    UStaticMesh* Cube = DeadZoneVisuals::Shape(TEXT("Cube"));
    UStaticMesh* Sphere = DeadZoneVisuals::Shape(TEXT("Sphere"));
    UStaticMesh* Cone = DeadZoneVisuals::Shape(TEXT("Cone"));
    UMaterialInstanceDynamic* Skin = DeadZoneVisuals::ColorMaterial(this, FLinearColor(0.24f,0.33f,0.19f));
    UMaterialInstanceDynamic* Bone = DeadZoneVisuals::ColorMaterial(this, FLinearColor(0.57f,0.48f,0.36f));
    UMaterialInstanceDynamic* Eye = DeadZoneVisuals::ColorMaterial(this, FLinearColor(1.0f,0.07f,0.025f));
    UMaterialInterface* Infection = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Infection.M_Infection"));
    if (Infection) Skin = UMaterialInstanceDynamic::Create(Infection,this);
    for (UStaticMeshComponent* L : Limbs) { L->SetStaticMesh(Cube); L->SetMaterial(0, Skin); }
    Body->SetStaticMesh(Cube); Body->SetMaterial(0, Skin);
    Head->SetStaticMesh(Sphere); Head->SetMaterial(0, Bone);
    float Speed = 250.f;
    switch (Species)
    {
        case EEnemySpecies::ZombieHuman:
            MaxHealth = 110.f; AttackDamage = 12.f; Speed = 255.f;
            Body->SetRelativeLocation(FVector(0,0,0)); Body->SetRelativeScale3D(FVector(.45f,.30f,.85f));
            Head->SetRelativeLocation(FVector(0,0,66)); Head->SetRelativeScale3D(FVector(.34f));
            for (int32 I=0; I<4; ++I) { Limbs[I]->SetRelativeScale3D(FVector(.18f,.18f,.60f)); Limbs[I]->SetRelativeLocation(FVector(I<2?0:5,(I%2?1:-1)*32.f,I<2?-57.f:2.f)); }
            Limbs[4]->SetVisibility(false); Limbs[5]->SetVisibility(false);
            break;
        case EEnemySpecies::ZombieDog:
            MaxHealth = 65.f; AttackDamage = 9.f; AttackRange=160.f; AttackCooldown=0.8f; Speed=435.f;
            GetCapsuleComponent()->SetCapsuleSize(36.f,58.f);
            Body->SetRelativeScale3D(FVector(.95f,.38f,.38f));
            Head->SetRelativeLocation(FVector(61,0,13)); Head->SetRelativeScale3D(FVector(.35f));
            for (int32 I=0; I<4; ++I) { Limbs[I]->SetRelativeScale3D(FVector(.13f,.13f,.44f)); Limbs[I]->SetRelativeLocation(FVector(I<2? -30.f:30.f, (I%2?1:-1)*25.f,-35.f)); }
            Limbs[4]->SetRelativeLocation(FVector(85,0,6)); Limbs[4]->SetRelativeScale3D(FVector(.30f,.2f,.18f));
            Limbs[5]->SetVisibility(false);
            break;
        case EEnemySpecies::ZombieCrow:
            MaxHealth = 30.f; AttackDamage=6.f; AttackRange=270.f; AttackCooldown=0.7f; Speed=485.f;
            GetCharacterMovement()->SetMovementMode(MOVE_Flying);
            GetCapsuleComponent()->SetCapsuleSize(30.f,48.f);
            Body->SetRelativeScale3D(FVector(.43f,.27f,.28f));
            Head->SetRelativeLocation(FVector(25,0,17)); Head->SetRelativeScale3D(FVector(.24f));
            for (int32 I=0; I<2; ++I) { Limbs[I]->SetRelativeScale3D(FVector(.65f,.17f,.08f)); Limbs[I]->SetRelativeLocation(FVector(0,(I?1:-1)*38.f,10)); }
            Limbs[2]->SetStaticMesh(Cone); Limbs[2]->SetRelativeRotation(FRotator(0,90,0)); Limbs[2]->SetRelativeLocation(FVector(52,0,15)); Limbs[2]->SetRelativeScale3D(FVector(.17f,.17f,.40f));
            for (int32 I=3; I<6; ++I) Limbs[I]->SetVisibility(false);
            break;
        case EEnemySpecies::ZombieDeer:
            MaxHealth=145.f; AttackDamage=20.f; AttackRange=180.f; Speed=375.f;
            GetCapsuleComponent()->SetCapsuleSize(46,88);
            Body->SetRelativeScale3D(FVector(1.1f,.44f,.50f));
            Head->SetRelativeLocation(FVector(70,0,62)); Head->SetRelativeScale3D(FVector(.35f));
            for (int32 I=0; I<4; ++I) { Limbs[I]->SetRelativeScale3D(FVector(.14f,.14f,.95f)); Limbs[I]->SetRelativeLocation(FVector(I<2?-35.f:35.f, (I%2?1:-1)*30.f,-46.f)); }
            for (int32 I=4; I<6; ++I) { Limbs[I]->SetStaticMesh(Cone); Limbs[I]->SetMaterial(0,Bone); Limbs[I]->SetRelativeLocation(FVector(72,(I==4?-18.f:18.f),104)); Limbs[I]->SetRelativeScale3D(FVector(.18f,.18f,.62f)); }
            break;
        case EEnemySpecies::Mutant:
            MaxHealth=480.f; AttackDamage=34.f; AttackCooldown=2.f; AttackRange=220.f; Speed=205.f;
            GetCapsuleComponent()->SetCapsuleSize(65,122);
            Body->SetRelativeScale3D(FVector(.85f,.80f,1.28f));
            Head->SetRelativeLocation(FVector(16,0,100)); Head->SetRelativeScale3D(FVector(.52f));
            for (int32 I=0; I<4; ++I) { Limbs[I]->SetRelativeScale3D(FVector(.34f,.31f,.80f)); Limbs[I]->SetRelativeLocation(FVector(I<2?0.f:5.f,(I%2?1:-1)*65.f,I<2?-77.f:0.f)); }
            Limbs[4]->SetStaticMesh(Cone); Limbs[4]->SetRelativeLocation(FVector(0,0,150)); Limbs[4]->SetRelativeScale3D(FVector(.6f,.6f,1.f));
            Limbs[5]->SetVisibility(false);
            break;
    }
    GetCharacterMovement()->MaxWalkSpeed = Speed;
    GetCharacterMovement()->bRunPhysicsWithNoController = true;
    // Red infection marks at the head/torso can be replaced by Nanite meshes in Blueprint children.
    if (Species == EEnemySpecies::Mutant) Head->SetMaterial(0, Eye);
}


bool AHorrorEnemy::ConfigureDetailedArt()
{
    const TCHAR* Type=TEXT("ZombieHuman");
    if (Species==EEnemySpecies::ZombieDog) Type=TEXT("ZombieDog");
    else if (Species==EEnemySpecies::ZombieDeer) Type=TEXT("ZombieDeer");
    else if (Species==EEnemySpecies::ZombieCrow) Type=TEXT("ZombieCrow");
    else if (Species==EEnemySpecies::Mutant) Type=TEXT("Mutant");
    UStaticMesh* TorsoMesh=DeadZoneVisuals::CharacterMesh(Type,TEXT("Torso"));
    UStaticMesh* HeadMesh=DeadZoneVisuals::CharacterMesh(Type,TEXT("Head"));
    if (!TorsoMesh || !HeadMesh) return false;
    bHasDetailedArt=true;
    Body->SetStaticMesh(TorsoMesh);
    Head->SetStaticMesh(HeadMesh);
    Body->SetRelativeScale3D(FVector::OneVector);
    Head->SetRelativeScale3D(FVector::OneVector);
    Body->SetRelativeRotation(FRotator::ZeroRotator);
    Head->SetRelativeRotation(FRotator::ZeroRotator);
    for (UStaticMeshComponent* L:Limbs)
    {
        L->SetVisibility(false);
        L->SetRelativeScale3D(FVector::OneVector);
        L->SetRelativeRotation(FRotator::ZeroRotator);
    }
    auto SetupPart=[&](int32 Index,const TCHAR* Part,const FVector& Location)
    {
        if (!Limbs.IsValidIndex(Index)) return;
        UStaticMesh* M=DeadZoneVisuals::CharacterMesh(Type,Part);
        if (M)
        {
            Limbs[Index]->SetStaticMesh(M);
            Limbs[Index]->SetRelativeLocation(Location);
            Limbs[Index]->SetVisibility(true);
        }
    };
    Body->SetRelativeLocation(FVector(0,0,4));
    Head->SetRelativeLocation(FVector(0,0,73));
    if (Species==EEnemySpecies::ZombieHuman)
    {
        MaxHealth=110.f; AttackDamage=12.f; AttackRange=160.f;
        GetCapsuleComponent()->SetCapsuleSize(39,90);
        GetCharacterMovement()->MaxWalkSpeed=270.f;
        SetupPart(0,TEXT("ArmL"),FVector(0,-33,31));
        SetupPart(1,TEXT("ArmR"),FVector(0,33,31));
        SetupPart(2,TEXT("LegL"),FVector(0,-15,-10));
        SetupPart(3,TEXT("LegR"),FVector(0,15,-10));
    }
    else if (Species==EEnemySpecies::ZombieDog)
    {
        MaxHealth=65.f; AttackDamage=12.f; AttackCooldown=.83f; AttackRange=165.f;
        GetCapsuleComponent()->SetCapsuleSize(40,58);
        Body->SetRelativeLocation(FVector(0,0,0));
        Head->SetRelativeLocation(FVector(56,0,12));
        GetCharacterMovement()->MaxWalkSpeed=440.f;
        SetupPart(0,TEXT("LegFL"),FVector(32,-17,-4));
        SetupPart(1,TEXT("LegFR"),FVector(32,17,-4));
        SetupPart(2,TEXT("LegBL"),FVector(-32,-17,-4));
        SetupPart(3,TEXT("LegBR"),FVector(-32,17,-4));
        SetupPart(4,TEXT("Tail"),FVector(-44,0,0));
    }
    else if (Species==EEnemySpecies::ZombieDeer)
    {
        MaxHealth=160.f; AttackDamage=22.f; AttackRange=190.f;
        GetCapsuleComponent()->SetCapsuleSize(48,105);
        Body->SetRelativeLocation(FVector(0,0,18));
        Head->SetRelativeLocation(FVector(72,0,55));
        GetCharacterMovement()->MaxWalkSpeed=385.f;
        SetupPart(0,TEXT("LegFL"),FVector(42,-19,0));
        SetupPart(1,TEXT("LegFR"),FVector(42,19,0));
        SetupPart(2,TEXT("LegBL"),FVector(-41,-19,0));
        SetupPart(3,TEXT("LegBR"),FVector(-41,19,0));
        SetupPart(4,TEXT("Tail"),FVector(-61,0,12));
    }
    else if (Species==EEnemySpecies::ZombieCrow)
    {
        MaxHealth=35.f; AttackDamage=7.f; AttackRange=285.f; AttackCooldown=.7f;
        GetCapsuleComponent()->SetCapsuleSize(30,49);
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);
        GetCharacterMovement()->MaxFlySpeed=500.f;
        Body->SetRelativeLocation(FVector(0,0,10));
        Head->SetRelativeLocation(FVector(32,0,20));
        SetupPart(0,TEXT("WingL"),FVector(0,-15,17));
        SetupPart(1,TEXT("WingR"),FVector(0,15,17));
        SetupPart(2,TEXT("LegL"),FVector(-6,-9,-4));
        SetupPart(3,TEXT("LegR"),FVector(-6,9,-4));
    }
    else if (Species==EEnemySpecies::Mutant)
    {
        MaxHealth=480.f; AttackDamage=37.f; AttackRange=235.f; AttackCooldown=1.9f;
        GetCapsuleComponent()->SetCapsuleSize(67,128);
        Body->SetRelativeLocation(FVector(0,0,15));
        Head->SetRelativeLocation(FVector(18,0,119));
        GetCharacterMovement()->MaxWalkSpeed=195.f;
        SetupPart(0,TEXT("ArmL"),FVector(3,-56,65));
        SetupPart(1,TEXT("ArmR"),FVector(3,56,65));
        SetupPart(2,TEXT("LegL"),FVector(0,-30,-14));
        SetupPart(3,TEXT("LegR"),FVector(0,30,-14));
    }
    GetCharacterMovement()->bRunPhysicsWithNoController=true;
    return true;
}
void AHorrorEnemy::AnimateDetailedArt(float Dt)
{
    if (!bHasDetailedArt || bUsingRiggedArt) return;
    ModelTime += Dt;
    HurtVisual=FMath::Max(0.f,HurtVisual-Dt*3.f);
    const float Speed=GetVelocity().Size2D();
    const float Move=FMath::Clamp(Speed/260.f,0.f,1.5f);
    const float Freq=(Species==EEnemySpecies::ZombieDog || Species==EEnemySpecies::ZombieDeer)?8.5f:4.7f;
    const float Gait=FMath::Sin(ModelTime*Freq)*Move;
    if (bDead)
    {
        DeathPose=FMath::Min(1.f,DeathPose+Dt*1.8f);
        Body->SetRelativeRotation(FRotator(0,0,DeathPose*73.f));
        Head->SetRelativeRotation(FRotator(0,0,DeathPose*60.f));
        for (int32 I=0;I<4;++I) Limbs[I]->SetRelativeRotation(FRotator(DeathPose*(I%2?40.f:-40.f),0,0));
        return;
    }
    const float Breath=FMath::Sin(ModelTime*2.4f);
    Body->SetRelativeRotation(FRotator(0,0,Breath*.95f+HurtVisual*9.f));
    Head->SetRelativeRotation(FRotator(FMath::Sin(ModelTime*1.13f)*3.f,0,Breath*1.3f));
    if (Species==EEnemySpecies::ZombieCrow)
    {
        const float Flap=FMath::Sin(ModelTime*14.f)*48.f;
        Limbs[0]->SetRelativeRotation(FRotator(0,0,-Flap));
        Limbs[1]->SetRelativeRotation(FRotator(0,0,Flap));
    }
    else if (Species==EEnemySpecies::ZombieDog || Species==EEnemySpecies::ZombieDeer)
    {
        for (int I=0;I<4;++I) Limbs[I]->SetRelativeRotation(FRotator(Gait*((I==0 || I==3)?-24.f:24.f),0,0));
        Limbs[4]->SetRelativeRotation(FRotator(0,FMath::Sin(ModelTime*4.f)*9.f,0));
    }
    else
    {
        Limbs[0]->SetRelativeRotation(FRotator(-Gait*13.f+18.f+HurtVisual*13.f,0,-7.f));
        Limbs[1]->SetRelativeRotation(FRotator(Gait*13.f+21.f+HurtVisual*13.f,0,7.f));
        Limbs[2]->SetRelativeRotation(FRotator(Gait*29.f,0,0));
        Limbs[3]->SetRelativeRotation(FRotator(-Gait*29.f,0,0));
    }
}

void AHorrorEnemy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    AnimateDetailedArt(DeltaTime);
    UpdateD8RigAnimation(DeltaTime);
    if (bDead) return;
    TimeSnareSeconds=FMath::Max(0.f,TimeSnareSeconds-DeltaTime);
    IllusionSeconds=FMath::Max(0.f,IllusionSeconds-DeltaTime);
    if (TimeSnareSeconds>0.f) { GetCharacterMovement()->StopMovementImmediately(); return; }
    APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!Player) return;
    if (InfectionGlow)
        InfectionGlow->SetVisibility(FVector::DistSquared(GetActorLocation(),Player->GetActorLocation())<2800.f*2800.f);
    AActor* Target=Player;
    DefenseScanTimer-=DeltaTime;
    if (DefenseScanTimer<=0.f)
    {
        DefenseScanTimer=.8f+FMath::FRandRange(0.f,.3f);
        NearbyDefense.Reset();
        float BestDefenseDist=380.f;
        if (FVector::DistSquared(GetActorLocation(),Player->GetActorLocation())<6500.f*6500.f)
        {
            TArray<AActor*> Defenses;
            UGameplayStatics::GetAllActorsOfClass(this,ADZDefense::StaticClass(),Defenses);
            for(AActor* Candidate:Defenses)
            {
                ADZDefense* Fort=Cast<ADZDefense>(Candidate);
                if(!Fort || !Fort->IsOperational()) continue;
                const float D=FVector::Dist(GetActorLocation(),Fort->GetActorLocation());
                if(D<BestDefenseDist) {NearbyDefense=Fort;BestDefenseDist=D;}
            }
        }
    }
    if (NearbyDefense.IsValid() && FVector::DistSquared(GetActorLocation(),NearbyDefense->GetActorLocation())<400.f*400.f)
        Target=NearbyDefense.Get();
    const FVector TargetLocation=IllusionSeconds>0.f ? IllusionPoint : Target->GetActorLocation();
    const FVector ToTarget = TargetLocation - GetActorLocation();
    const float Dist = ToTarget.Size();
    AttackTimer -= DeltaTime;
    if (Dist > DetectionRange || Dist < 65.f) return;
    if (Dist > AttackRange * .7f)
    {
        FVector Dir = FVector(ToTarget.X, ToTarget.Y, 0).GetSafeNormal();
        AddMovementInput(Dir, 1.f);
    }
    if (IllusionSeconds<=0.f && AttackTimer <= 0.f && Dist <= AttackRange)
    {
        UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, nullptr);
        if (bD8AnimatedRig && D8Attack)
        {
            D8ActionSeconds=FMath::Min(AttackCooldown*.75f,.95f);
            PlayD8RigAnimation(D8Attack,false);
            GetMesh()->SetPlayRate(1.f);
        }
        AttackTimer = AttackCooldown;
    }
}

float AHorrorEnemy::TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer)
{
    if (bDead || Damage <= 0.f) return 0.f;
    const float Applied = Super::TakeDamage(Damage, Event, EventInstigator, Causer);
    Health -= Applied;
    HurtVisual=1.f;
    if (Health <= 0.f) Die();
    else if (bD8AnimatedRig && D8Hit)
    {
        D8ActionSeconds=.32f;
        PlayD8RigAnimation(D8Hit,false);
    }
    return Applied;
}

void AHorrorEnemy::Die()
{
    bDead = true;
    OnEnemyDied.Broadcast(this);
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (bD8AnimatedRig && D8Death)
    {
        PlayD8RigAnimation(D8Death,false);
        GetMesh()->SetPlayRate(1.f);
    }
    // No ragdoll on static procedural meshes; play a collapse pose instead.
    // A skeletal replacement can use physics/ragdolls in its own animation Blueprint.
    SetLifeSpan(12.f);
}

void AHorrorEnemy::ApplyTimeSnare(float Seconds)
{
    if (!bDead) TimeSnareSeconds=FMath::Max(TimeSnareSeconds,FMath::Clamp(Seconds,0.f,12.f));
}
void AHorrorEnemy::ApplyIllusion(FVector TargetPoint,float Seconds)
{
    if (!bDead) {IllusionPoint=TargetPoint; IllusionSeconds=FMath::Clamp(Seconds,0.f,16.f);}
}
