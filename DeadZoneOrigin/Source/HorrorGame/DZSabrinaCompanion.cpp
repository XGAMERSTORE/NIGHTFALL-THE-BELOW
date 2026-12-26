#include "DZSabrinaCompanion.h"
#include "DZWeatherDirector.h"
#include "DZSabrinaMagicFX.h"
#include "HorrorPlayer.h"
#include "HorrorEnemy.h"
#include "HorrorSpawner.h"
#include "HorrorCore.h"
#include "DeadZoneVisuals.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

namespace
{
constexpr int32 SpellCount=15;
const TCHAR* SpellNames[SpellCount]={
    TEXT("Pekelný oheň"),TEXT("Řetězové blesky"),TEXT("Telekineze"),TEXT("Uzdravení"),
    TEXT("Ochranná bariéra"),TEXT("Zastavení času"),TEXT("Vymítání"),TEXT("Čarodějný zrak"),
    TEXT("Astrální projekce"),TEXT("Teleportace"),TEXT("Levitace"),TEXT("Iluze"),TEXT("Vzkříšení"),
    TEXT("Bouře"),TEXT("Velký rituál")
};
const float Costs[SpellCount]={36,27,18,27,22,45,33,7,10,18,25,24,60,45,80};
const float Delays[SpellCount]={5,4,3,7,9,13,6,2,4,6,15,10,100,14,23};
}

ADZSabrinaCompanion::ADZSabrinaCompanion()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.033f;
    GetCapsuleComponent()->SetCapsuleSize(33.f,88.f);
    GetCharacterMovement()->MaxWalkSpeed=570.f;
    GetCharacterMovement()->bRunPhysicsWithNoController=true;
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,560.f,0);
    GetMesh()->SetVisibility(false);
    Torso=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SabrinaCoat"));
    Head=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SabrinaFace"));
    Hair=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SabrinaBlondeBob"));
    ArmL=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SabrinaLeftArm"));
    ArmR=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SabrinaRightArm"));
    LegL=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SabrinaLeftLeg"));
    LegR=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SabrinaRightLeg"));
    Spellbook=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SabrinaSpellbook"));
    for(UStaticMeshComponent* Part : {Torso.Get(),Head.Get(),Hair.Get(),ArmL.Get(),ArmR.Get(),LegL.Get(),LegR.Get(),Spellbook.Get()})
    {
        Part->SetupAttachment(GetCapsuleComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(true);
    }
    Torso->SetRelativeLocation(FVector(0,0,2));
    Head->SetRelativeLocation(FVector(0,0,72));
    Hair->SetRelativeLocation(FVector(-1,0,75));
    ArmL->SetRelativeLocation(FVector(0,-28,35));
    ArmR->SetRelativeLocation(FVector(0,28,35));
    LegL->SetRelativeLocation(FVector(0,-13,-25));
    LegR->SetRelativeLocation(FVector(0,13,-25));
    Spellbook->SetRelativeLocation(FVector(16,-32,5));
    HandGlow=CreateDefaultSubobject<UPointLightComponent>(TEXT("HandMagic"));
    HandGlow->SetupAttachment(ArmR);
    HandGlow->SetRelativeLocation(FVector(7,0,-42));
    HandGlow->SetLightColor(FLinearColor(.27f,.52f,1.f));
    HandGlow->SetAttenuationRadius(670.f);
    HandGlow->SetIntensity(1700.f);
    HandGlow->SetCastShadows(false);
    Nameplate=CreateDefaultSubobject<UTextRenderComponent>(TEXT("SabrinaNameplate"));
    Nameplate->SetupAttachment(GetCapsuleComponent());
    Nameplate->SetRelativeLocation(FVector(0,0,136));
    Nameplate->SetWorldSize(18.f);
    Nameplate->SetText(FText::FromString(TEXT("SABRINA | SPOJENKYNĚ")));
    Nameplate->SetTextRenderColor(FColor(205,194,255));
}

void ADZSabrinaCompanion::BeginPlay()
{
    Super::BeginPlay();
    ConfigureArt();
}
void ADZSabrinaCompanion::ConfigureArt()
{
    // The D9 illustration is just a reference image: Unreal needs a *skeletal*
    // mesh with compatible animations, not a PNG and not a static GLB portrait.
    // A validated custom character takes priority. D7 Hiker is a temporary
    // generic human fallback with natural proportions, not the TV actress.
    // D13 is intentionally imported to its own asset directory. This avoids
    // overwriting an older, potentially incompatible D10/D12 skeleton.
    USkeletalMesh* Rig = OptionalCinematicMesh.IsNull()
        ? LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Production/Characters/SabrinaD13/SK_Sabrina.SK_Sabrina"))
        : OptionalCinematicMesh.LoadSynchronous();
    UAnimSequence* Idle = OptionalIdleAnimation.IsNull()
        ? LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Production/Characters/SabrinaD13/A_SabrinaIdle.A_SabrinaIdle"))
        : OptionalIdleAnimation.LoadSynchronous();
    UAnimSequence* Walk = OptionalWalkAnimation.IsNull()
        ? LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Production/Characters/SabrinaD13/A_SabrinaWalk.A_SabrinaWalk"))
        : OptionalWalkAnimation.LoadSynchronous();

    auto IsPairValid=[](USkeletalMesh* CandidateMesh, UAnimSequence* IdleClip, UAnimSequence* WalkClip)
    {
        return CandidateMesh && CandidateMesh->GetSkeleton() && IdleClip && WalkClip &&
               IdleClip->GetSkeleton()==CandidateMesh->GetSkeleton() &&
               WalkClip->GetSkeleton()==CandidateMesh->GetSkeleton();
    };
    // A missing D13 import should never remove the already-working D12 art.
    // Explicit Blueprint overrides remain authoritative; do not silently pair
    // a custom skeletal mesh with animations from another skeleton.
    if (!IsPairValid(Rig,Idle,Walk) && OptionalCinematicMesh.IsNull() &&
        OptionalIdleAnimation.IsNull() && OptionalWalkAnimation.IsNull())
    {
        Rig = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Production/Characters/Sabrina/SK_Sabrina.SK_Sabrina"));
        Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Production/Characters/Sabrina/A_SabrinaIdle.A_SabrinaIdle"));
        Walk = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Production/Characters/Sabrina/A_SabrinaWalk.A_SabrinaWalk"));
    }
    if (!IsPairValid(Rig,Idle,Walk) && bUseD7HumanFallback)
    {
        USkeletalMesh* Human = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Production/D7Characters/SK_D7_Hiker.SK_D7_Hiker"));
        UAnimSequence* HumanIdle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Production/D7Characters/A_D7_Hiker_Idle.A_D7_Hiker_Idle"));
        UAnimSequence* HumanWalk = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Production/D7Characters/A_D7_Hiker_Walk.A_D7_Hiker_Walk"));
        if (IsPairValid(Human,HumanIdle,HumanWalk))
        {
            Rig=Human;
            Idle=HumanIdle;
            Walk=HumanWalk;
            UE_LOG(LogTemp, Display, TEXT("[D10 SABRINA] Validated D7 human rig; custom outfit still pending."));
        }
    }
    if (IsPairValid(Rig,Idle,Walk))
    {
        GetMesh()->SetSkeletalMesh(Rig);
        GetMesh()->SetRelativeLocation(FVector(0,0,-88));
        GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
        // Single-node animations work without an Animation Blueprint. Avoid
        // giving a generic AnimBlueprint to an incompatible skeleton.
        GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        GetMesh()->PlayAnimation(Idle,true);
        GetMesh()->SetVisibility(true);
        CinematicIdle=Idle;
        CinematicWalk=Walk;
        UAnimSequence* Casting = LoadObject<UAnimSequence>(nullptr,
            TEXT("/Game/Production/Characters/SabrinaD13/A_SabrinaCast.A_SabrinaCast"));
        if (!Casting || Casting->GetSkeleton()!=Rig->GetSkeleton())
            Casting = LoadObject<UAnimSequence>(nullptr,
                TEXT("/Game/Production/Characters/Sabrina/A_SabrinaCast.A_SabrinaCast"));
        CinematicCast = (Casting && Casting->GetSkeleton()==Rig->GetSkeleton()) ? Casting : nullptr;
        bValidatedSkeletalAnimation=true;
        bCinematicWalking=false;
        for (UStaticMeshComponent* P : {Torso.Get(),Head.Get(),Hair.Get(),ArmL.Get(),ArmR.Get(),LegL.Get(),LegR.Get()})
            P->SetVisibility(false);
        // The separate original book is still available as a magic prop.
        Spellbook->SetVisibility(true);
        UStaticMesh* BookMesh=DeadZoneVisuals::CharacterMesh(TEXT("Sabrina"),TEXT("Book"));
        Spellbook->SetStaticMesh(BookMesh?BookMesh:DeadZoneVisuals::Shape(TEXT("Cube")));
        Spellbook->SetRelativeScale3D(BookMesh?FVector::OneVector:FVector(.22f,.07f,.31f));
        bDetailedArt=true;
        UE_LOG(LogTemp,Display,TEXT("[D10 SABRINA] Skeletal mesh, Idle and Walk validated. Blocky body parts hidden."));
        return;
    }
    UE_LOG(LogTemp,Warning,TEXT("[D10 SABRINA] No compatible skeleton+Idle+Walk found. Keeping procedural Sabrina; run D10CheckSabrinaInUnreal.py."));
    struct FPart
    {
        UStaticMeshComponent* Component;
        const TCHAR* Name;
        const TCHAR* Fallback;
        FVector FallbackScale;
        FLinearColor Color;
    };
    const FPart Pieces[]={
        {Torso,TEXT("Coat"),TEXT("Sphere"),FVector(.33f,.22f,.55f),FLinearColor(.45f,.025f,.035f)},
        {Head,TEXT("Face"),TEXT("Sphere"),FVector(.18f),FLinearColor(.73f,.49f,.38f)},
        {Hair,TEXT("Hair"),TEXT("Sphere"),FVector(.21f,.19f,.20f),FLinearColor(.74f,.56f,.25f)},
        {ArmL,TEXT("ArmL"),TEXT("Cylinder"),FVector(.12f,.12f,.62f),FLinearColor(.34f,.028f,.032f)},
        {ArmR,TEXT("ArmR"),TEXT("Cylinder"),FVector(.12f,.12f,.62f),FLinearColor(.34f,.028f,.032f)},
        {LegL,TEXT("LegL"),TEXT("Cylinder"),FVector(.13f,.12f,.62f),FLinearColor(.04f,.045f,.056f)},
        {LegR,TEXT("LegR"),TEXT("Cylinder"),FVector(.13f,.12f,.62f),FLinearColor(.04f,.045f,.056f)},
        {Spellbook,TEXT("Book"),TEXT("Cube"),FVector(.22f,.07f,.31f),FLinearColor(.11f,.08f,.13f)}
    };
    for(const FPart& Part : Pieces)
    {
        UStaticMesh* SabrinaPartMesh=DeadZoneVisuals::CharacterMesh(TEXT("Sabrina"),Part.Name);
        Part.Component->SetStaticMesh(SabrinaPartMesh?SabrinaPartMesh:DeadZoneVisuals::Shape(Part.Fallback));
        Part.Component->SetRelativeScale3D(SabrinaPartMesh?FVector::OneVector:Part.FallbackScale);
        if (!SabrinaPartMesh) Part.Component->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,Part.Color));
        else bDetailedArt=true;
    }
}

AHorrorPlayer* ADZSabrinaCompanion::FindPlayer() const
{
    APawn* Controlled=UGameplayStatics::GetPlayerPawn(this,0);
    if(AHorrorPlayer* P=Cast<AHorrorPlayer>(Controlled)) return P;
    return Cast<AHorrorPlayer>(UGameplayStatics::GetActorOfClass(this,AHorrorPlayer::StaticClass()));
}
AHorrorEnemy* ADZSabrinaCompanion::FindEnemy(float MaxDistance) const
{
    TArray<AActor*> Enemies;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
    AHorrorEnemy* Nearest=nullptr;
    float Best=MaxDistance*MaxDistance;
    for(AActor* Item:Enemies)
    {
        AHorrorEnemy* Candidate=Cast<AHorrorEnemy>(Item);
        if (!Candidate || Candidate->IsDead()) continue;
        const float D=FVector::DistSquared(Item->GetActorLocation(),GetActorLocation());
        if (D<Best) {Nearest=Candidate;Best=D;}
    }
    return Nearest;
}
AActor* ADZSabrinaCompanion::FindInfectedNest(float MaxDistance) const
{
    TArray<AActor*> Nests;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorSpawner::StaticClass(),Nests);
    AActor* Nearest=nullptr;
    float Best=MaxDistance*MaxDistance;
    for(AActor* Item:Nests)
    {
        if(!Item || Item->IsActorBeingDestroyed()) continue;
        const float D=FVector::DistSquared(GetActorLocation(),Item->GetActorLocation());
        if(D<Best) {Nearest=Item;Best=D;}
    }
    return Nearest;
}
void ADZSabrinaCompanion::PutMagicEffect(FVector Start,FVector End,FLinearColor Color,float Size)
{
    if(ADZSabrinaMagicFX* FX=GetWorld()->SpawnActor<ADZSabrinaMagicFX>(Start,FRotator::ZeroRotator))
        FX->SetupSpell(End,Color,Size);
}

FString ADZSabrinaCompanion::GetCurrentSpellName() const
{
    return SpellNames[FMath::Clamp(SpellIndex,0,SpellCount-1)];
}
void ADZSabrinaCompanion::CycleSpell()
{
    SpellIndex=(SpellIndex+1)%SpellCount;
    MagicStatus=FString::Printf(TEXT("Vybráno: %s | J seslat"),SpellNames[SpellIndex]);
    MagicNoticeSeconds=4.f;
}
void ADZSabrinaCompanion::ToggleFollow()
{
    bFollowing=!bFollowing;
    MagicStatus=bFollowing?TEXT("Sabrina: Jdu s tebou."):TEXT("Sabrina: Zůstanu tady a budu hlídat.");
    MagicNoticeSeconds=4.f;
}
void ADZSabrinaCompanion::SummonNearPlayer()
{
    if(!bAvailable) return;
    AHorrorPlayer* Player=FindPlayer();
    if(!Player) return;
    FVector Start=GetActorLocation()+FVector(0,0,82);
    const FVector Goal=Player->GetActorLocation()-Player->GetActorForwardVector()*200.f+Player->GetActorRightVector()*150.f;
    PutMagicEffect(Start,Goal+FVector(0,0,85),FLinearColor(.48f,.16f,1.f),1.8f);
    TeleportTo(Goal+FVector(0,0,95),GetActorRotation());
    bFollowing=true;
    MagicStatus=TEXT("Sabrina dorazila portálem.");
    MagicNoticeSeconds=4.f;
}

void ADZSabrinaCompanion::UpdateCinematicAnimation(float DeltaSeconds)
{
    if (!bValidatedSkeletalAnimation || !CinematicIdle || !CinematicWalk) return;
    // Keep the cast clip visible once, then return to movement locomotion.
    if (CinematicCastTimeLeft > 0.f)
    {
        CinematicCastTimeLeft = FMath::Max(0.f, CinematicCastTimeLeft - DeltaSeconds);
        if (CinematicCastTimeLeft > 0.f) return;
        const bool bMoving = GetVelocity().Size2D() > 95.f;
        bCinematicWalking = bMoving;
        GetMesh()->PlayAnimation(bMoving ? CinematicWalk : CinematicIdle,true);
        return;
    }
    // Two thresholds prevent switching on every frame near 90 cm/s.
    const float Speed = GetVelocity().Size2D();
    const bool bShouldWalk = bCinematicWalking ? Speed > 75.f : Speed > 120.f;
    if (bShouldWalk != bCinematicWalking)
    {
        bCinematicWalking=bShouldWalk;
        GetMesh()->PlayAnimation(bCinematicWalking?CinematicWalk:CinematicIdle,true);
    }
}

void ADZSabrinaCompanion::AnimateArt(float Dt)
{
    MotionSeconds+=Dt;
    if(bValidatedSkeletalAnimation)
    {
        UpdateCinematicAnimation(Dt);
        HandGlow->SetIntensity(1700.f+1100.f*FMath::Abs(FMath::Sin(MotionSeconds*3.5f)));
        return;
    }
    const float Gait=FMath::Sin(MotionSeconds*8.f)*FMath::Clamp(GetVelocity().Size2D()/450.f,0.f,1.f);
    const float Cast=SpellCooldown>0.f && SpellCooldown<.55f ? .55f : 0.f;
    ArmL->SetRelativeRotation(FRotator(Gait*18.f,0,-5.f));
    ArmR->SetRelativeRotation(FRotator(-Gait*18.f-Cast*55.f,0,12.f));
    LegL->SetRelativeRotation(FRotator(-Gait*23.f,0,0));
    LegR->SetRelativeRotation(FRotator(Gait*23.f,0,0));
    Head->SetRelativeRotation(FRotator(3.f*FMath::Sin(MotionSeconds*.9f),0,0));
    Hair->SetRelativeRotation(FRotator(0,2.f*FMath::Sin(MotionSeconds*1.6f),0));
    HandGlow->SetIntensity(1700.f+1100.f*FMath::Abs(FMath::Sin(MotionSeconds*3.5f)));
}
void ADZSabrinaCompanion::Tick(float Dt)
{
    Super::Tick(Dt);
    AnimateArt(Dt);
    ReviveCooldown=FMath::Max(0.f,ReviveCooldown-Dt);
    SpellCooldown=FMath::Max(0.f,SpellCooldown-Dt);
    MagicNoticeSeconds=FMath::Max(0.f,MagicNoticeSeconds-Dt);
    Magic=FMath::Min(100.f,Magic+7.8f*Dt);
    if(!bAvailable) {StunnedSeconds=FMath::Max(0.f,StunnedSeconds-Dt); if(StunnedSeconds<=0.f){bAvailable=true;Health=240.f;SetActorHiddenInGame(false);SetActorEnableCollision(true);} return;}
    AHorrorPlayer* Player=FindPlayer();
    if(!Player || Player->IsDead()) return;
    if(FlySeconds>0.f)
    {
        FlySeconds=FMath::Max(0.f,FlySeconds-Dt);
        if(GetCharacterMovement()->MovementMode!=MOVE_Flying) GetCharacterMovement()->SetMovementMode(MOVE_Flying);
        // Controlled levitation above the ground, with gentle airborne pursuit.
        const float VerticalError=Player->GetActorLocation().Z+245.f-GetActorLocation().Z;
        AddMovementInput(FVector(0,0,FMath::Clamp(VerticalError/170.f,-1.f,1.f)),.60f);
        if(FlySeconds<=0.f) GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    }
    if(bFollowing)
    {
        FVector ToPlayer=Player->GetActorLocation()-GetActorLocation();
        const float Dist=ToPlayer.Size2D();
        if(Dist>7500.f){SummonNearPlayer();}
        else if(Dist>320.f)
        {
            AddMovementInput(FVector(ToPlayer.X,ToPlayer.Y,0).GetSafeNormal(),1.f);
            const FRotator Target=FRotationMatrix::MakeFromX(FVector(ToPlayer.X,ToPlayer.Y,0)).Rotator();
            SetActorRotation(FMath::RInterpTo(GetActorRotation(),Target,Dt,6.f));
        }
    }
    AIAction();
}
void ADZSabrinaCompanion::AIAction()
{
    AiTimer-=GetWorld()->GetDeltaSeconds();
    if(AiTimer>0.f || SpellCooldown>0.f) return;
    AiTimer=.55f;
    AHorrorPlayer* Player=FindPlayer();
    if(!Player || FVector::DistSquared(Player->GetActorLocation(),GetActorLocation())>6000.f*6000.f) return;
    if(Player->GetHealth()<48.f && Magic>=Costs[3]) {CastSpell(EDZSabrinaSpell::Healing,false);return;}
    if(Player->GetWitchShieldSeconds()<1.f && Player->GetHealth()<72.f && Magic>=Costs[4]) {CastSpell(EDZSabrinaSpell::Protection,false);return;}
    if(AHorrorEnemy* Enemy=FindEnemy(2800.f))
    {
        (void)Enemy;
        if(Magic>=Costs[1] && FMath::FRand()<.38f) CastSpell(EDZSabrinaSpell::Lightning,false);
        else if(Magic>=Costs[2]) CastSpell(EDZSabrinaSpell::Telekinesis,false);
    }
}
bool ADZSabrinaCompanion::CastSelectedSpell()
{
    return CastSpell(static_cast<EDZSabrinaSpell>(SpellIndex),true);
}
bool ADZSabrinaCompanion::TryResurrect(AHorrorPlayer* Patient)
{
    if(!Patient || !bAvailable || ReviveCooldown>0.f || Magic<60.f) return false;
    if(FVector::DistSquared(GetActorLocation(),Patient->GetActorLocation())>4800.f*4800.f) return false;
    Magic-=60.f;
    ReviveCooldown=160.f;
    PutMagicEffect(GetActorLocation()+FVector(0,0,100),Patient->GetActorLocation()+FVector(0,0,95),FLinearColor(.8f,.76f,1.f),2.5f);
    Patient->RestoreMagicHealth(65.f);
    Patient->GrantWitchShield(9.f);
    MagicStatus=TEXT("Sabrina použila vzkříšení! Další až za 160 s.");
    MagicNoticeSeconds=7.f;
    return true;
}

bool ADZSabrinaCompanion::CastSpell(EDZSabrinaSpell Spell,bool bManual)
{
    if(!bAvailable || !GetWorld()) return false;
    const int32 Index=static_cast<int32>(Spell);
    if(Index<0 || Index>=SpellCount) return false;
    if(SpellCooldown>0.f || Magic<Costs[Index])
    {
        if(bManual){MagicStatus=TEXT("Sabrina: Potřebuji obnovit magii nebo počkat na další kouzlo."); MagicNoticeSeconds=4.f;}
        return false;
    }
    AHorrorPlayer* Player=FindPlayer();
    AHorrorEnemy* Enemy=FindEnemy(4300.f);
    AActor* Nest=FindInfectedNest(5100.f);
    AActor* Target=Enemy?static_cast<AActor*>(Enemy):Nest;
    const FVector Hands=GetActorLocation()+FVector(0,0,100);
    const FLinearColor Violet(.58f,.28f,1.f),Blue(.13f,.52f,1.f),Fire(1.f,.13f,.018f),Gold(1.f,.68f,.22f);
    float Length=Delays[Index];
    bool bSuccessful=true;
    switch(Spell)
    {
    case EDZSabrinaSpell::Hellfire:
        if(!Target) {bSuccessful=false;break;}
        PutMagicEffect(Hands,Target->GetActorLocation()+FVector(0,0,100),Fire,2.5f);
        {
            TArray<AActor*> Enemies; UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
            for(AActor* A:Enemies) if(FVector::DistSquared(A->GetActorLocation(),Target->GetActorLocation())<850.f*850.f)
                UGameplayStatics::ApplyDamage(A,240.f,GetController(),this,nullptr);
            if(AHorrorSpawner* S=Cast<AHorrorSpawner>(Target)) UGameplayStatics::ApplyDamage(S,170.f,GetController(),this,nullptr);
        }
        break;
    case EDZSabrinaSpell::Lightning:
        if(!Enemy){bSuccessful=false;break;}
        {
            TArray<AActor*> Enemies; UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
            FVector Chain=Hands; int32 Chained=0;
            for(AActor* A:Enemies)
            {
                AHorrorEnemy* E=Cast<AHorrorEnemy>(A);
                if(!E || E->IsDead() || FVector::DistSquared(E->GetActorLocation(),Enemy->GetActorLocation())>1000.f*1000.f)continue;
                PutMagicEffect(Chain,E->GetActorLocation()+FVector(0,0,90),Blue,1.1f);
                UGameplayStatics::ApplyDamage(E,Chained==0?225.f:135.f,GetController(),this,nullptr);
                Chain=E->GetActorLocation()+FVector(0,0,90);
                if(++Chained>=4)break;
            }
        }
        break;
    case EDZSabrinaSpell::Telekinesis:
        if(!Enemy){bSuccessful=false;break;}
        PutMagicEffect(Hands,Enemy->GetActorLocation()+FVector(0,0,70),Violet,1.3f);
        Enemy->LaunchCharacter((Enemy->GetActorLocation()-GetActorLocation()).GetSafeNormal()*1400.f+FVector(0,0,620),true,true);
        UGameplayStatics::ApplyDamage(Enemy,105.f,GetController(),this,nullptr);
        break;
    case EDZSabrinaSpell::Healing:
        if(!Player || Player->GetHealth()>=Player->GetMaxHealth()){bSuccessful=false;break;}
        Player->RestoreMagicHealth(64.f);
        PutMagicEffect(Hands,Player->GetActorLocation()+FVector(0,0,70),Gold,1.3f);
        break;
    case EDZSabrinaSpell::Protection:
        if(!Player){bSuccessful=false;break;}
        Player->GrantWitchShield(15.f);
        PutMagicEffect(Hands,Player->GetActorLocation()+FVector(0,0,75),Blue,2.f);
        break;
    case EDZSabrinaSpell::Chronostasis:
        {
            TArray<AActor*> Enemies; UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
            for(AActor* A:Enemies) if(AHorrorEnemy* E=Cast<AHorrorEnemy>(A))
                if(!E->IsDead() && FVector::DistSquared(GetActorLocation(),E->GetActorLocation())<2100.f*2100.f) E->ApplyTimeSnare(7.f);
            PutMagicEffect(Hands,Hands,Blue,3.f);
        }
        break;
    case EDZSabrinaSpell::Exorcism:
        if(!Target){bSuccessful=false;break;}
        PutMagicEffect(Hands,Target->GetActorLocation()+FVector(0,0,70),Gold,2.f);
        UGameplayStatics::ApplyDamage(Target,Cast<AHorrorSpawner>(Target)?525.f:285.f,GetController(),this,nullptr);
        break;
    case EDZSabrinaSpell::WitchSight:
    case EDZSabrinaSpell::AstralProjection:
        if(!Nest){bSuccessful=false;break;}
        PutMagicEffect(Hands,Nest->GetActorLocation()+FVector(0,0,150),Violet,1.4f);
        MagicStatus=FString::Printf(TEXT("Sabrina našla hnízdo: %.0f metrů od nás."),FVector::Dist(GetActorLocation(),Nest->GetActorLocation())/100.f);
        break;
    case EDZSabrinaSpell::Teleportation:
        SummonNearPlayer();
        break;
    case EDZSabrinaSpell::Levitation:
        FlySeconds=10.f;
        PutMagicEffect(Hands,Hands+FVector(0,0,240),Violet,2.f);
        break;
    case EDZSabrinaSpell::Illusion:
        {
            const FVector Decoy=GetActorLocation()+GetActorForwardVector()*760.f+FVector(0,0,80);
            PutMagicEffect(Hands,Decoy,Violet,2.5f);
            TArray<AActor*> Enemies; UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
            for(AActor* A:Enemies) if(AHorrorEnemy* E=Cast<AHorrorEnemy>(A))
                if(!E->IsDead() && FVector::DistSquared(GetActorLocation(),E->GetActorLocation())<1800.f*1800.f) E->ApplyIllusion(Decoy,9.f);
        }
        break;
    case EDZSabrinaSpell::Resurrection:
        // Automatic last-chance recovery from a fatal attack is the main resurrection mechanic.
        if(!Player || Player->GetHealth()>40.f || ReviveCooldown>0.f){bSuccessful=false;break;}
        Player->RestoreMagicHealth(55.f);
        Player->GrantWitchShield(7.f);
        ReviveCooldown=160.f;
        PutMagicEffect(Hands,Player->GetActorLocation()+FVector(0,0,80),Gold,2.5f);
        break;
    case EDZSabrinaSpell::Weather:
        {
            // Sabrina can physically calm a tornado / supernatural storm for 95 seconds.
            if(ADZWeatherDirector* Weather=Cast<ADZWeatherDirector>(
                UGameplayStatics::GetActorOfClass(this,ADZWeatherDirector::StaticClass())))
            {
                if(Weather->CalmStormByMagic())
                {
                    PutMagicEffect(Hands,GetActorLocation()+FVector(0,0,3000),Blue,3.4f);
                    break;
                }
            }
            TArray<AActor*> Enemies; UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
            int32 Count=0;
            for(AActor* A:Enemies)
            {
                AHorrorEnemy* E=Cast<AHorrorEnemy>(A);
                if(!E || E->IsDead() || FVector::DistSquared(GetActorLocation(),E->GetActorLocation())>2600.f*2600.f) continue;
                PutMagicEffect(E->GetActorLocation()+FVector(0,0,2200),E->GetActorLocation()+FVector(0,0,50),Blue,1.3f);
                UGameplayStatics::ApplyDamage(E,175.f,GetController(),this,nullptr);
                if(++Count>=7)break;
            }
            if(Count==0)bSuccessful=false;
        }
        break;
    case EDZSabrinaSpell::Ritual:
        {
            AActor* Boss=Nest;
            if(AHorrorCore* Core=Cast<AHorrorCore>(UGameplayStatics::GetActorOfClass(this,AHorrorCore::StaticClass())))
                if(Core->IsVulnerable() && FVector::DistSquared(GetActorLocation(),Core->GetActorLocation())<5000.f*5000.f)Boss=Core;
            if(!Boss){bSuccessful=false;break;}
            PutMagicEffect(Hands,Boss->GetActorLocation()+FVector(0,0,170),Fire,4.f);
            UGameplayStatics::ApplyDamage(Boss,850.f,GetController(),this,nullptr);
        }
        break;
    default: bSuccessful=false; break;
    }
    if(!bSuccessful)
    {
        if(bManual) {MagicStatus=TEXT("Sabrina: Pro tohle kouzlo tu teď není vhodný cíl.");MagicNoticeSeconds=4.f;}
        return false;
    }
    Magic=FMath::Max(0.f,Magic-Costs[Index]);
    SpellCooldown=Length;
    if (bValidatedSkeletalAnimation && CinematicCast)
    {
        // Play a one-shot gesture; locomotion resumes automatically.
        CinematicCastTimeLeft=1.05f;
        GetMesh()->PlayAnimation(CinematicCast,false);
    }
    if(Spell!=EDZSabrinaSpell::WitchSight && Spell!=EDZSabrinaSpell::AstralProjection)
        MagicStatus=FString::Printf(TEXT("Sabrina seslala: %s"),SpellNames[Index]);
    MagicNoticeSeconds=5.f;
    return true;
}

float ADZSabrinaCompanion::TakeDamage(float Damage,FDamageEvent const& Event,AController* EventInstigator,AActor* Causer)
{
    if(!bAvailable || Damage<=0.f) return 0.f;
    float Result=Super::TakeDamage(Damage,Event,EventInstigator,Causer);
    Health-=Result;
    if(Health<=0.f)
    {
        Health=0.f;
        bAvailable=false;
        StunnedSeconds=26.f;
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
        MagicStatus=TEXT("Sabrina se léčí v astrální sféře (26 s).");
        MagicNoticeSeconds=5.f;
    }
    return Result;
}
