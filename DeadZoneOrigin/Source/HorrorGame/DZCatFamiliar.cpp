#include "DZCatFamiliar.h"
#include "HorrorPlayer.h"
#include "HorrorEnemy.h"
#include "DZVehicle.h"
#include "DZSabrinaMagicFX.h"
#include "DeadZoneVisuals.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Materials/MaterialInstanceDynamic.h"

ADZCatFamiliar::ADZCatFamiliar()
{
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->SetCapsuleSize(17.f,27.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
    GetCharacterMovement()->bRunPhysicsWithNoController=true;
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,720,0);
    GetCharacterMovement()->MaxWalkSpeed=780.f;
    GetCharacterMovement()->MaxStepHeight=30.f;
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetVisibility(false);
    ArtRoot=CreateDefaultSubobject<USceneComponent>(TEXT("CatArt"));
    ArtRoot->SetupAttachment(GetCapsuleComponent());
    ArtRoot->SetRelativeLocation(FVector(0,0,-27));
}
UStaticMeshComponent* ADZCatFamiliar::Piece(const TCHAR* Label,const TCHAR* Shape,FVector Position,FVector Scale,FRotator Rotation,FLinearColor Color)
{
    auto* Part=NewObject<UStaticMeshComponent>(this, FName(Label));
    if(!Part) return nullptr;
    Part->SetupAttachment(ArtRoot);
    Part->SetStaticMesh(DeadZoneVisuals::Shape(Shape));
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeLocation(Position);
    Part->SetRelativeScale3D(Scale);
    Part->SetRelativeRotation(Rotation);
    Part->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,Color));
    AddInstanceComponent(Part);
    Part->RegisterComponent();
    Pieces.Add(Part);
    return Part;
}
void ADZCatFamiliar::BuildFallback()
{
    const FLinearColor Fur(.018f,.022f,.028f), Inner(.09f,.055f,.065f), Eye(.65f,.47f,.09f), Pupil(.008f,.009f,.01f);
    Piece(TEXT("Body"),TEXT("Sphere"),FVector(-4,0,24),FVector(.52,.22,.28),FRotator::ZeroRotator,Fur);
    Piece(TEXT("Chest"),TEXT("Sphere"),FVector(15,0,25),FVector(.23,.23,.30),FRotator::ZeroRotator,Fur);
    Piece(TEXT("Head"),TEXT("Sphere"),FVector(29,0,36),FVector(.25,.23,.22),FRotator::ZeroRotator,Fur);
    Piece(TEXT("Muzzle"),TEXT("Sphere"),FVector(40,0,32),FVector(.13,.15,.10),FRotator::ZeroRotator,Fur);
    for(int32 Side : {-1,1})
    {
        const float Y=static_cast<float>(Side);
        Piece(Side<0?TEXT("EarL"):TEXT("EarR"),TEXT("Cone"),FVector(26,Y*8,49),FVector(.11,.10,.15),FRotator(0,0,Y*15),Fur);
        Piece(Side<0?TEXT("InnerEarL"):TEXT("InnerEarR"),TEXT("Cone"),FVector(28,Y*8,49),FVector(.065,.065,.09),FRotator(0,0,Y*15),Inner);
        Piece(Side<0?TEXT("EyeL"):TEXT("EyeR"),TEXT("Sphere"),FVector(39,Y*7,38),FVector(.055,.058,.052),FRotator::ZeroRotator,Eye);
        Piece(Side<0?TEXT("PupilL"):TEXT("PupilR"),TEXT("Sphere"),FVector(41,Y*7,38),FVector(.025,.018,.045),FRotator::ZeroRotator,Pupil);
        Paws.Add(Piece(Side<0?TEXT("FrontL"):TEXT("FrontR"),TEXT("Sphere"),FVector(16,Y*7,12),FVector(.085,.075,.22),FRotator::ZeroRotator,Fur));
        Paws.Add(Piece(Side<0?TEXT("BackL"):TEXT("BackR"),TEXT("Sphere"),FVector(-21,Y*7,12),FVector(.11,.09,.22),FRotator(12,0,0),Fur));
    }
    Tail=Piece(TEXT("Tail"),TEXT("Sphere"),FVector(-38,0,31),FVector(.40,.075,.075),FRotator(-26,0,0),Fur);
}
void ADZCatFamiliar::BeginPlay()
{
    Super::BeginPlay();
    USkeletalMesh* Rig=CatRig.IsNull()?LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Production/Characters/Familiar/SK_Familiar.SK_Familiar")):CatRig.LoadSynchronous();
    Idle=CatIdle.IsNull()?LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Production/Characters/Familiar/A_FamiliarIdle.A_FamiliarIdle")):CatIdle.LoadSynchronous();
    Walk=CatWalk.IsNull()?LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Production/Characters/Familiar/A_FamiliarWalk.A_FamiliarWalk")):CatWalk.LoadSynchronous();
    bRigged=Rig && Rig->GetSkeleton() && Idle && Walk && Idle->GetSkeleton()==Rig->GetSkeleton() && Walk->GetSkeleton()==Rig->GetSkeleton();
    if(bRigged)
    {
        GetMesh()->SetSkeletalMeshAsset(Rig);
        GetMesh()->SetRelativeLocation(FVector(0,0,-27));
        GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
        GetMesh()->SetVisibility(true);
        GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        GetMesh()->PlayAnimation(Idle,true);
    }
    else BuildFallback();
    LastPosition=GetActorLocation();
}
AHorrorPlayer* ADZCatFamiliar::FindPlayer() const
{
    APawn* Controlled=UGameplayStatics::GetPlayerPawn(this,0);
    if(auto* Player=Cast<AHorrorPlayer>(Controlled)) return Player;
    if(auto* Vehicle=Cast<ADZVehicle>(Controlled)) return Vehicle->GetDriver();
    return nullptr;
}
FString ADZCatFamiliar::GetStatus() const
{
    if(bRiding) return TEXT("V bezpečí ve vozidle");
    if(NoticeClock>0.f) return Notice;
    return bFollowing?TEXT("Následuje"):TEXT("Čeká na místě");
}
void ADZCatFamiliar::ToggleFollow()
{
    bFollowing=!bFollowing;
    PathPoints.Reset();
    if(!bFollowing) GetCharacterMovement()->StopMovementImmediately();
}
bool ADZCatFamiliar::Recall(AHorrorPlayer* Player)
{
    if(!Player || Player->IsDead() || Player->IsHidden() || !GetWorld()) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(FamiliarGround),false,this);
    Params.AddIgnoredActor(Player);
    const FVector Origin=Player->GetActorLocation();
    for(int32 Side : {1,-1,0})
    {
        const FVector Goal=Origin-Player->GetActorForwardVector()*170.f+Player->GetActorRightVector()*(Side*115.f);
        FHitResult Ground;
        if(!GetWorld()->LineTraceSingleByChannel(Ground,Goal+FVector(0,0,70),Goal-FVector(0,0,2500),ECC_Visibility,Params) || Ground.ImpactNormal.Z<.55f) continue;
        const FVector At=Ground.ImpactPoint+FVector(0,0,29.f);
        if(GetWorld()->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(17,27),Params)) continue;
        if(TeleportTo(At,Player->GetActorRotation()))
        {
            bFollowing=true;
            bRiding=false;
            SetActorHiddenInGame(false);
            SetActorEnableCollision(true);
            GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            GetCharacterMovement()->StopMovementImmediately();
            PathPoints.Reset(); StuckClock=0.f;
            return true;
        }
    }
    return false;
}
void ADZCatFamiliar::Tick(float Dt)
{
    Super::Tick(Dt);
    AHorrorPlayer* Player=FindPlayer();
    if(!Player || Player->IsDead()) return;
    if(Player->IsHidden())
    {
        if(!bRiding){bRiding=true; SetActorHiddenInGame(true); SetActorEnableCollision(false); GetCharacterMovement()->DisableMovement();}
        return;
    }
    if(bRiding && !Recall(Player)) return;
    AidCooldown=FMath::Max(0.f,AidCooldown-Dt);
    NoticeClock=FMath::Max(0.f,NoticeClock-Dt);
    const FVector ToPlayer=Player->GetActorLocation()-GetActorLocation();
    const float Distance=ToPlayer.Size2D();
    if(bFollowing && Distance>9000.f) Recall(Player);
    else if(bFollowing && Distance>160.f)
    {
        PathClock-=Dt;
        if(PathClock<=0.f)
        {
            PathClock=.85f; PathPoints.Reset();
            if(UNavigationPath* Path=UNavigationSystemV1::FindPathToLocationSynchronously(this,GetActorLocation(),Player->GetActorLocation(),this))
                if(Path->IsValid() && !Path->IsPartial()) PathPoints=Path->PathPoints;
            if(FVector::Dist2D(LastPosition,GetActorLocation())<25.f && Distance>450.f) StuckClock+=.85f;
            else StuckClock=0.f;
            LastPosition=GetActorLocation();
            if(StuckClock>5.f && Distance>850.f) Recall(Player);
        }
        while(PathPoints.Num() && FVector::Dist2D(GetActorLocation(),PathPoints[0])<65.f) PathPoints.RemoveAt(0);
        const FVector Goal=PathPoints.Num()?PathPoints[0]:Player->GetActorLocation();
        const FVector Direction=(Goal-GetActorLocation()).GetSafeNormal2D();
        GetCharacterMovement()->MaxWalkSpeed=FMath::Clamp(static_cast<float>(Player->GetVelocity().Size2D())+220.f,480.f,1300.f);
        AddMovementInput(Direction,1.f,true);
    }
    else GetCharacterMovement()->StopMovementImmediately();
    const float Speed=GetVelocity().Size2D();
    if(bRigged)
    {
        const bool Moving=Speed>40.f;
        if(Moving!=bWalking){bWalking=Moving; GetMesh()->PlayAnimation(Moving?Walk.Get():Idle.Get(),true);}
        GetMesh()->SetPlayRate(Moving?FMath::Clamp(Speed/350.f,.65f,3.f):1.f);
    }
    else
    {
        Motion+=Dt*(Speed>40.f?FMath::Clamp(Speed/32.f,5.f,27.f):2.f);
        for(int32 I=0;I<Paws.Num();++I) if(Paws[I]) Paws[I]->SetRelativeRotation(FRotator(FMath::Sin(Motion+(I==0||I==3?0.f:PI))*FMath::Clamp(Speed/12.f,0.f,32.f),0,0));
        if(Tail) Tail->SetRelativeRotation(FRotator(-26.f,FMath::Sin(Motion*.4f)*22.f,0));
    }
    ScanClock-=Dt;
    if(ScanClock>0.f) return;
    ScanClock=1.f;
    if(Distance>2200.f) return;
    TArray<AActor*> Enemies;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
    for(AActor* Actor : Enemies)
    {
        auto* Enemy=Cast<AHorrorEnemy>(Actor);
        if(Enemy && !Enemy->IsDead() && FVector::DistSquared(Enemy->GetActorLocation(),Player->GetActorLocation())<2000.f*2000.f)
        {
            Notice=TEXT("Pozor! Nákaza v okolí."); NoticeClock=3.f; break;
        }
    }
    if(AidCooldown<=0.f && Player->GetHealth()<40.f)
    {
        Player->GrantWitchShield(6.f);
        Player->RestoreMagicHealth(18.f);
        AidCooldown=45.f;
        Notice=TEXT("Ochranné pouto aktivováno"); NoticeClock=5.f;
        if(auto* FX=GetWorld()->SpawnActor<ADZSabrinaMagicFX>(GetActorLocation()+FVector(0,0,20),FRotator::ZeroRotator))
            FX->SetupSpell(Player->GetActorLocation(),FLinearColor(.35f,.7f,1.f),1.2f);
    }
}
