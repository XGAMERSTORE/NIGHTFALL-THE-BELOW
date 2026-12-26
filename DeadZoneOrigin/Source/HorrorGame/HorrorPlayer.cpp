#include "HorrorPlayer.h"
#include "DZStoryDirector.h"
#include "HorrorWorldDirector.h"
#include "DZWeatherDirector.h"
#include "HorrorPulse.h"
#include "DeadZoneVisuals.h"
#include "DZDefense.h"
#include "DZVehicle.h"
#include "DZAdultCompanion.h"
#include "DZCatFamiliar.h"
#include "DZLootContainer.h"
#include "DZGarage.h"
#include "DZHingedPanel.h"
#include "DeadZoneSaveGame.h"
#include "HorrorGameMode.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

AHorrorPlayer::AHorrorPlayer()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCharacterMovement()->MaxWalkSpeed = 660.f;
    GetCharacterMovement()->JumpZVelocity = 710.f;
    GetCharacterMovement()->AirControl = .5f;
    bUseControllerRotationYaw = true;
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("ThirdPersonCameraBoom"));
    CameraBoom->SetupAttachment(GetCapsuleComponent());
    CameraBoom->SetRelativeLocation(FVector(0,0,57));
    CameraBoom->TargetArmLength = 290.f;
    CameraBoom->SocketOffset = FVector(0,58,12);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->ProbeSize = 14.f;
    CameraBoom->bEnableCameraLag=true;
    CameraBoom->CameraLagSpeed=18.f;
    CameraBoom->CameraLagMaxDistance=45.f;
    CameraBoom->bUseCameraLagSubstepping=true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("PlayerCamera"));
    Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;
    Camera->SetFieldOfView(78.f);
    // High-detail player model, built from independently animated parts.
    AvatarTorso = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurvivorTorso"));
    AvatarHead  = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurvivorHead"));
    AvatarArmL  = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurvivorArmL"));
    AvatarArmR  = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurvivorArmR"));
    AvatarLegL  = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurvivorLegL"));
    AvatarLegR  = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurvivorLegR"));
    for (UStaticMeshComponent* Part : {AvatarTorso, AvatarHead, AvatarArmL, AvatarArmR, AvatarLegL, AvatarLegR})
    {
        Part->SetupAttachment(GetCapsuleComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(true);
    }
    AvatarTorso->SetRelativeLocation(FVector(0,0,4));
    AvatarHead->SetRelativeLocation(FVector(0,0,72));
    AvatarArmL->SetRelativeLocation(FVector(1,-31,32));
    AvatarArmR->SetRelativeLocation(FVector(1, 31,32));
    AvatarLegL->SetRelativeLocation(FVector(0,-15,-10));
    AvatarLegR->SetRelativeLocation(FVector(0, 15,-10));
    Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
    Flashlight->SetupAttachment(Camera);
    Flashlight->SetRelativeLocation(FVector(17,20,-12));
    Flashlight->SetIntensity(8500.f);
    Flashlight->SetAttenuationRadius(8000.f);
    Flashlight->SetInnerConeAngle(11.f);
    Flashlight->SetOuterConeAngle(27.f);
    Flashlight->SetLightColor(FLinearColor(.72f,.86f,1.f));
    MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
    MuzzleFlash->SetupAttachment(Camera);
    MuzzleFlash->SetRelativeLocation(FVector(100,34,-25));
    MuzzleFlash->SetIntensity(0.f);
    MuzzleFlash->SetAttenuationRadius(900.f);
    MuzzleFlash->SetLightColor(FLinearColor(1.f,.50f,.10f));
    Rifle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rifle3D"));
    Rifle->SetupAttachment(GetCapsuleComponent());
    Rifle->SetRelativeScale3D(FVector(1.f));
    Rifle->SetRelativeLocation(FVector(34,30,22));
    Rifle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ArmorVestVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WearableBallisticVest"));
    ArmorHelmetVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WearableBallisticHelmet"));
    BackpackVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WearableBackpack"));
    for(UStaticMeshComponent* Gear : {ArmorVestVisual.Get(),ArmorHelmetVisual.Get(),BackpackVisual.Get()})
    {
        Gear->SetupAttachment(GetCapsuleComponent());
        Gear->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Gear->SetVisibility(false);
        Gear->SetCastShadow(true);
    }
    ArmorVestVisual->SetRelativeLocation(FVector(11,0,20));
    ArmorVestVisual->SetRelativeScale3D(FVector(.38f,.37f,.48f));
    ArmorHelmetVisual->SetRelativeLocation(FVector(0,0,88));
    ArmorHelmetVisual->SetRelativeScale3D(FVector(.20f,.20f,.12f));
    BackpackVisual->SetRelativeLocation(FVector(-32,0,19));
    BackpackVisual->SetRelativeScale3D(FVector(.26f,.34f,.48f));
    GliderLeft=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GliderWingLeft"));
    GliderRight=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GliderWingRight"));
    for(UStaticMeshComponent* Wing : {GliderLeft.Get(),GliderRight.Get()})
    {
        Wing->SetupAttachment(GetCapsuleComponent());
        Wing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wing->SetVisibility(false);
    }
}
void AHorrorPlayer::BeginPlay()
{
    Super::BeginPlay();
    Health=MaxHealth;
    LoadProgress();
    ApplyAvatarAppearance();
    bThirdPerson=false;
    TogglePerspective(); // begin in third-person view, with a clear survivor silhouette
    if (APlayerController* PC=Cast<APlayerController>(Controller))
    {
        PC->bShowMouseCursor=false;
        PC->SetInputMode(FInputModeGameOnly());
    }
}
void AHorrorPlayer::Tick(float Dt)
{
    Super::Tick(Dt);
    AnimateAvatar(Dt);
    UpdateD8PlayerAnimation(Dt);
    LootMessageTime=FMath::Max(0.f,LootMessageTime-Dt);
    AutoSaveClock+=Dt;
    if(AutoSaveClock>=45.f && !bDead && !bPrivateMomentPlaying)
    { AutoSaveClock=0.f; SaveProgress(); }
    if(bReloading)
    {
        ReloadTimeLeft=FMath::Max(0.f,ReloadTimeLeft-Dt);
        if(ReloadTimeLeft<=0.f) FinishReload();
    }
    MatureMessageSeconds=FMath::Max(0.f,MatureMessageSeconds-Dt);
    PrivateConsentWindow=FMath::Max(0.f,PrivateConsentWindow-Dt);
    if (PrivateConsentWindow<=0.f) bPrivateMomentPending=false;
    if (bUnclothed && !NearbyAdultCompanion())
    {
        bUnclothed=false;
        ApplyAvatarAppearance();
        Rifle->SetVisibility(true);
        ShowMatureMessage(TEXT("Opouštíš úkryt. Taktická výstroj je zpátky."));
    }
    if (bDead || bPrivateMomentPlaying) return;
    TickMagic(Dt);
    DefenseCooldown=FMath::Max(0.f,DefenseCooldown-Dt);
    WitchShieldSeconds=FMath::Max(0.f,WitchShieldSeconds-Dt);
    if (bGliding)
    {
        UCharacterMovementComponent* Move=GetCharacterMovement();
        if (Move->IsMovingOnGround() || bGrappling)
            ToggleGlider();
        else if (Move->MovementMode==MOVE_Falling)
        {
            FVector V=Move->Velocity;
            V.Z=FMath::Max(-470.f,V.Z);
            const FVector Push=GetActorForwardVector()*1150.f*Dt;
            V.X+=Push.X; V.Y+=Push.Y;
            const FVector Horizontal=FVector(V.X,V.Y,0).GetClampedToMaxSize(1850.f);
            Move->Velocity=FVector(Horizontal.X,Horizontal.Y,V.Z);
        }
    }
    FireTimer=FMath::Max(0.f,FireTimer-Dt);
    MuzzleTimer=FMath::Max(0.f,MuzzleTimer-Dt);
    MuzzleFlash->SetIntensity(MuzzleTimer>0.f ? 16000.f : 0.f);
    if (bHoldingFire && FireTimer<=0.f) Fire();
    const float RequestedSpeed = bSprinting && Stamina>0 ? 1120.f : 660.f;
    GetCharacterMovement()->MaxWalkSpeed=RequestedSpeed;
    const bool bActuallySprinting=bSprinting && GetVelocity().Size2D()>150.f && !bGrappling;
    Stamina=FMath::Clamp(Stamina+(bActuallySprinting?-21.f:13.f)*Dt,0.f,100.f);
    if (bGrappling)
    {
        GrappleTime += Dt;
        FVector Delta=GrappleTarget-GetActorLocation();
        if (Delta.Size()<240.f || GrappleTime>5.5f) StopGrapple();
        else GetCharacterMovement()->Velocity=Delta.GetSafeNormal()*2700.f;
    }
}
void AHorrorPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveForward"),this,&AHorrorPlayer::MoveForward);
    Input->BindAxis(TEXT("MoveRight"),this,&AHorrorPlayer::MoveRight);
    Input->BindAxis(TEXT("Turn"),this,&AHorrorPlayer::LookYaw);
    Input->BindAxis(TEXT("LookUp"),this,&AHorrorPlayer::LookPitch);
    Input->BindAction(TEXT("Jump"),IE_Pressed,this,&AHorrorPlayer::StartJump);
    Input->BindAction(TEXT("Jump"),IE_Released,this,&AHorrorPlayer::EndJump);
    Input->BindAction(TEXT("Sprint"),IE_Pressed,this,&AHorrorPlayer::BeginSprint);
    Input->BindAction(TEXT("Sprint"),IE_Released,this,&AHorrorPlayer::EndSprint);
    Input->BindAction(TEXT("Shoot"),IE_Pressed,this,&AHorrorPlayer::BeginShoot);
    Input->BindAction(TEXT("Shoot"),IE_Released,this,&AHorrorPlayer::EndShoot);
    Input->BindAction(TEXT("Reload"),IE_Pressed,this,&AHorrorPlayer::Reload);
    Input->BindAction(TEXT("SelectRifle"),IE_Pressed,this,&AHorrorPlayer::SelectRifle);
    Input->BindAction(TEXT("SelectPistol"),IE_Pressed,this,&AHorrorPlayer::SelectPistol);
    Input->BindAction(TEXT("SearchContainer"),IE_Pressed,this,&AHorrorPlayer::SearchNearby);
    Input->BindAction(TEXT("StoryInteract"),IE_Pressed,this,&AHorrorPlayer::InteractStory);
    Input->BindAction(TEXT("WeatherPreview"),IE_Pressed,this,&AHorrorPlayer::CycleWeatherPreview);
    Input->BindAction(TEXT("TornadoPreview"),IE_Pressed,this,&AHorrorPlayer::SummonTornadoPreview);
#if WITH_EDITOR
    Input->BindAction(TEXT("TownDebugTour"),IE_Pressed,this,&AHorrorPlayer::DebugVisitStoryTowns);
#endif
    Input->BindAction(TEXT("InteractArchitecture"),IE_Pressed,this,&AHorrorPlayer::InteractArchitecture);
    Input->BindAction(TEXT("Inventory"),IE_Pressed,this,&AHorrorPlayer::ToggleInventory);
    Input->BindAction(TEXT("WorldMap"),IE_Pressed,this,&AHorrorPlayer::ToggleWorldMap);
    Input->BindAction(TEXT("EquipArmor"),IE_Pressed,this,&AHorrorPlayer::EquipFoundArmor);
    Input->BindAction(TEXT("ArmorPlate"),IE_Pressed,this,&AHorrorPlayer::ApplyArmorPlate);
    Input->BindAction(TEXT("Grenade"),IE_Pressed,this,&AHorrorPlayer::Grenade);
    Input->BindAction(TEXT("Heal"),IE_Pressed,this,&AHorrorPlayer::Heal);
    Input->BindAction(TEXT("Flashlight"),IE_Pressed,this,&AHorrorPlayer::ToggleFlashlight);
    Input->BindAction(TEXT("Grapple"),IE_Pressed,this,&AHorrorPlayer::Grapple);
    Input->BindAction(TEXT("Restart"),IE_Pressed,this,&AHorrorPlayer::Restart);
    Input->BindAction(TEXT("Perspective"),IE_Pressed,this,&AHorrorPlayer::TogglePerspective);
    Input->BindAction(TEXT("Glider"),IE_Pressed,this,&AHorrorPlayer::ToggleGlider);
    Input->BindAction(TEXT("Interact"),IE_Pressed,this,&AHorrorPlayer::InteractVehicle);
    Input->BindAction(TEXT("DeployTurret"),IE_Pressed,this,&AHorrorPlayer::PlaceTurret);
    Input->BindAction(TEXT("DeployBarricade"),IE_Pressed,this,&AHorrorPlayer::PlaceBarricade);
    Input->BindAction(TEXT("GraphicsEpic"),IE_Pressed,this,&AHorrorPlayer::GraphicsEpic);
    Input->BindAction(TEXT("GraphicsCinematic"),IE_Pressed,this,&AHorrorPlayer::GraphicsCinematic);
    Input->BindAction(TEXT("SabrinaSpellNext"),IE_Pressed,this,&AHorrorPlayer::CycleSabrinaSpell);
    Input->BindAction(TEXT("SabrinaCast"),IE_Pressed,this,&AHorrorPlayer::CommandSabrinaCast);
    Input->BindAction(TEXT("SabrinaFollow"),IE_Pressed,this,&AHorrorPlayer::CommandSabrinaFollow);
    Input->BindAction(TEXT("SabrinaSummon"),IE_Pressed,this,&AHorrorPlayer::CommandSabrinaSummon);
}
void AHorrorPlayer::LookYaw(float V) { if (!bDead && !bPrivateMomentPlaying) AddControllerYawInput(V); }
void AHorrorPlayer::LookPitch(float V) { if (!bDead && !bPrivateMomentPlaying) AddControllerPitchInput(V); }
void AHorrorPlayer::StartJump() { if (!bDead && !bGrappling && !bPrivateMomentPlaying && !bUnclothed) Jump(); }
void AHorrorPlayer::EndJump() { StopJumping(); }
void AHorrorPlayer::MoveForward(float V) { if (!bDead && !bPrivateMomentPlaying && Controller) AddMovementInput(FRotationMatrix(Controller->GetControlRotation()).GetUnitAxis(EAxis::X),V); }
void AHorrorPlayer::MoveRight(float V) { if (!bDead && !bPrivateMomentPlaying && Controller) AddMovementInput(FRotationMatrix(Controller->GetControlRotation()).GetUnitAxis(EAxis::Y),V); }
void AHorrorPlayer::BeginSprint() { bSprinting=true; }
void AHorrorPlayer::EndSprint() { bSprinting=false; }
void AHorrorPlayer::BeginShoot() { bHoldingFire=true; if (FireTimer<=0.f) Fire(); }
void AHorrorPlayer::EndShoot() { bHoldingFire=false; }
void AHorrorPlayer::Fire()
{
    if (bDead || bUnclothed || bPrivateMomentPlaying || bInventoryVisible || bReloading || GetAmmo()<=0) return;
    RecoilVisual=1.f;
    if(bPistolSelected) --PistolLoaded;
    else --Ammo;
    FireTimer=bPistolSelected?.33f:.125f;
    MuzzleTimer=.06f;
    const FVector Start=Camera->GetComponentLocation();
    const FVector End=Start+Camera->GetForwardVector()*25000.f;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DeadZoneBullet),true,this);
    if (GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params) && Hit.GetActor())
    {
        UGameplayStatics::ApplyDamage(Hit.GetActor(),bPistolSelected?59.f:73.f,Controller,this,nullptr);
    }
}
void AHorrorPlayer::Reload()
{
    if (bDead || bUnclothed || bPrivateMomentPlaying || bReloading || GetReserveAmmo()<=0 || GetAmmo()>=(bPistolSelected?15:32)) return;
    bHoldingFire=false;
    bReloading=true;
    ReloadTimeLeft=bPistolSelected?1.20f:2.05f;
    ShowLootMessage(bPistolSelected?TEXT("Výměna zásobníku pistole..."):TEXT("Výměna zásobníku pušky..."));
}
void AHorrorPlayer::FinishReload()
{
    if(!bReloading) return;
    bReloading=false;
    ReloadTimeLeft=0.f;
    if(bPistolSelected)
    {
        const int32 N=FMath::Min(15-PistolLoaded,PistolReserve);
        PistolLoaded+=N;
        PistolReserve-=N;
    }
    else
    {
        const int32 N=FMath::Min(32-Ammo,ReserveAmmo);
        Ammo+=N;
        ReserveAmmo-=N;
    }
    SaveProgress();
}
void AHorrorPlayer::SelectRifle()
{
    if(bDead || bUnclothed) return;
    bReloading=false;
    bPistolSelected=false;
    bHoldingFire=false;
    if(UStaticMesh* RifleAsset=DeadZoneVisuals::CharacterMesh(TEXT("Weapon"),TEXT("Rifle")))
    { Rifle->SetStaticMesh(RifleAsset); Rifle->SetRelativeScale3D(FVector(1.f)); }
    else { Rifle->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube"))); Rifle->SetRelativeScale3D(FVector(.75f,.12f,.15f)); }
    ShowLootMessage(TEXT("Vybavena útočná puška. R = dobít."));
}
void AHorrorPlayer::SelectPistol()
{
    if(bDead || bUnclothed) return;
    bReloading=false;
    bPistolSelected=true;
    bHoldingFire=false;
    if(UStaticMesh* PistolAsset=DeadZoneVisuals::CharacterMesh(TEXT("Weapon"),TEXT("Pistol")))
    { Rifle->SetStaticMesh(PistolAsset); Rifle->SetRelativeScale3D(FVector(1.f)); }
    else { Rifle->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube"))); Rifle->SetRelativeScale3D(FVector(.36f,.12f,.21f)); }
    ShowLootMessage(TEXT("Vybavena pistole 9 mm. R = dobít."));
}
void AHorrorPlayer::Grenade()
{
    if (bDead || bUnclothed || bPrivateMomentPlaying || Grenades<=0) return;
    --Grenades;
    SaveProgress();
    const FVector Start=Camera->GetComponentLocation();
    const FVector End=Start+Camera->GetForwardVector()*8500.f;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DeadZoneGrenade),true,this);
    FVector Explosion=GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params)?Hit.ImpactPoint:End;
    TArray<AActor*> Ignore; Ignore.Add(this);
    UGameplayStatics::ApplyRadialDamage(this,610.f,Explosion,1300.f,nullptr,Ignore,this,Controller,true);
    if (AHorrorPulse* Pulse=GetWorld()->SpawnActor<AHorrorPulse>(Explosion+FVector(0,0,60),FRotator::ZeroRotator)) Pulse->SetBlastColor(FLinearColor(1.f,.23f,.05f));
}
void AHorrorPlayer::Heal() { if (bDead || Medkits<=0 || Health>=MaxHealth) return; --Medkits; Health=FMath::Min(MaxHealth,Health+60.f); SaveProgress(); }
void AHorrorPlayer::ToggleFlashlight() { Flashlight->SetVisibility(!Flashlight->IsVisible()); }
void AHorrorPlayer::Grapple()
{
    if (bDead || bGrappling || bPrivateMomentPlaying || bUnclothed) return;
    FVector Start=Camera->GetComponentLocation();
    FVector End=Start+Camera->GetForwardVector()*18000.f;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DeadZoneGrapple),true,this);
    if (GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params))
    {
        GrappleTarget=Hit.ImpactPoint;
        GrappleTime=0.f;
        bGrappling=true;
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    }
}
void AHorrorPlayer::StopGrapple() { bGrappling=false; GetCharacterMovement()->SetMovementMode(MOVE_Falling); }
void AHorrorPlayer::ActivateGlider()
{
    if (bDead || bGrappling || bUnclothed || bPrivateMomentPlaying || GetCharacterMovement()->MovementMode!=MOVE_Falling) return;
    bGliding=true;
    GetCharacterMovement()->GravityScale=.20f;
    GetCharacterMovement()->AirControl=.90f;
    GliderLeft->SetVisibility(bThirdPerson);
    GliderRight->SetVisibility(bThirdPerson);
}
void AHorrorPlayer::ToggleGlider()
{
    if (!bGliding) { ActivateGlider(); return; }
    bGliding=false;
    GetCharacterMovement()->GravityScale=1.f;
    GetCharacterMovement()->AirControl=.5f;
    GliderLeft->SetVisibility(false);
    GliderRight->SetVisibility(false);
}
void AHorrorPlayer::PrepareForVehicle()
{
    bHoldingFire=false;
    bSprinting=false;
    if(bGliding) ToggleGlider();
    if(bGrappling) StopGrapple();
}
void AHorrorPlayer::InteractVehicle()
{
    if(bDead || !Controller) return;
    TArray<AActor*> Vehicles;
    UGameplayStatics::GetAllActorsOfClass(this,ADZVehicle::StaticClass(),Vehicles);
    ADZVehicle* Nearest=nullptr;
    float BestSq=900.f*900.f;
    for (AActor* Candidate:Vehicles)
    {
        ADZVehicle* Car=Cast<ADZVehicle>(Candidate);
        if(!Car || Car->GetHealth()<=0.f || Car->GetDriver()) continue;
        const float Dist=FVector::DistSquared(GetActorLocation(),Car->GetActorLocation());
        if (Dist<BestSq) { BestSq=Dist; Nearest=Car; }
    }
    if(Nearest)
    {
        if (bGliding) ToggleGlider();
        if (bGrappling) StopGrapple();
        Nearest->Enter(this);
    }
}
void AHorrorPlayer::PlaceTurret() { PlaceDefense(true); }
void AHorrorPlayer::PlaceBarricade() { PlaceDefense(false); }
bool AHorrorPlayer::PlaceDefense(bool bTurret)
{
    if (bDead || bGliding || bGrappling || bUnclothed || bPrivateMomentPlaying || DefenseCooldown>0.f || (bTurret?TurretKits:BarrierKits)<=0) return false;
    const FVector Location=GetActorLocation()+GetActorForwardVector()*550.f;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DZDeployDefense),false,this);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Location+FVector(0,0,650),Location-FVector(0,0,1500),ECC_Visibility,Params)) return false;
    const float Height=bTurret?110.f:155.f;
    const FVector SpawnAt=Hit.ImpactPoint+FVector(0,0,Height);
    if(FMath::Abs(SpawnAt.Z-GetActorLocation().Z)>390.f) return false;
    const FRotator Rot(0,GetActorRotation().Yaw+90.f,0);
    const FTransform Transform(Rot,SpawnAt);
    ADZDefense* Defense=GetWorld()->SpawnActorDeferred<ADZDefense>(ADZDefense::StaticClass(),Transform);
    if(!Defense) return false;
    Defense->DefenseType=bTurret?EDZDefenseType::AutoTurret:EDZDefenseType::Barricade;
    UGameplayStatics::FinishSpawningActor(Defense,Transform);
    if(bTurret) --TurretKits; else --BarrierKits;
    DefenseCooldown=.75f;
    SaveProgress();
    return true;
}
float AHorrorPlayer::TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer)
{
    if (bDead || Damage<=0) return 0;
    // Sabrina's ward absorbs 75% incoming damage; a rare fatal blow can trigger resurrection.
    const float Incoming=WitchShieldSeconds>0.f ? Damage*.25f : Damage;
    // Wearable armor absorbs damage and degrades. Armor plating restores its condition.
    const float VestAbsorb=VestTier>0 && VestCondition>0.f && !bUnclothed ? FMath::Min(.16f*VestTier, .52f) : 0.f;
    const float HelmetAbsorb=HelmetTier>0 && HelmetCondition>0.f && !bUnclothed ? .045f*HelmetTier : 0.f;
    const float Reduction=FMath::Clamp(VestAbsorb+HelmetAbsorb,0.f,.68f);
    const float Absorbed=Incoming*Reduction;
    VestCondition=FMath::Max(0.f,VestCondition-Absorbed*.86f);
    HelmetCondition=FMath::Max(0.f,HelmetCondition-Absorbed*.24f);
    float Applied=Super::TakeDamage(Incoming-Absorbed,Event,EventInstigator,Causer);
    Health=FMath::Clamp(Health-Applied,0.f,MaxHealth);
    if (Health<=0)
    {
        bDead=true;
        bHoldingFire=false;
        if (bGrappling) StopGrapple();
        if (bGliding) ToggleGlider();
        GetCharacterMovement()->DisableMovement();
    }
    return Applied;
}
void AHorrorPlayer::RestoreMagicHealth(float Amount)
{
    if(!bDead && Amount>0.f) Health=FMath::Clamp(Health+Amount,0.f,MaxHealth);
}
void AHorrorPlayer::GrantWitchShield(float Seconds)
{
    if (!bDead) WitchShieldSeconds=FMath::Max(WitchShieldSeconds,FMath::Clamp(Seconds,0.f,22.f));
}
void AHorrorPlayer::AddSupplies()
{
    Grenades=FMath::Min(15,Grenades+2);
    Medkits=FMath::Min(12,Medkits+1);
    ReserveAmmo+=90;
    Credits+=340;
    TurretKits=FMath::Min(12,TurretKits+1);
    BarrierKits=FMath::Min(16,BarrierKits+2);
    ShowLootMessage(TEXT("Hnízdo zničeno: +340 Kč, munice a materiál do obrany!"));
    SaveProgress();
}
void AHorrorPlayer::Restart() { if (bDead) UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry"))); }


ADZAdultCompanion* AHorrorPlayer::NearbyAdultCompanion() const
{
    if (!GetWorld()) return nullptr;
    ADZAdultCompanion* Mara=Cast<ADZAdultCompanion>(UGameplayStatics::GetActorOfClass(this,ADZAdultCompanion::StaticClass()));
    return Mara && FVector::DistSquared(GetActorLocation(),Mara->GetActorLocation())<850.f*850.f ? Mara : nullptr;
}
bool AHorrorPlayer::IsMaraNear() const { return NearbyAdultCompanion()!=nullptr; }
void AHorrorPlayer::ShowMatureMessage(const FString& Message,float Seconds)
{
    MatureStoryMessage=Message;
    MatureMessageSeconds=Seconds;
}
void AHorrorPlayer::ToggleMatureStory()
{
    if (bDead || bPrivateMomentPlaying) return;
    bMatureStoryEnabled=!bMatureStoryEnabled;
    bPrivateMomentPending=false;
    PrivateConsentWindow=0.f;
    if (!bMatureStoryEnabled && bUnclothed)
    {
        bUnclothed=false;
        ApplyAvatarAppearance();
        Rifle->SetVisibility(true);
    }
    ShowMatureMessage(bMatureStoryEnabled
        ? TEXT("Volitelný režim 18+ zapnut. Obsahuje neexplicitní nahotu a intimitu pouze mezi dospělými.")
        : TEXT("Režim 18+ vypnut. Intimita a nahota jsou skryté."),8.f);
}
void AHorrorPlayer::TalkToMara()
{
    if (bDead || bPrivateMomentPlaying) return;
    ADZAdultCompanion* Mara=NearbyAdultCompanion();
    if (!Mara) { ShowMatureMessage(TEXT("Mara není poblíž. Vrať se do úkrytu u startu.")); return; }
    AHorrorGameMode* Mode=Cast<AHorrorGameMode>(UGameplayStatics::GetGameMode(this));
    const int32 Progress=Mode ? Mode->SpawnersTotal-Mode->SpawnersRemaining : 0;
    ShowMatureMessage(Mara->Talk(Progress),8.f);
}
void AHorrorPlayer::RequestPrivateMoment()
{
    if (bDead || bPrivateMomentPlaying) return;
    if (!bMatureStoryEnabled) { ShowMatureMessage(TEXT("Nejdřív zapni volitelný režim 18+ klávesou F10.")); return; }
    ADZAdultCompanion* Mara=NearbyAdultCompanion();
    if (!Mara) { ShowMatureMessage(TEXT("Soukromý večer je možný pouze v úkrytu s Marou.")); return; }
    if (!Mara->CanOfferPrivateMoment())
    {
        ShowMatureMessage(TEXT("Mara: Zatím raději zůstaňme u rozhovoru. Poznej mě přes N a osvoboď okolí."),8.f);
        return;
    }
    if (!bPrivateMomentPending || PrivateConsentWindow<=0.f)
    {
        bPrivateMomentPending=true;
        PrivateConsentWindow=12.f;
        ShowMatureMessage(TEXT("Mara: Chci s tebou chvíli o samotě. Jen pokud chceš taky. P = potvrdit, jinak nech být."),10.f);
        return;
    }
    // Adult companion has voluntarily offered the moment, player explicitly confirms it.
    bPrivateMomentPending=false;
    PrivateConsentWindow=0.f;
    if (bGliding) ToggleGlider();
    if (bGrappling) StopGrapple();
    bHoldingFire=false;
    bPrivateMomentPlaying=true;
    GetCharacterMovement()->StopMovementImmediately();
    ShowMatureMessage(TEXT("Soukromý večer. Scéna probíhá mimo záběr."),8.f);
    if (APlayerController* PC=Cast<APlayerController>(GetController()))
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f,1.f,1.15f,FLinearColor::Black,false,true);
    GetWorldTimerManager().SetTimer(PrivateMomentTimer,this,&AHorrorPlayer::FinishPrivateMoment,5.f,false);
}
void AHorrorPlayer::FinishPrivateMoment()
{
    bPrivateMomentPlaying=false;
    if (APlayerController* PC=Cast<APlayerController>(GetController()))
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1.f,0.f,1.5f,FLinearColor::Black,false,false);
    ShowMatureMessage(TEXT("Mara: Jsem ráda, že jsme spolu mohli být. Bez dalších očekávání."),8.f);
}
void AHorrorPlayer::ToggleUnclothed()
{
    if (bDead || bPrivateMomentPlaying) return;
    if (!bMatureStoryEnabled) { ShowMatureMessage(TEXT("Nahota je vypnutá. Volitelný režim 18+ zapneš F10.")); return; }
    if (!NearbyAdultCompanion()) { ShowMatureMessage(TEXT("Převléknout se můžeš jen v soukromí úkrytu.")); return; }
    bUnclothed=!bUnclothed;
    if (bGliding) ToggleGlider();
    if (bGrappling) StopGrapple();
    if (bUnclothed) ApplyUnclothedAppearance();
    else ApplyAvatarAppearance();
    Rifle->SetVisibility(!bUnclothed);
    ShowMatureMessage(bUnclothed
        ? TEXT("Neexplicitní nahá silueta: bez detailní anatomie. [O] opět obléknout.")
        : TEXT("Taktický oblek je zpátky."));
}
void AHorrorPlayer::ApplyUnclothedAppearance()
{
    // Non-graphic, neutral anatomy: no breasts, nipples or genitals; no sexual actions.
    const UStaticMesh* Sphere=DeadZoneVisuals::Shape(TEXT("Sphere"));
    const UStaticMesh* Cube=DeadZoneVisuals::Shape(TEXT("Cube"));
    UMaterialInterface* Skin=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.67f,.46f,.36f));
    struct FPiece { UStaticMeshComponent* Part; const UStaticMesh* Mesh; FVector Scale; };
    const FPiece Parts[]={
        {AvatarTorso,Sphere,FVector(.32f,.27f,.53f)},
        {AvatarHead,Sphere,FVector(.18f)},
        {AvatarArmL,Cube,FVector(.13f,.13f,.60f)},
        {AvatarArmR,Cube,FVector(.13f,.13f,.60f)},
        {AvatarLegL,Cube,FVector(.16f,.15f,.68f)},
        {AvatarLegR,Cube,FVector(.16f,.15f,.68f)}};
    for(const FPiece& P:Parts)
    {
        P.Part->SetStaticMesh(const_cast<UStaticMesh*>(P.Mesh));
        P.Part->SetRelativeScale3D(P.Scale);
        P.Part->SetMaterial(0,Skin);
        P.Part->SetVisibility(P.Part!=AvatarHead || bThirdPerson);
    }
    // If a cinematic skeletal character was configured, hide it while using the private silhouette.
    GetMesh()->SetVisibility(false);
    RefreshGearAppearance();
}

void AHorrorPlayer::ApplyAvatarAppearance()
{
    struct FAvatarPiece { UStaticMeshComponent* Component; const TCHAR* Name; const TCHAR* Proxy; FVector ProxyScale; };
    FAvatarPiece Parts[] = {
        {AvatarTorso,TEXT("Coat"),TEXT("Sphere"),FVector(.3f,.24f,.5f)},
        {AvatarHead,TEXT("Face"),TEXT("Sphere"),FVector(.16f)},
        {AvatarArmL,TEXT("ArmL"),TEXT("Cube"),FVector(.13f,.13f,.6f)},
        {AvatarArmR,TEXT("ArmR"),TEXT("Cube"),FVector(.13f,.13f,.6f)},
        {AvatarLegL,TEXT("LegL"),TEXT("Cube"),FVector(.15f,.14f,.7f)},
        {AvatarLegR,TEXT("LegR"),TEXT("Cube"),FVector(.15f,.14f,.7f)},
    };
    const bool bArtReady=DeadZoneVisuals::CharacterMesh(TEXT("Sabrina"),TEXT("Coat"))!=nullptr;
    for (const FAvatarPiece& P : Parts)
    {
        UStaticMesh* AvatarPartMesh=DeadZoneVisuals::CharacterMesh(TEXT("Sabrina"),P.Name);
        P.Component->SetStaticMesh(AvatarPartMesh?AvatarPartMesh:DeadZoneVisuals::Shape(P.Proxy));
        P.Component->SetRelativeScale3D(AvatarPartMesh?FVector(1.f):P.ProxyScale);
        if (!AvatarPartMesh) P.Component->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,P.Component==AvatarHead?FLinearColor(.65f,.43f,.34f):FLinearColor(.07f,.055f,.11f)));
    }
    UStaticMesh* WeaponMesh=DeadZoneVisuals::CharacterMesh(TEXT("Weapon"),bPistolSelected?TEXT("Pistol"):TEXT("Rifle"));
    Rifle->SetStaticMesh(WeaponMesh?WeaponMesh:DeadZoneVisuals::Shape(TEXT("Cube")));
    Rifle->SetRelativeScale3D(WeaponMesh?FVector(1.f):FVector(.75f,.12f,.15f));
    if (!WeaponMesh) Rifle->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,FLinearColor(.06f,.07f,.065f)));
    // D8: show a real rig only when it has animation; never silently show a T-pose.
    bD8RiggedPlayer=false;
    D8PlayerIdle=nullptr; D8PlayerWalk=nullptr; D8PlayerCurrent=nullptr; D8PlayerCast=nullptr; D15PlayerRun=nullptr;
    USkeletalMesh* Rigged = CinematicSkeletalMesh.IsNull()
        ? LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Production/Characters/SabrinaD13/SK_Sabrina.SK_Sabrina"))
        : CinematicSkeletalMesh.LoadSynchronous();
    if (Rigged && CinematicAnimationBlueprint)
    {
        GetMesh()->SetSkeletalMeshAsset(Rigged);
        GetMesh()->SetRelativeLocation(FVector(0,0,-89));
        GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
        GetMesh()->SetAnimInstanceClass(CinematicAnimationBlueprint);
        GetMesh()->SetVisibility(true);
        bD8RiggedPlayer=true;
    }
    else
    {
        // Try the licensed D15 rig first. Do not select incomplete imports or T-poses.
        const auto TryVisual = [this](const FString& Root, const FString& Prefix, bool bD15)
        {
            const auto AssetPath = [&Root](const FString& Name) { return Root+Name+TEXT(".")+Name; };
            USkeletalMesh* Body=LoadObject<USkeletalMesh>(nullptr,*AssetPath(TEXT("SK_")+Prefix));
            UAnimSequence* Idle=LoadObject<UAnimSequence>(nullptr,*AssetPath(TEXT("A_")+Prefix+TEXT("Idle")));
            UAnimSequence* Walk=LoadObject<UAnimSequence>(nullptr,*AssetPath(TEXT("A_")+Prefix+TEXT("Walk")));
            UAnimSequence* Cast=LoadObject<UAnimSequence>(nullptr,*AssetPath(TEXT("A_")+Prefix+TEXT("Cast")));
            UAnimSequence* Run=bD15 ? LoadObject<UAnimSequence>(nullptr,*AssetPath(TEXT("A_")+Prefix+TEXT("Run"))) : nullptr;
            if(!Body || !Body->GetSkeleton() || !Idle || !Walk ||
                Idle->GetSkeleton()!=Body->GetSkeleton() || Walk->GetSkeleton()!=Body->GetSkeleton()) return false;
            if(bD15 && (!Cast || !Run || Cast->GetSkeleton()!=Body->GetSkeleton() ||
                Run->GetSkeleton()!=Body->GetSkeleton() || Body->GetMaterials().IsEmpty() ||
                !Body->GetMaterials()[0].MaterialInterface ||
                Body->GetMaterials()[0].MaterialInterface->GetName()!=TEXT("M_D15Witch"))) return false;
            GetMesh()->SetSkeletalMeshAsset(Body);
            GetMesh()->SetRelativeLocation(FVector(0,0,-89));
            GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
            GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            GetMesh()->PlayAnimation(Idle,true);
            GetMesh()->SetVisibility(true);
            D8PlayerIdle=Idle; D8PlayerWalk=Walk; D8PlayerCurrent=Idle;
            if(Cast && Cast->GetSkeleton()==Body->GetSkeleton()) D8PlayerCast=Cast;
            D15PlayerRun=Run;
            bD8RiggedPlayer=true;
            UE_LOG(LogTemp,Display,TEXT("PLAYER: %s rig with verified compatible clips"), *Root);
            return true;
        };
        if(!TryVisual(TEXT("/Game/Production/Characters/WitchD15/"),TEXT("Witch"),true) &&
           !TryVisual(TEXT("/Game/Production/Characters/SabrinaD13/"),TEXT("Sabrina"),false) &&
           !TryVisual(TEXT("/Game/Production/Characters/Sabrina/"),TEXT("Sabrina"),false))
            GetMesh()->SetVisibility(false);
    }
    UStaticMesh* WingMesh=DeadZoneVisuals::Shape(TEXT("Cube"));
    const auto WingMaterial=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.035f,.085f,.10f));
    GliderLeft->SetStaticMesh(WingMesh);
    GliderLeft->SetRelativeLocation(FVector(-22,-112,42));
    GliderLeft->SetRelativeScale3D(FVector(1.2f,2.3f,.09f));
    GliderLeft->SetRelativeRotation(FRotator(0,0,-8));
    GliderLeft->SetMaterial(0,WingMaterial);
    GliderRight->SetStaticMesh(WingMesh);
    GliderRight->SetRelativeLocation(FVector(-22,112,42));
    GliderRight->SetRelativeScale3D(FVector(1.2f,2.3f,.09f));
    GliderRight->SetRelativeRotation(FRotator(0,0,8));
    GliderRight->SetMaterial(0,WingMaterial);
    for(UStaticMeshComponent* Part:{AvatarTorso.Get(),AvatarHead.Get(),AvatarArmL.Get(),AvatarArmR.Get(),AvatarLegL.Get(),AvatarLegR.Get()})
        Part->SetVisibility(!bD8RiggedPlayer && (Part!=AvatarHead || bThirdPerson));
    if (bD8RiggedPlayer) GetMesh()->SetOwnerNoSee(!bThirdPerson);
    RefreshGearAppearance();
    if (!bArtReady && !bD8RiggedPlayer)
        UE_LOG(LogTemp,Warning,TEXT("DEAD ZONE: Character meshes not yet imported. Execute Tools/ImportCharactersInUnreal.py in Unreal Editor."));
}
void AHorrorPlayer::TogglePerspective()
{
    bThirdPerson=!bThirdPerson;
    CameraBoom->TargetArmLength=bThirdPerson?320.f:0.f;
    CameraBoom->bEnableCameraLag=bThirdPerson;
    CameraBoom->SocketOffset=bThirdPerson?FVector(0,58,12):FVector::ZeroVector;
    if (GetMesh() && GetMesh()->GetSkeletalMeshAsset()) GetMesh()->SetOwnerNoSee(!bThirdPerson);
    AvatarHead->SetVisibility(bThirdPerson && (bUnclothed || !bD8RiggedPlayer),true);
    GliderLeft->SetVisibility(bGliding && bThirdPerson);
    GliderRight->SetVisibility(bGliding && bThirdPerson);
    RefreshGearAppearance();
    if (bThirdPerson)
    {
        Rifle->AttachToComponent(GetCapsuleComponent(),FAttachmentTransformRules::KeepRelativeTransform);
        Rifle->SetRelativeLocation(FVector(34,30,22));
        Rifle->SetRelativeRotation(FRotator(0,0,0));
    }
    else
    {
        Rifle->AttachToComponent(Camera,FAttachmentTransformRules::KeepRelativeTransform);
        Rifle->SetRelativeLocation(FVector(40,26,-34));
        Rifle->SetRelativeRotation(FRotator(0,0,0));
    }
}
void AHorrorPlayer::UpdateD8PlayerAnimation(float DeltaTime)
{
    if (!bD8RiggedPlayer || bUnclothed || !D8PlayerIdle || !D8PlayerWalk || !GetMesh() || MagicCastTime>0.f) return;
    const float Speed=GetVelocity().Size2D();
    const bool bRun=D15PlayerRun && Speed>380.f;
    UAnimSequence* Next=bRun ? D15PlayerRun.Get() : (Speed>38.f ? D8PlayerWalk.Get() : D8PlayerIdle.Get());
    if (Next!=D8PlayerCurrent)
    {
        GetMesh()->PlayAnimation(Next,true);
        D8PlayerCurrent=Next;
    }
    GetMesh()->SetPlayRate(Speed>38.f ? FMath::Clamp(Speed/(bRun?500.f:220.f),.65f,2.f) : 1.f);
}

void AHorrorPlayer::AnimateAvatar(float Dt)
{
    VisualTime+=Dt;
    RecoilVisual=FMath::FInterpTo(RecoilVisual,0.f,Dt,11.f);
    const FVector Velocity2D(GetVelocity().X,GetVelocity().Y,0);
    const float Speed=Velocity2D.Size();
    const float Walk=FMath::Clamp(Speed/650.f,0.f,1.6f);
    const float Phase=VisualTime*(4.4f+Walk*5.6f);
    const float LegSwing=FMath::Sin(Phase)*Walk*28.f;
    const float ArmSwing=FMath::Sin(Phase)*Walk*13.f;
    const float Breath=FMath::Sin(VisualTime*2.6f);
    const float AimPitch=Controller ? FMath::Clamp(FMath::UnwindDegrees(Controller->GetControlRotation().Pitch),-45.f,35.f):0.f;
    AvatarLegL->SetRelativeRotation(FRotator(LegSwing,0,0));
    AvatarLegR->SetRelativeRotation(FRotator(-LegSwing,0,0));
    AvatarArmL->SetRelativeRotation(FRotator(-ArmSwing-14.f,0,-9.f));
    AvatarArmR->SetRelativeRotation(FRotator(ArmSwing-25.f-RecoilVisual*9.f,0,12.f));
    AvatarTorso->SetRelativeLocation(FVector(0,0,4.f+Breath*.55f+FMath::Abs(FMath::Sin(Phase))*Walk*1.7f));
    AvatarTorso->SetRelativeRotation(FRotator(Walk*2.f,0,FMath::Sin(Phase*.5f)*Walk*2.f));
    AvatarHead->SetRelativeRotation(FRotator(AimPitch*.44f,0,Breath*.85f));
    if (bThirdPerson) Rifle->SetRelativeRotation(FRotator(-RecoilVisual*7.f,0,0));
    else Rifle->SetRelativeLocation(FVector(40-RecoilVisual*3.f,26,-34+RecoilVisual*1.5f));
}


// === V0.5: loot, inventory, wearable protection, persistent currency and timed weapon reload ===
void AHorrorPlayer::ShowLootMessage(const FString& Message)
{
    LootMessage=Message;
    LootMessageTime=6.f;
}
void AHorrorPlayer::ReceiveLoot(EDZLootItem Item,int32 N)
{
    if(N<=0) return;
    switch(Item)
    {
        case EDZLootItem::Credits: Credits+=N; break;
        case EDZLootItem::RifleRounds: ReserveAmmo=FMath::Min(400+BackpackTier*250,ReserveAmmo+N); break;
        case EDZLootItem::PistolRounds: PistolReserve=FMath::Min(120+BackpackTier*75,PistolReserve+N); break;
        case EDZLootItem::FirstAid: Medkits=FMath::Min(6+BackpackTier*3,Medkits+N); break;
        case EDZLootItem::Grenade: Grenades=FMath::Min(9+BackpackTier*3,Grenades+N); break;
        case EDZLootItem::ArmorPlate: ArmorPlates=FMath::Min(4+BackpackTier*3,ArmorPlates+N); break;
        case EDZLootItem::Vest: VestInBag=FMath::Max(VestInBag,FMath::Clamp(N,1,3)); break;
        case EDZLootItem::Helmet: HelmetInBag=FMath::Max(HelmetInBag,FMath::Clamp(N,1,3)); break;
        case EDZLootItem::Backpack: BackpackInBag=FMath::Max(BackpackInBag,FMath::Clamp(N,1,3)); break;
        case EDZLootItem::TurretKit: TurretKits+=N; break;
        case EDZLootItem::BarrierKit: BarrierKits+=N; break;
        case EDZLootItem::SpareParts: SpareParts+=N; break;
    }
    ShowLootMessage(TEXT("Nalezená kořist! M = inventář, U = nasadit brnění."));
}
bool AHorrorPlayer::TrySpendCredits(int32 Cost)
{
    if(Cost<0 || Credits<Cost) return false;
    Credits-=Cost;
    SaveProgress();
    return true;
}
bool AHorrorPlayer::TryUseSpareParts(int32 N)
{
    if(N<=0 || SpareParts<N) return false;
    SpareParts-=N;
    SaveProgress();
    return true;
}
void AHorrorPlayer::LoadProgress()
{
    const UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    if(!Save || !Save->bEconomyInitialized) return;
    Credits=Save->Credits;
    Ammo=Save->RifleMagazine;
    ReserveAmmo=Save->RifleReserve;
    PistolLoaded=Save->PistolMagazine;
    PistolReserve=Save->PistolReserve;
    Medkits=Save->MedkitsStored;
    Grenades=Save->GrenadesStored;
    ArmorPlates=Save->PlatesStored;
    TurretKits=Save->TurretsStored;
    BarrierKits=Save->BarriersStored;
    SpareParts=Save->SparePartsStored;
    VestInBag=Save->VestInBag;
    HelmetInBag=Save->HelmetInBag;
    BackpackInBag=Save->BackpackInBag;
    VestTier=Save->VestTier;
    HelmetTier=Save->HelmetTier;
    BackpackTier=Save->BackpackTier;
    VestCondition=Save->VestCondition;
    HelmetCondition=Save->HelmetCondition;
}
void AHorrorPlayer::SaveProgress()
{
    UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    if(!Save) Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::CreateSaveGameObject(UDeadZoneSaveGame::StaticClass()));
    if(!Save) return;
    Save->bEconomyInitialized=true;
    Save->Credits=Credits;
    Save->RifleMagazine=Ammo;
    Save->RifleReserve=ReserveAmmo;
    Save->PistolMagazine=PistolLoaded;
    Save->PistolReserve=PistolReserve;
    Save->MedkitsStored=Medkits;
    Save->GrenadesStored=Grenades;
    Save->PlatesStored=ArmorPlates;
    Save->TurretsStored=TurretKits;
    Save->BarriersStored=BarrierKits;
    Save->SparePartsStored=SpareParts;
    Save->VestInBag=VestInBag;
    Save->HelmetInBag=HelmetInBag;
    Save->BackpackInBag=BackpackInBag;
    Save->VestTier=VestTier;
    Save->HelmetTier=HelmetTier;
    Save->BackpackTier=BackpackTier;
    Save->VestCondition=VestCondition;
    Save->HelmetCondition=HelmetCondition;
    UGameplayStatics::SaveGameToSlot(Save,TEXT("DeadZoneAutosave"),0);
}
FString AHorrorPlayer::GetInventorySummary() const
{
    return FString::Printf(TEXT("PUŠKA %d + %d | PISTOLE %d + %d\nKč %d | lékárničky %d | granáty %d | pláty %d\nVESTA Lv%d (%.0f) / v batohu Lv%d\nHELMA Lv%d (%.0f) / v batohu Lv%d\nBATOH Lv%d / v batohu Lv%d\nNÁHRADNÍ DÍLY %d | VĚŽE %d | BARIKÁDY %d"),
        Ammo,ReserveAmmo,PistolLoaded,PistolReserve,Credits,Medkits,Grenades,ArmorPlates,
        VestTier,VestCondition,VestInBag,HelmetTier,HelmetCondition,HelmetInBag,
        BackpackTier,BackpackInBag,SpareParts,TurretKits,BarrierKits);
}
void AHorrorPlayer::ToggleInventory() {bInventoryVisible=!bInventoryVisible; if(bInventoryVisible) bWorldMapVisible=false;}
void AHorrorPlayer::ToggleWorldMap() {bWorldMapVisible=!bWorldMapVisible; if(bWorldMapVisible) bInventoryVisible=false;}
void AHorrorPlayer::EquipFoundArmor()
{
    if(bDead || bUnclothed) return;
    bool bChanged=false;
    if(VestInBag>VestTier || (VestInBag==VestTier && VestTier>0 && VestCondition<45.f))
    { VestTier=VestInBag; VestCondition=60.f+VestTier*40.f; VestInBag=0; bChanged=true; }
    if(HelmetInBag>HelmetTier || (HelmetInBag==HelmetTier && HelmetTier>0 && HelmetCondition<35.f))
    { HelmetTier=HelmetInBag; HelmetCondition=35.f+HelmetTier*30.f; HelmetInBag=0; bChanged=true; }
    if(BackpackInBag>BackpackTier) {BackpackTier=BackpackInBag; BackpackInBag=0; bChanged=true;}
    ShowLootMessage(bChanged?TEXT("Oblečena nalezená nejlepší výstroj."):TEXT("Nemáš v inventáři lepší výstroj."));
    if(bChanged) { RefreshGearAppearance(); SaveProgress(); }
}
void AHorrorPlayer::ApplyArmorPlate()
{
    if(ArmorPlates<=0 || VestTier<=0 || VestCondition>=60.f+VestTier*40.f) {ShowLootMessage(TEXT("Potřebuješ plát a poškozenou vestu."));return;}
    --ArmorPlates;
    VestCondition=FMath::Min(60.f+VestTier*40.f,VestCondition+55.f);
    ShowLootMessage(TEXT("Balistický plát vyměněn. Brnění opraveno."));
    SaveProgress();
}
FString AHorrorPlayer::GetInteractionHint() const
{
    if(!GetWorld() || bDead || bPrivateMomentPlaying) return FString();
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DZSearchHint),false,this);
    if(GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetComponentLocation(),Camera->GetComponentLocation()+Camera->GetForwardVector()*820.f,ECC_Visibility,Params))
    {
        if(const ADZLootContainer* Cache=Cast<ADZLootContainer>(Hit.GetActor()))
            if(!Cache->IsOpened() && FVector::DistSquared(GetActorLocation(),Cache->GetActorLocation())<800.f*800.f)
                return FString::Printf(TEXT("Z: Prohledat %s"),*Cache->GetDescription());
        if(const ADZGarage* Garage=Cast<ADZGarage>(Hit.GetActor())) return Garage->GetInteractionDescription();
        if(const ADZHingedPanel* Panel=Cast<ADZHingedPanel>(Hit.GetActor()))
            if(FVector::DistSquared(GetActorLocation(),Panel->GetActorLocation())<750.f*750.f)
                return Panel->GetInteractionDescription();
    }
    return FString();
}
void AHorrorPlayer::InteractArchitecture()
{
    if(bDead || bPrivateMomentPlaying || !GetWorld()) return;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DZArchitectureInteract),false,this);
    if(GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetComponentLocation(),
        Camera->GetComponentLocation()+Camera->GetForwardVector()*720.f,ECC_Visibility,Params))
    {
        if(ADZHingedPanel* Panel=Cast<ADZHingedPanel>(Hit.GetActor()))
        {
            if(FVector::DistSquared(GetActorLocation(),Panel->GetActorLocation())<750.f*750.f)
            {
                Panel->TogglePanel();
                ShowLootMessage(Panel->IsOpen()?TEXT("Oteviras dvere / okno."):TEXT("Zaviras dvere / okno."));
                return;
            }
        }
    }
    ShowLootMessage(TEXT("Zamir zblizka na dvere nebo okno a stiskni C."));
}

void AHorrorPlayer::CycleWeatherPreview()
{
    if(ADZWeatherDirector* Weather=Cast<ADZWeatherDirector>(
        UGameplayStatics::GetActorOfClass(this,ADZWeatherDirector::StaticClass())))
    {
        Weather->DebugNextWeather();
        ShowLootMessage(TEXT("Počasí: ")+Weather->GetWeatherName());
    }
}
void AHorrorPlayer::SummonTornadoPreview()
{
    if(ADZWeatherDirector* Weather=Cast<ADZWeatherDirector>(
        UGameplayStatics::GetActorOfClass(this,ADZWeatherDirector::StaticClass())))
    {
        Weather->DebugSummonTornado();
        ShowLootMessage(TEXT("VAROVÁNÍ: Tornádo se blíží!"));
    }
}
#if WITH_EDITOR
void AHorrorPlayer::DebugVisitStoryTowns()
{
    // Editor-only travel so the 10x10 km map's NPC behaviour can be tested in PIE.
    if(bDead || bPrivateMomentPlaying || !GetWorld())return;
    const FVector Destinations[] = {
        FVector(-155000.f,290000.f,0.f), // Greendale
        FVector(305000.f,210000.f,0.f),  // Riverdale
        FVector(0.f,0.f,0.f)             // Starting hub
    };
    const TCHAR* Names[]={TEXT("GREENDALE"),TEXT("RIVERDALE"),TEXT("POČÁTEČNÍ ÚKRYT")};
    const int32 Index=DebugTownDestination%UE_ARRAY_COUNT(Destinations);
    DebugTownDestination=(DebugTownDestination+1)%UE_ARRAY_COUNT(Destinations);
    const FVector P=Destinations[Index];
    AHorrorWorldDirector* Director=Cast<AHorrorWorldDirector>(
        UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass()));
    const float Ground=Director?Director->TerrainHeightAt(P.X,P.Y):0.f;
    GetCharacterMovement()->StopMovementImmediately();
    SetActorLocation(FVector(P.X,P.Y,Ground+155.f),false,nullptr,ETeleportType::TeleportPhysics);
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    ShowLootMessage(FString::Printf(TEXT("D3 test městečka: %s"),Names[Index]));
}
#endif

void AHorrorPlayer::InteractStory()
{
    if(bDead || bPrivateMomentPlaying || !GetWorld())return;
    ADZStoryDirector* Story=Cast<ADZStoryDirector>(UGameplayStatics::GetActorOfClass(this,ADZStoryDirector::StaticClass()));
    if(Story)Story->TryInteract(this);
}
void AHorrorPlayer::SearchNearby()
{
    if(bDead || bUnclothed || bPrivateMomentPlaying || !GetWorld()) return;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DZSearchInteract),false,this);
    if(GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetComponentLocation(),Camera->GetComponentLocation()+Camera->GetForwardVector()*820.f,ECC_Visibility,Params))
    {
        if(ADZLootContainer* Cache=Cast<ADZLootContainer>(Hit.GetActor()))
        {
            Cache->Search(this);
            return;
        }
        if(ADZGarage* Garage=Cast<ADZGarage>(Hit.GetActor())) {Garage->Interact(this);return;}
    }
    ShowLootMessage(TEXT("Zamiř na skříň, truhlu, pokladnu nebo terminál garáže a stiskni Z."));
}

void AHorrorPlayer::RefreshGearAppearance()
{
    const bool bVisible=bThirdPerson && !bUnclothed && !bD8RiggedPlayer;
    struct FGearInfo { UStaticMeshComponent* Mesh; int32 Level; const TCHAR* Shape; FLinearColor Tint; };
    const FGearInfo Pieces[]={
        {ArmorVestVisual.Get(),VestTier,TEXT("Cube"),FLinearColor(.09f,.18f,.12f)},
        {ArmorHelmetVisual.Get(),HelmetTier,TEXT("Sphere"),FLinearColor(.15f,.16f,.18f)},
        {BackpackVisual.Get(),BackpackTier,TEXT("Cube"),FLinearColor(.21f,.17f,.11f)}
    };
    for(const FGearInfo& P : Pieces)
    {
        P.Mesh->SetStaticMesh(DeadZoneVisuals::Shape(P.Shape));
        P.Mesh->SetVisibility(bVisible && P.Level>0);
        const FLinearColor TierColor=P.Level>=3?FLinearColor(.25f,.075f,.085f):(P.Level==2?FLinearColor(.09f,.13f,.25f):P.Tint);
        P.Mesh->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,TierColor));
    }
}

void AHorrorPlayer::GraphicsEpic()
{
    if(GEngine) if(auto* Settings=GEngine->GetGameUserSettings())
    {
        Settings->SetOverallScalabilityLevel(3);
        Settings->SetResolutionScaleValueEx(100.f);
        Settings->ApplyNonResolutionSettings(); Settings->SaveSettings();
        ShowLootMessage(TEXT("Grafika EPIC — nativní rozlišení, Lumen."));
    }
}
void AHorrorPlayer::GraphicsCinematic()
{
    if(GEngine) if(auto* Settings=GEngine->GetGameUserSettings())
    {
        Settings->SetOverallScalabilityLevel(4);
        Settings->SetResolutionScaleValueEx(100.f);
        Settings->ApplyNonResolutionSettings(); Settings->SaveSettings();
        ShowLootMessage(TEXT("Grafika CINEMATIC — maximum detailů, vyšší nároky."));
    }
}
