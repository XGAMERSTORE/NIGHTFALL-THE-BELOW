#include "DZStoryNPC.h"
#include "DZWeatherDirector.h"
#include "HorrorWorldDirector.h"
#include "HorrorEnemy.h"
#include "DeadZoneVisuals.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/SkeletalMesh.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "CollisionShape.h"

ADZStoryNPC::ADZStoryNPC()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.15f;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("NPC_Root"));
    RootComponent=SceneRoot;
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NPC_Body"));
    Body->SetupAttachment(SceneRoot);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeLocation(FVector(0,0,80));
    Head=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NPC_Head"));
    Head->SetupAttachment(SceneRoot);
    Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Head->SetRelativeLocation(FVector(0,0,172));
    // Jointed fallback skeleton: articulated meshes walk even without imported FBX animations.
    ArmPivotL=CreateDefaultSubobject<USceneComponent>(TEXT("Shoulder_Left"));
    ArmPivotR=CreateDefaultSubobject<USceneComponent>(TEXT("Shoulder_Right"));
    LegPivotL=CreateDefaultSubobject<USceneComponent>(TEXT("Hip_Left"));
    LegPivotR=CreateDefaultSubobject<USceneComponent>(TEXT("Hip_Right"));
    ArmPivotL->SetupAttachment(SceneRoot);
    ArmPivotR->SetupAttachment(SceneRoot);
    LegPivotL->SetupAttachment(SceneRoot);
    LegPivotR->SetupAttachment(SceneRoot);
    ArmPivotL->SetRelativeLocation(FVector(0,-31,133));
    ArmPivotR->SetRelativeLocation(FVector(0,31,133));
    LegPivotL->SetRelativeLocation(FVector(0,-15,98));
    LegPivotR->SetRelativeLocation(FVector(0,15,98));
    ArmL=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NPC_Arm_Left"));
    ArmR=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NPC_Arm_Right"));
    LegL=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NPC_Leg_Left"));
    LegR=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NPC_Leg_Right"));
    ArmL->SetupAttachment(ArmPivotL);
    ArmR->SetupAttachment(ArmPivotR);
    LegL->SetupAttachment(LegPivotL);
    LegR->SetupAttachment(LegPivotR);
    for(UStaticMeshComponent* Part : {ArmL.Get(),ArmR.Get(),LegL.Get(),LegR.Get()})
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RiggedBody=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("NPC_RiggedCharacter"));
    RiggedBody->SetupAttachment(SceneRoot);
    RiggedBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RiggedBody->SetVisibility(false);
    RiggedBody->SetCastShadow(true);
    Nameplate=CreateDefaultSubobject<UTextRenderComponent>(TEXT("NPC_Name"));
    Nameplate->SetupAttachment(SceneRoot);
    Nameplate->SetRelativeLocation(FVector(0,0,238));
    Nameplate->SetWorldSize(37.f);
    Nameplate->SetHorizontalAlignment(EHTA_Center);
    Nameplate->SetCastShadow(false);
    MagicGlow=CreateDefaultSubobject<UPointLightComponent>(TEXT("WitchGlow"));
    MagicGlow->SetupAttachment(SceneRoot);
    MagicGlow->SetRelativeLocation(FVector(0,0,130));
    MagicGlow->SetAttenuationRadius(490.f);
    MagicGlow->SetIntensity(600.f);
    MagicGlow->SetLightColor(FLinearColor(.29f,.08f,.7f));
    MagicGlow->SetCastShadows(false);
}

void ADZStoryNPC::BeginPlay()
{
    Super::BeginPlay();
    Terrain=Cast<AHorrorWorldDirector>(UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass()));
    Weather=Cast<ADZWeatherDirector>(UGameplayStatics::GetActorOfClass(this,ADZWeatherDirector::StaticClass()));
    RoutineRandom.Initialize(GetTypeHash(CharacterName)^0x26FA311);
    Home=GetActorLocation();
    Target=Home;
    Shelter=PickShelter();
    DecisionClock=RoutineRandom.FRandRange(1.0f,4.f);
    DangerScanClock=RoutineRandom.FRandRange(.4f,2.6f);
    SocialSearchClock=RoutineRandom.FRandRange(2.0f,6.0f);
    WorkAnchor=GroundPoint(Home);
    SocialGesturePhase=RoutineRandom.FRandRange(0.f,6.28f);

    ConfigureCharacterVisuals();
    BodyBase=Body->GetRelativeLocation();
    Nameplate->SetText(FText::FromString(CharacterName+TEXT(" [F6]")));
    Nameplate->SetTextRenderColor(bWitch?FColor(190,120,255):FColor(215,219,199));
    Nameplate->SetVisibility(false);
    MagicGlow->SetVisibility(false);
}

void ADZStoryNPC::ConfigureCharacterVisuals()
{
    // D7: genuine CC0 rigged human meshes from the project's offline-verified
    // character pipeline. Only enable the visible mesh if BOTH a skeletal mesh
    // and valid animations have been imported for the SAME skeleton. Never
    // display an unanimated T-pose merely because a mesh asset exists.
    if (bAllowRiggedResident && bPreferD7Characters)
    {
        FString D7Model = TEXT("CasualWalker");
        if (Occupation == EDZCitizenRole::Guard) D7Model = TEXT("RoadWorker");
        else if (bWitch || Occupation == EDZCitizenRole::Medic) D7Model = TEXT("Hiker");
        else if ((GetTypeHash(CharacterName) % 4u) == 0u) D7Model = TEXT("DogWalker");
        else if ((GetTypeHash(CharacterName) % 3u) == 0u) D7Model = TEXT("Hiker");

        const FString D7MeshName = TEXT("SK_D7_") + D7Model;
        const FString D7IdleName = TEXT("A_D7_") + D7Model + TEXT("_Idle");
        const FString D7WalkName = TEXT("A_D7_") + D7Model + TEXT("_Walk");
        const FString Dir = TEXT("/Game/Production/D7Characters/");
        const auto ObjectPath = [&](const FString& Name) { return Dir + Name + TEXT(".") + Name; };
        USkeletalMesh* D7Mesh = LoadObject<USkeletalMesh>(nullptr, *ObjectPath(D7MeshName));
        UAnimSequence* D7Idle = LoadObject<UAnimSequence>(nullptr, *ObjectPath(D7IdleName));
        UAnimSequence* D7Walk = LoadObject<UAnimSequence>(nullptr, *ObjectPath(D7WalkName));
        if (D7Mesh && D7Mesh->GetSkeleton() && D7Idle && D7Walk &&
            D7Idle->GetSkeleton() == D7Mesh->GetSkeleton() &&
            D7Walk->GetSkeleton() == D7Mesh->GetSkeleton())
        {
            RiggedBody->SetSkeletalMeshAsset(D7Mesh);
            RiggedBody->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            RiggedBody->PlayAnimation(D7Idle,true);
            RiggedBody->SetRelativeLocation(FVector::ZeroVector);
            RiggedBody->SetRelativeRotation(FRotator(0.f,D7ModelYawDegrees,0.f));
            RiggedBody->SetRelativeScale3D(FVector::OneVector);
            RiggedBody->SetVisibility(true);
            bUsingD7Art = true;
            bHasRiggedAnimations = true;
            bUsingBlendSpace = false;
            IdleAnimation = D7Idle;
            WalkAnimation = D7Walk;
            RunAnimation = D7Walk; // CC0 packs currently ship walk but no run.
            CurrentAnimation = D7Idle;
            Body->SetVisibility(false);
            Head->SetVisibility(false);
            ArmL->SetVisibility(false);
            ArmR->SetVisibility(false);
            LegL->SetVisibility(false);
            LegR->SetVisibility(false);
            UE_LOG(LogTemp,Display,TEXT("D7 REAL NPC %s: mesh %s, skeleton + idle/walk validated"),
                *CharacterName,*D7MeshName);
            return;
        }
        UE_LOG(LogTemp,Verbose,TEXT("D7 NPC %s: missing real rig or matching clips (%s), trying D6"),
            *CharacterName,*D7Model);
    }
    // D6: prefer truly skinned meshes; never draw a T-pose if the imported
    // skeleton or animations are missing/incompatible. Optional mesh variants
    // work only if they are compatible with the locomotion clips.
    USkeletalMesh* DefaultRig=LoadObject<USkeletalMesh>(nullptr,
        TEXT("/Game/Production/Characters/SK_TownResident.SK_TownResident"));
    USkeletalMesh* VariantRig=nullptr;
    if(bWitch)
        VariantRig=LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/Production/Characters/SK_TownWitch.SK_TownWitch"));
    else if(Occupation==EDZCitizenRole::Guard)
        VariantRig=LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/Production/Characters/SK_TownGuard.SK_TownGuard"));
    else if(Occupation==EDZCitizenRole::Medic)
        VariantRig=LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/Production/Characters/SK_TownMedic.SK_TownMedic"));

    IdleAnimation=LoadObject<UAnimSequence>(nullptr,
        TEXT("/Game/Production/Characters/A_TownIdle.A_TownIdle"));
    WalkAnimation=LoadObject<UAnimSequence>(nullptr,
        TEXT("/Game/Production/Characters/A_TownWalk.A_TownWalk"));
    RunAnimation=LoadObject<UAnimSequence>(nullptr,
        TEXT("/Game/Production/Characters/A_TownRun.A_TownRun"));
    // BS_TownLocomotion: axis Speed 0..260; samples Idle(0), Walk(115), Run(245).
    // Generated by Tools/D6InstallResidentLocomotionInUnreal.py.
    UBlendSpace1D* Locomotion=LoadObject<UBlendSpace1D>(nullptr,
        TEXT("/Game/Production/Characters/BS_TownLocomotion.BS_TownLocomotion"));
    const bool bValidClips=DefaultRig && DefaultRig->GetSkeleton() &&
        IdleAnimation && WalkAnimation && RunAnimation &&
        IdleAnimation->GetSkeleton()==DefaultRig->GetSkeleton() &&
        WalkAnimation->GetSkeleton()==DefaultRig->GetSkeleton() &&
        RunAnimation->GetSkeleton()==DefaultRig->GetSkeleton();
    if(bAllowRiggedResident && bValidClips)
    {
        USkeletalMesh* Rig=DefaultRig;
        if(VariantRig && VariantRig->GetSkeleton()==DefaultRig->GetSkeleton())
            Rig=VariantRig;
        RiggedBody->SetSkeletalMeshAsset(Rig);
        RiggedBody->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        bUsingBlendSpace=(Locomotion && Locomotion->GetSkeleton()==Rig->GetSkeleton() &&
            Locomotion->GetNumberOfBlendSamples() >= 3);
        if(bUsingBlendSpace)
        {
            RiggedBody->PlayAnimation(Locomotion,true);
            if(UAnimSingleNodeInstance* Single=RiggedBody->GetSingleNodeInstance())
                Single->SetBlendSpacePosition(FVector::ZeroVector);
        }
        else
        {
            RiggedBody->PlayAnimation(IdleAnimation,true);
        }
        RiggedBody->SetRelativeLocation(FVector::ZeroVector);
        RiggedBody->SetRelativeScale3D(FVector::OneVector);
        RiggedBody->SetVisibility(true);
        CurrentAnimation=IdleAnimation;
        bHasRiggedAnimations=true;
        Body->SetVisibility(false);
        Head->SetVisibility(false);
        ArmL->SetVisibility(false);
        ArmR->SetVisibility(false);
        LegL->SetVisibility(false);
        LegR->SetVisibility(false);
        UE_LOG(LogTemp,Display,TEXT("D6 NPC %s: rigged mesh %s / locomotion %s"),
            *CharacterName,*Rig->GetName(),bUsingBlendSpace?TEXT("BLEND SPACE"):TEXT("CLIPS"));
        return;
    }
    UE_LOG(LogTemp,Warning,TEXT("D6 NPC %s: FBX rig or matching clips missing. Using articulated fallback."),*CharacterName);

    struct FSegment {UStaticMeshComponent* Component;const TCHAR* PartName;const TCHAR* Primitive;FVector Offset;FVector Scale;};
    const FSegment Parts[]={
        {Body.Get(),TEXT("Torso"),TEXT("Cylinder"),FVector(0,0,80),FVector(.34f,.27f,1.3f)},
        {Head.Get(),TEXT("Head"),TEXT("Sphere"),FVector(0,0,172),FVector(.23f)},
        {ArmL.Get(),TEXT("ArmL"),TEXT("Cylinder"),FVector(0,0,-38),FVector(.12f,.12f,.61f)},
        {ArmR.Get(),TEXT("ArmR"),TEXT("Cylinder"),FVector(0,0,-38),FVector(.12f,.12f,.61f)},
        {LegL.Get(),TEXT("LegL"),TEXT("Cylinder"),FVector(0,0,-47),FVector(.16f,.14f,.72f)},
        {LegR.Get(),TEXT("LegR"),TEXT("Cylinder"),FVector(0,0,-47),FVector(.16f,.14f,.72f)}
    };
    for(const FSegment& Part:Parts)
    {
        UStaticMesh* Imported=DeadZoneVisuals::CharacterMesh(TEXT("Survivor"),Part.PartName);
        Part.Component->SetStaticMesh(Imported?Imported:DeadZoneVisuals::Shape(Part.Primitive));
        Part.Component->SetRelativeLocation(Part.Offset);
        Part.Component->SetRelativeScale3D(Imported?FVector::OneVector:Part.Scale);
        if(!Imported)
        {
            FLinearColor Tint=FLinearColor(.15f,.17f,.18f);
            if(Part.Component==Head.Get()) Tint=FLinearColor(.47f,.35f,.27f);
            else if(bWitch) Tint=FLinearColor(.085f,.055f,.14f);
            Part.Component->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,Tint));
        }
        else bHasImportedStaticMesh=true;
    }
}

FString ADZStoryNPC::GetActivityName() const
{
    switch(CurrentActivity)
    {
        case EDZCitizenActivity::Walking:return TEXT("Na cestě");
        case EDZCitizenActivity::Sheltering:return TEXT("Hledá úkryt");
        case EDZCitizenActivity::Fleeing:return TEXT("Utíká před nákazou");
        case EDZCitizenActivity::Talking:return TEXT("Rozhovor");
        case EDZCitizenActivity::Socializing:return TEXT("Povídá si se sousedem");
        case EDZCitizenActivity::Working:return TEXT("Pracuje");
        default:return TEXT("Odpočívá");
    }
}

FString ADZStoryNPC::GetNameAndDialogue() const
{
    // Named quest givers keep their authored quest clue even while sheltering or running.
    if(CharacterName==TEXT("Elara") || CharacterName==TEXT("Elias"))
        return CharacterName+TEXT(": ")+Dialogue;
    if(CurrentActivity==EDZCitizenActivity::Fleeing)
        return CharacterName+TEXT(": Utíkej! Nakažení jsou blízko!");
    if(CurrentActivity==EDZCitizenActivity::Sheltering)
        return CharacterName+TEXT(": Bouře se blíží! Schovej se pod přístřešek!");
    if(CurrentActivity==EDZCitizenActivity::Socializing)
        return CharacterName+TEXT(": Lidé se tu dnes konečně zase baví, ale v noci je to nebezpečné.");
    return CharacterName+TEXT(": ")+Dialogue;
}

FVector ADZStoryNPC::GroundPoint(const FVector& Position) const
{
    return FVector(Position.X,Position.Y, Terrain ? Terrain->TerrainHeightAt(Position.X,Position.Y) : Home.Z);
}

FVector ADZStoryNPC::PickShelter() const
{
    // The four actual street shelters are constructed at the same offsets in CreateStoryTowns().
    const FVector2D Center=bGreendale ? FVector2D(-155000.f,290000.f) : FVector2D(305000.f,210000.f);
    const FVector2D Offsets[]={FVector2D(4500.f,4500.f),FVector2D(-4500.f,4500.f),
        FVector2D(4500.f,-4500.f),FVector2D(-4500.f,-4500.f)};
    FVector Result=Home;
    float Best=FLT_MAX;
    for(const FVector2D& Offset:Offsets)
    {
        const FVector V(Center.X+Offset.X,Center.Y+Offset.Y,0.f);
        const float Dist=FVector::DistSquared2D(V,Home);
        if(Dist<Best){Best=Dist;Result=V;}
    }
    return GroundPoint(Result);
}

void ADZStoryNPC::FindThreat()
{
    NearestThreat.Reset();
    TArray<AActor*> Enemies;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
    float Best=DangerRadiusCm*DangerRadiusCm;
    for(AActor* Actor:Enemies)
    {
        AHorrorEnemy* Enemy=Cast<AHorrorEnemy>(Actor);
        if(!IsValid(Enemy) || Enemy->IsDead())continue;
        const float Dist=FVector::DistSquared2D(Enemy->GetActorLocation(),GetActorLocation());
        if(Dist<Best){Best=Dist;NearestThreat=Enemy;}
    }
    if(NearestThreat.IsValid())FleeMemory=3.5f;
}

void ADZStoryNPC::FindSocialPartner()
{
    if (bQuestGiver || !bCanWander || FleeMemory>0.f || SocialClock>0.f) return;
    TArray<AActor*> OtherResidents;
    UGameplayStatics::GetAllActorsOfClass(this, ADZStoryNPC::StaticClass(), OtherResidents);
    ADZStoryNPC* BestResident=nullptr;
    float BestDistanceSq=2400.f*2400.f; // Groups need to be close enough for visible interaction.
    for (AActor* OtherActor : OtherResidents)
    {
        ADZStoryNPC* Other=Cast<ADZStoryNPC>(OtherActor);
        if (!IsValid(Other) || Other==this || Other->bGreendale!=bGreendale ||
            Other->bQuestGiver || Other->FleeMemory>0.f ||
            Other->CurrentActivity==EDZCitizenActivity::Talking ||
            Other->CurrentActivity==EDZCitizenActivity::Fleeing ||
            Other->CurrentActivity==EDZCitizenActivity::Sheltering ||
            Other->SocialClock>0.f) continue;
        const float Dist=FVector::DistSquared2D(GetActorLocation(),Other->GetActorLocation());
        if(Dist<BestDistanceSq)
        {
            BestDistanceSq=Dist;
            BestResident=Other;
        }
    }
    if(BestResident && RoutineRandom.FRand()<.52f)
    {
        SocialPartner=BestResident;
        BestResident->SocialPartner=this;
        const float Duration=RoutineRandom.FRandRange(6.0f,10.0f);
        SocialClock=Duration;
        BestResident->SocialClock=Duration;
    }
}

void ADZStoryNPC::UpdateSocialInteraction(float Dt)
{
    if (!SocialPartner.IsValid()) { SocialClock=0.f; return; }
    ADZStoryNPC* Partner=SocialPartner.Get();
    if(!IsValid(Partner) || Partner->FleeMemory>0.f ||
        Partner->CurrentActivity==EDZCitizenActivity::Fleeing ||
        Partner->CurrentActivity==EDZCitizenActivity::Sheltering ||
        Partner->CurrentActivity==EDZCitizenActivity::Talking)
    {
        SocialPartner.Reset();
        SocialClock=0.f;
        return;
    }
    const FVector OtherPosition=Partner->GetActorLocation();
    const float SeparationSq=FVector::DistSquared2D(GetActorLocation(),OtherPosition);
    if(SeparationSq>370.f*370.f)
    {
        const FVector ToOther=(OtherPosition-GetActorLocation()).GetSafeNormal2D();
        const FVector Destination=OtherPosition-ToOther*205.f;
        MoveTowards(Destination,WalkingSpeedCm*.8f,Dt);
    }
    else
    {
        FaceDirection(OtherPosition-GetActorLocation(),Dt);
    }
    CurrentActivity=EDZCitizenActivity::Socializing;
    UpdateAnimation(Dt,SeparationSq>370.f*370.f);
}

void ADZStoryNPC::MoveToWork(float Dt)
{
    // Workplaces are kept within a short walk of assigned NPC homes.
    // The activity is not a fake claim of an interactive job simulation.
    const float DistanceSq=FVector::DistSquared2D(GetActorLocation(),WorkAnchor);
    CurrentActivity=EDZCitizenActivity::Working;
    if(DistanceSq>270.f*270.f)
    {
        MoveTowards(WorkAnchor,WalkingSpeedCm,Dt);
        UpdateAnimation(Dt,true);
    }
    else
    {
        UpdateAnimation(Dt,false);
    }
}

void ADZStoryNPC::SelectWanderPoint()
{
    const float Angle=RoutineRandom.FRandRange(0.f,2.f*PI);
    const float Radius=RoutineRandom.FRandRange(260.f,WanderRadiusCm);
    Target=GroundPoint(Home+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0.f));
    DecisionClock=RoutineRandom.FRandRange(3.f,7.5f);
}

void ADZStoryNPC::FaceDirection(const FVector& Direction,float DeltaTime)
{
    if(Direction.SizeSquared2D()<25.f)return;
    const FRotator Desired(0.f,Direction.Rotation().Yaw,0.f);
    SetActorRotation(FMath::RInterpTo(GetActorRotation(),Desired,DeltaTime,5.5f));
}

FVector ADZStoryNPC::NextNavigationWaypoint(const FVector& Destination,float Dt)
{
    if(!bPreferNavMesh || CurrentActivity==EDZCitizenActivity::Fleeing)
    {
        bUsingNavMesh=false;
        NavWaypoints.Reset();
        return Destination;
    }
    NavRepathClock=FMath::Max(0.f,NavRepathClock-Dt);
    if(NavRepathClock<=0.f &&
        (NavWaypoints.IsEmpty() || FVector::DistSquared2D(CachedNavDestination,Destination)>300.f*300.f))
    {
        NavRepathClock=2.5f+RoutineRandom.FRandRange(0.f,1.5f);
        CachedNavDestination=Destination;
        NavWaypoints.Reset();
        NavWaypointIndex=0;
        // A NavMeshBoundsVolume and Dynamic generation are required in each town.
        // Without a valid Recast path, the existing obstacle-steering fallback stays active.
        UNavigationPath* Path=UNavigationSystemV1::FindPathToLocationSynchronously(this,GetActorLocation(),Destination);
        if(Path && Path->IsValid() && !Path->IsPartial() && Path->PathPoints.Num()>=2)
        {
            NavWaypoints=Path->PathPoints;
            NavWaypointIndex=1;
            bUsingNavMesh=true;
        }
        else bUsingNavMesh=false;
    }
    if(bUsingNavMesh && NavWaypoints.IsValidIndex(NavWaypointIndex))
    {
        if(FVector::DistSquared2D(GetActorLocation(),NavWaypoints[NavWaypointIndex])<120.f*120.f)
            ++NavWaypointIndex;
        if(NavWaypoints.IsValidIndex(NavWaypointIndex))
            return NavWaypoints[NavWaypointIndex];
        NavWaypoints.Reset();
        bUsingNavMesh=false;
    }
    return Destination;
}

void ADZStoryNPC::MoveTowards(const FVector& Destination,float Speed,float Dt)
{
    const FVector At=GetActorLocation();
    const FVector Waypoint=NextNavigationWaypoint(Destination,Dt);
    const FVector Delta(Waypoint.X-At.X,Waypoint.Y-At.Y,0.f);
    if(Delta.SizeSquared()<10000.f)return;

    const FVector Forward=Delta.GetSafeNormal();
    // Acceleration prevents snapping from standstill to a full sprint.
    SpeedCm=FMath::FInterpTo(SpeedCm,Speed,Dt,
        CurrentActivity==EDZCitizenActivity::Fleeing?5.5f:3.1f);
    const float Step=FMath::Min(FMath::Sqrt(Delta.SizeSquared()),SpeedCm*Dt);
    FVector Candidate=At+Forward*Step;
    FHitResult Obstacle;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DZCitizenStreetObstacles),false,this);
    const FVector Eye=At+FVector(0.f,0.f,105.f);
    const FVector Ahead=Eye+Forward*FMath::Max(100.f,Step+85.f);
    if(GetWorld()->LineTraceSingleByChannel(Obstacle,Eye,Ahead,ECC_Visibility,Params))
    {
        StuckClock+=Dt;
        const float Turn=(FMath::Sin(Time*.71f+GetUniqueID())>0.f)?1.f:-1.f;
        const FVector Side(-Forward.Y*Turn,Forward.X*Turn,0.f);
        Candidate=At+Side*Step;
        FHitResult SecondObstacle;
        if(GetWorld()->LineTraceSingleByChannel(SecondObstacle,Eye,Eye+Side*FMath::Max(100.f,Step+85.f),ECC_Visibility,Params))
        {
            if(StuckClock>3.f){DecisionClock=0.f;StuckClock=0.f;NavWaypoints.Reset();}
            return;
        }
    }
    else StuckClock=0.f;

    Candidate=GroundPoint(Candidate);
    if(FMath::Abs(Candidate.Z-At.Z)>65.f)
    {
        DecisionClock=0.f;
        NavWaypoints.Reset();
        return;
    }
    // A capsule sweep avoids walking directly through doors, walls or other level geometry.
    const FCollisionShape CitizenShape=FCollisionShape::MakeCapsule(30.f,74.f);
    FHitResult BlockingHit;
    const bool bBlocked=GetWorld()->SweepSingleByChannel(BlockingHit,
        At+FVector(0,0,90),Candidate+FVector(0,0,90),FQuat::Identity,
        ECC_WorldStatic,CitizenShape,Params);
    if(bBlocked)
    {
        StuckClock+=Dt;
        if(StuckClock>2.f){NavWaypoints.Reset();NavRepathClock=0.f;DecisionClock=0.f;}
        return;
    }
    const FVector Actual=Candidate-At;
    if (!SetActorLocation(Candidate,false)) return;
    FaceDirection(Actual,Dt);
    LastMeasuredSpeedCm=(Dt>0.001f)?Actual.Size2D()/Dt:0.f;
    AnimationPhase+=Actual.Size2D()/115.f; // Stride tracks actual ground covered, not wall collisions.
}

void ADZStoryNPC::UpdateAnimation(float Dt,bool bMoving)
{
    const bool bActuallyMoving=bMoving && LastMeasuredSpeedCm>6.f;
    if (!bActuallyMoving) SpeedCm=FMath::FInterpTo(SpeedCm,0.f,Dt,3.1f);
    const float TargetBlend=bActuallyMoving?FMath::Clamp(LastMeasuredSpeedCm/115.f,.0f,1.f):0.f;
    LocomotionBlend=FMath::FInterpTo(LocomotionBlend,TargetBlend,Dt,6.f);
    SmoothedAnimationSpeed=FMath::FInterpTo(SmoothedAnimationSpeed,bActuallyMoving?LastMeasuredSpeedCm:0.f,Dt,4.5f);
    if(bHasRiggedAnimations)
    {
        if(bUsingBlendSpace)
        {
            // Unlike D5's instant PlayAnimation switches, a 1D BlendSpace
            // mixes the idle, walk and run poses continuously by real speed.
            // 0..260 cm/s matches the asset axis configured by the D6 installer.
            if(UAnimSingleNodeInstance* Single=RiggedBody->GetSingleNodeInstance())
                Single->SetBlendSpacePosition(FVector(FMath::Clamp(SmoothedAnimationSpeed,0.f,260.f),0.f,0.f));
            RiggedBody->SetPlayRate(1.f);
        }
        else
        {
            // Compatible clips without a generated BlendSpace stay playable;
            // this fallback still switches poses abruptly (not yet AAA).
            UAnimSequence* Desired=IdleAnimation;
            if(bActuallyMoving)
                Desired=(CurrentActivity==EDZCitizenActivity::Fleeing)?RunAnimation:WalkAnimation;
            if(CurrentAnimation!=Desired && Desired)
            {
                RiggedBody->PlayAnimation(Desired,true);
                CurrentAnimation=Desired;
            }
            const float SpeedScale=(CurrentActivity==EDZCitizenActivity::Fleeing)?
                FMath::Clamp(SmoothedAnimationSpeed/245.f,.75f,1.35f):
                FMath::Clamp(SmoothedAnimationSpeed/115.f,.65f,1.35f);
            RiggedBody->SetPlayRate(SpeedScale);
        }
    }
    else
    {
        // Separate pivots make arms and legs swing opposite one another.
        // This is a functional articulated fallback, NOT a film-quality motion-captured rig.
        const float Stride=FMath::Sin(AnimationPhase*10.5f);
        const float Swing=Stride*LocomotionBlend*27.f;
        const float ArmSwing=Stride*LocomotionBlend*23.f;
        const bool bChatting=CurrentActivity==EDZCitizenActivity::Socializing && LocomotionBlend<.18f;
        const float Gesture=bChatting?13.f*FMath::Sin(Time*1.7f+SocialGesturePhase):0.f;
        LegPivotL->SetRelativeRotation(FRotator(Swing,0.f,0.f));
        LegPivotR->SetRelativeRotation(FRotator(-Swing,0.f,0.f));
        ArmPivotL->SetRelativeRotation(FRotator(-ArmSwing+Gesture,0.f,0.f));
        ArmPivotR->SetRelativeRotation(FRotator(ArmSwing-Gesture*.65f,0.f,0.f));
        const float Cycle=FMath::Abs(Stride)*LocomotionBlend*2.f;
        Body->SetRelativeLocation(BodyBase+FVector(0,0,Cycle));
        Head->SetRelativeRotation(FRotator(1.5f*FMath::Sin(Time*1.4f),0.f,1.2f*FMath::Sin(Time*.8f)));
    }
    if(bWitch && MagicGlow->IsVisible())
        MagicGlow->SetIntensity(520.f+170.f*FMath::Sin(Time*2.3f));
}

void ADZStoryNPC::Tick(float Dt)
{
    Super::Tick(Dt);
    Time+=Dt;
    LastMeasuredSpeedCm=0.f;
    APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player)return;
    const FVector Here=GetActorLocation();
    const FVector PlayerAt=Player->GetActorLocation();
    const float DistSq=FVector::DistSquared2D(Here,PlayerAt);
    Nameplate->SetVisibility(DistSq<1200.f*1200.f);
    MagicGlow->SetVisibility(bWitch && DistSq<6500.f*6500.f);
    // D6: scale tick cost with distance; preserve town life nearby, avoid
    // expensive pathfinding in very distant residents on a 100 km2 map.
    const float DesiredTickInterval=DistSq>12000.f*12000.f?0.8f:
        DistSq>6000.f*6000.f?0.3f:0.15f;
    if(FMath::Abs(PrimaryActorTick.TickInterval-DesiredTickInterval)>0.01f)
        SetActorTickInterval(DesiredTickInterval);
    if(DistSq>16000.f*16000.f)
    {
        if(bHasRiggedAnimations) RiggedBody->SetComponentTickEnabled(false);
        return;
    }
    if(bHasRiggedAnimations && !RiggedBody->IsComponentTickEnabled())
        RiggedBody->SetComponentTickEnabled(true);

    DecisionClock-=Dt;
    DangerScanClock-=Dt;
    SocialSearchClock-=Dt;
    FleeMemory=FMath::Max(0.f,FleeMemory-Dt);
    if(DangerScanClock<=0.f && DistSq<10000.f*10000.f)
    {
        DangerScanClock=2.8f+RoutineRandom.FRandRange(0.f,1.4f);
        FindThreat();
    }
    if(DistSq<800.f*800.f)
    {
        SocialPartner.Reset();
        SocialClock=0.f;
        CurrentActivity=EDZCitizenActivity::Talking;
        FaceDirection(PlayerAt-Here,Dt);
        UpdateAnimation(Dt,false);
        return;
    }
    const bool bStorm=Weather && (Weather->GetWeather()==EDZWeatherType::Thunderstorm);
    const bool bNight=Weather && (Weather->TimeOfDayHours>=23.f || Weather->TimeOfDayHours<5.f);
    if(NearestThreat.IsValid() && FleeMemory>0.f)
    {
        SocialPartner.Reset();
        SocialClock=0.f;
        const FVector Away=(Here-NearestThreat->GetActorLocation()).GetSafeNormal2D();
        const FVector Escape=Here+Away*2600.f;
        // Civilian AI stays near its assigned town rather than running across the entire world.
        Target=FVector(FMath::Clamp(Escape.X,Home.X-4300.f,Home.X+4300.f),
            FMath::Clamp(Escape.Y,Home.Y-4300.f,Home.Y+4300.f),Here.Z);
        CurrentActivity=EDZCitizenActivity::Fleeing;
        MoveTowards(Target,245.f,Dt);
        UpdateAnimation(Dt,true);
        return;
    }
    if(bStorm || bNight)
    {
        SocialPartner.Reset();
        SocialClock=0.f;
        CurrentActivity=EDZCitizenActivity::Sheltering;
        if(FVector::DistSquared2D(Here,Shelter)>150.f*150.f)
        {
            MoveTowards(Shelter,bStorm?170.f:110.f,Dt);
            UpdateAnimation(Dt,true);
        }
        else UpdateAnimation(Dt,false);
        return;
    }
    // Social time in late afternoon. Threats, the player and storms always take priority.
    const float Hour=Weather?Weather->TimeOfDayHours:17.f;
    const bool bSocialHours=Hour>=16.5f && Hour<22.f;
    if(SocialClock<=0.f)SocialPartner.Reset();
    if(SocialClock>0.f && SocialPartner.IsValid() && bSocialHours)
    {
        SocialClock=FMath::Max(0.f,SocialClock-Dt);
        UpdateSocialInteraction(Dt);
        if(SocialClock<=0.f)SocialPartner.Reset();
        return;
    }
    if(SocialClock>0.f && !bSocialHours)
    {
        SocialPartner.Reset();
        SocialClock=0.f;
    }
    if(bSocialHours && SocialSearchClock<=0.f && DistSq<10500.f*10500.f)
    {
        SocialSearchClock=RoutineRandom.FRandRange(6.f,11.f);
        FindSocialPartner();
        if(SocialPartner.IsValid())return;
    }
    // Guards, medics, market workers and witches keep short daytime duty schedules.
    // Quest-givers remain within interaction range of their established home positions.
    if(Hour>=8.f && Hour<16.5f && Occupation!=EDZCitizenRole::Resident)
    {
        MoveToWork(Dt);
        return;
    }
    if(!bCanWander)
    {
        CurrentActivity=EDZCitizenActivity::Idle;
        UpdateAnimation(Dt,false);
        return;
    }
    if(DecisionClock<=0.f || FVector::DistSquared2D(Here,Target)<150.f*150.f)
    {
        if(RoutineRandom.FRand()<.2f)
        {
            DecisionClock=RoutineRandom.FRandRange(2.f,5.f);
            CurrentActivity=EDZCitizenActivity::Idle;
            UpdateAnimation(Dt,false);
            return;
        }
        SelectWanderPoint();
    }
    CurrentActivity=EDZCitizenActivity::Walking;
    MoveTowards(Target,WalkingSpeedCm,Dt);
    UpdateAnimation(Dt,true);
}
