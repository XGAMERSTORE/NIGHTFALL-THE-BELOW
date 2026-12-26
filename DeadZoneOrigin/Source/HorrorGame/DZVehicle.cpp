#include "DZVehicle.h"
#include "HorrorPlayer.h"
#include "DZGarage.h"
#include "DeadZoneVisuals.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HorrorPulse.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ADZVehicle::ADZVehicle()
{
    PrimaryActorTick.bCanEverTick=true;
    Collision=CreateDefaultSubobject<UBoxComponent>(TEXT("VehicleHullCollision"));
    Collision->SetBoxExtent(FVector(240.f,125.f,95.f));
    Collision->SetCollisionProfileName(TEXT("Pawn"));
    RootComponent=Collision;
    CameraBoom=CreateDefaultSubobject<USpringArmComponent>(TEXT("VehicleCameraBoom"));
    CameraBoom->SetupAttachment(Collision);
    CameraBoom->SetRelativeLocation(FVector(0,0,175));
    CameraBoom->TargetArmLength=850.f;
    CameraBoom->SetRelativeRotation(FRotator(-13.f,0,0));
    CameraBoom->bDoCollisionTest=true;
    CameraBoom->bUsePawnControlRotation=false;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("VehicleCamera"));
    Camera->SetupAttachment(CameraBoom,USpringArmComponent::SocketName);
    Camera->SetFieldOfView(88.f);
    Lights=CreateDefaultSubobject<UPointLightComponent>(TEXT("FrontLights"));
    Lights->SetupAttachment(Collision);
    Lights->SetRelativeLocation(FVector(230.f,0,35.f));
    Lights->SetIntensity(1900.f);
    Lights->SetAttenuationRadius(1600.f);
    Lights->SetLightColor(FLinearColor(.57f,.72f,1.f));
    for (int32 I=0;I<18;++I)
    {
        UStaticMeshComponent* Part=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("VehiclePiece_%02d"),I));
        Part->SetupAttachment(Collision);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Pieces.Add(Part);
    }
}
FString ADZVehicle::VehicleName() const
{
    switch (VehicleType)
    {
        case EDZVehicleType::ArmoredTruck:return TEXT("TITAN | OBRNĚNÝ TRANSPORT");
        case EDZVehicleType::Helicopter:return TEXT("RAVEN | PRŮZKUMNÝ VRTULNÍK");
        default:return TEXT("WRAITH | TERÉNNÍ BUGGY");
    }
}
void ADZVehicle::SetPart(int32 I,const TCHAR* Shape,const FVector& Pos,const FVector& Scale,const FLinearColor& Tint,const FRotator& Rotation)
{
    if (!Pieces.IsValidIndex(I)) return;
    UStaticMeshComponent* Part=Pieces[I];
    Part->SetStaticMesh(DeadZoneVisuals::Shape(Shape));
    Part->SetRelativeLocation(Pos);
    Part->SetRelativeRotation(Rotation);
    Part->SetRelativeScale3D(Scale);
    Part->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,Tint));
    Part->SetVisibility(true);
}
void ADZVehicle::BuildVisuals()
{
    for (UStaticMeshComponent* Part:Pieces) Part->SetVisibility(false);
    const FLinearColor Metal(.09f,.12f,.135f),Armor(.17f,.23f,.21f),Dark(.027f,.034f,.043f),Rubber(.015f,.017f,.019f),Light(.48f,.66f,.64f);
    if (VehicleType==EDZVehicleType::Helicopter)
    {
        MaxHealth=950.f;Ammo=220;
        Collision->SetBoxExtent(FVector(305,158,125));
        CameraBoom->TargetArmLength=1250.f;
        CameraBoom->SetRelativeRotation(FRotator(-16,0,0));
        SetPart(0,TEXT("Sphere"),FVector(50,0,0),FVector(3.3f,1.33f,1.05f),Armor);
        SetPart(1,TEXT("Sphere"),FVector(182,0,5),FVector(1.4f,1.16f,.81f),Dark);
        SetPart(2,TEXT("Cylinder"),FVector(-335,0,35),FVector(.35f,.35f,5.9f),Metal,FRotator(0,90,0));
        SetPart(3,TEXT("Cube"),FVector(-570,0,95),FVector(.26f,.09f,2.3f),Armor);
        SetPart(4,TEXT("Cylinder"),FVector(0,0,152),FVector(.21f,.21f,1.5f),Metal);
        SetPart(5,TEXT("Cube"),FVector(0,0,236),FVector(10.f,.20f,.06f),Dark);
        SetPart(6,TEXT("Cube"),FVector(0,0,236),FVector(.20f,10.f,.06f),Dark);
        SetPart(7,TEXT("Cylinder"),FVector(-565,0,95),FVector(.08f,.08f,.8f),Rubber,FRotator(90,0,0));
        SetPart(8,TEXT("Cylinder"),FVector(80,-148,-110),FVector(.12f,.12f,4.3f),Metal,FRotator(0,90,0));
        SetPart(9,TEXT("Cylinder"),FVector(80,148,-110),FVector(.12f,.12f,4.3f),Metal,FRotator(0,90,0));
        SetPart(10,TEXT("Cube"),FVector(0,-145,-60),FVector(.09f,.10f,1.35f),Metal);
        SetPart(11,TEXT("Cube"),FVector(0,145,-60),FVector(.09f,.10f,1.35f),Metal);
        SetPart(12,TEXT("Cube"),FVector(205,0,10),FVector(.12f,1.55f,.12f),Light);
    }
    else
    {
        const bool bTruck=VehicleType==EDZVehicleType::ArmoredTruck;
        MaxHealth=bTruck?2100.f:1150.f;Ammo=bTruck?400:180;
        Collision->SetBoxExtent(FVector(bTruck?340.f:244.f,bTruck?162.f:130.f,114.f));
        CameraBoom->TargetArmLength=bTruck?1000.f:810.f;
        SetPart(0,TEXT("Cube"),FVector(0,0,-6),FVector(bTruck?6.4f:4.3f,bTruck?3.0f:2.5f,.84f),Armor);
        SetPart(1,TEXT("Cube"),FVector(bTruck?130.f:82.f,0,90),FVector(bTruck?2.8f:2.3f,bTruck?2.65f:2.06f,1.6f),Metal);
        SetPart(2,TEXT("Cube"),FVector(bTruck?-128.f:-85.f,0,67),FVector(bTruck?3.3f:2.05f,bTruck?2.85f:2.3f,1.18f),Dark);
        SetPart(3,TEXT("Cube"),FVector(bTruck?285.f:205.f,0,24),FVector(.28f,bTruck?2.9f:2.4f,.46f),Rubber);
        SetPart(4,TEXT("Cube"),FVector(bTruck?182.f:130.f,0,173),FVector(bTruck?1.3f:1.f,2.f,.22f),Dark);
        const float X=bTruck?245.f:155.f, Y=bTruck?157.f:131.f;
        for(int I=0;I<4;++I)
        {
            SetPart(5+I,TEXT("Cylinder"),FVector(I<2?X:-X,I%2?Y:-Y,-73),FVector(.79f,.79f,.43f),Rubber,FRotator(0,0,90));
        }
        SetPart(9,TEXT("Cube"),FVector(bTruck?276.f:187.f,0,123),FVector(.09f,1.85f,.53f),Dark);
        SetPart(10,TEXT("Cube"),FVector(0,0,210),FVector(bTruck?1.38f:1.05f,.79f,.26f),Metal);
        SetPart(11,TEXT("Cylinder"),FVector(bTruck?0.f:60.f,0,233),FVector(.22f,.22f,1.10f),Dark,FRotator(0,90,0));
        SetPart(12,TEXT("Cube"),FVector(bTruck?-260.f:-190.f,0,3),FVector(.25f,2.25f,.35f),Rubber);
        SetPart(13,TEXT("Cube"),FVector(bTruck?315.f:240.f,-80,26),FVector(.11f,.36f,.21f),Light);
        SetPart(14,TEXT("Cube"),FVector(bTruck?315.f:240.f,80,26),FVector(.11f,.36f,.21f),Light);
        if (bTruck)
        {
            SetPart(15,TEXT("Cube"),FVector(-125,0,140),FVector(2.0f,3.1f,.10f),Armor);
            SetPart(16,TEXT("Cube"),FVector(-255,0,45),FVector(.10f,2.95f,1.70f),Metal);
        }
    }
    // Imported GLB shell supersedes proxy geometry; collision and game rules remain in C++.
    const TCHAR* ModelName=VehicleType==EDZVehicleType::Helicopter?TEXT("Helicopter_Body"):
        (VehicleType==EDZVehicleType::ArmoredTruck?TEXT("ArmoredTruck_Body"):TEXT("Buggy_Body"));
    if(UStaticMesh* Imported=DeadZoneVisuals::VehicleMesh(ModelName))
    {
        for(UStaticMeshComponent* Part:Pieces) Part->SetVisibility(false);
        Pieces[0]->SetStaticMesh(Imported);
        Pieces[0]->SetRelativeLocation(FVector::ZeroVector);
        Pieces[0]->SetRelativeRotation(FRotator::ZeroRotator);
        Pieces[0]->SetRelativeScale3D(FVector::OneVector);
        Pieces[0]->SetMaterial(0,nullptr);
        Pieces[0]->SetVisibility(true);
        if(VehicleType==EDZVehicleType::Helicopter)
        {
            if(UStaticMesh* RotorMesh=DeadZoneVisuals::VehicleMesh(TEXT("Helicopter_Rotor")))
            {
                Pieces[5]->SetStaticMesh(RotorMesh);
                Pieces[5]->SetRelativeLocation(FVector(0,0,236.f));
                Pieces[5]->SetRelativeScale3D(FVector::OneVector);
                Pieces[5]->SetMaterial(0,nullptr);
                Pieces[5]->SetVisibility(true);
            }
        }
    }
    Health=MaxHealth;
}
void ADZVehicle::BeginPlay()
{
    Super::BeginPlay();
    BuildVisuals();
}
bool ADZVehicle::Enter(AHorrorPlayer* NewDriver)
{
    if (!NewDriver || !NewDriver->GetController() || Driver || Health<=0.f || NewDriver->IsDead()) return false;
    APlayerController* PC=Cast<APlayerController>(NewDriver->GetController());
    if (!PC) return false;
    Driver=NewDriver;
    NewDriver->PrepareForVehicle();
    NewDriver->StopJumping();
    NewDriver->SetActorHiddenInGame(true);
    NewDriver->SetActorEnableCollision(false);
    NewDriver->GetCharacterMovement()->DisableMovement();
    PC->Possess(this);
    return true;
}
void ADZVehicle::Exit()
{
    AHorrorPlayer* Pilot=Driver;
    if (!Pilot) return;
    APlayerController* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    const FVector Side=GetActorRightVector()* (VehicleType==EDZVehicleType::Helicopter?350.f:410.f);
    FVector ExitPos=GetActorLocation()+Side+FVector(0,0,30);
    FHitResult Ground;
    FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(ExitVehicleGround),false,this);
    if (GetWorld()->LineTraceSingleByChannel(Ground,ExitPos+FVector(0,0,220),ExitPos-FVector(0,0,25000),ECC_Visibility,TraceParams))
    {
        if (ExitPos.Z < Ground.ImpactPoint.Z+500)
            ExitPos.Z=Ground.ImpactPoint.Z+110.f;
    }
    Driver=nullptr;
    Pilot->SetActorLocation(ExitPos,false);
    Pilot->SetActorRotation(FRotator(0,GetActorRotation().Yaw,0));
    Pilot->SetActorHiddenInGame(false);
    Pilot->SetActorEnableCollision(true);
    PC->Possess(Pilot);
    Pilot->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    if (VehicleType==EDZVehicleType::Helicopter && Ground.bBlockingHit && ExitPos.Z-Ground.ImpactPoint.Z>500.f)
        Pilot->ActivateGlider();
    Throttle=Steering=Lift=MouseSteer=0.f;
    bBoost=bFiring=false;
}
void ADZVehicle::DriveForward(float V) {Throttle=FMath::Clamp(V,-1.f,1.f);}
void ADZVehicle::DriveSide(float V) {Steering=FMath::Clamp(V,-1.f,1.f);}
void ADZVehicle::DriveLift(float V) {Lift=FMath::Clamp(V,-1.f,1.f);}
void ADZVehicle::DriveMouse(float V) {MouseSteer=V;}
void ADZVehicle::LookUp(float V) {LookPitchValue=V;}
void ADZVehicle::BeginBoost(){bBoost=true;}
void ADZVehicle::EndBoost(){bBoost=false;}
void ADZVehicle::StartFire(){bFiring=true;if(WeaponClock<=0.f)FireWeapon();}
void ADZVehicle::StopFire(){bFiring=false;}
void ADZVehicle::ReloadWeapon() {if(Ammo<80) Ammo+=80;}
void ADZVehicle::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveForward"),this,&ADZVehicle::DriveForward);
    Input->BindAxis(TEXT("MoveRight"),this,&ADZVehicle::DriveSide);
    Input->BindAxis(TEXT("VehicleLift"),this,&ADZVehicle::DriveLift);
    Input->BindAxis(TEXT("Turn"),this,&ADZVehicle::DriveMouse);
    Input->BindAxis(TEXT("LookUp"),this,&ADZVehicle::LookUp);
    Input->BindAction(TEXT("Interact"),IE_Pressed,this,&ADZVehicle::Exit);
    Input->BindAction(TEXT("Sprint"),IE_Pressed,this,&ADZVehicle::BeginBoost);
    Input->BindAction(TEXT("Sprint"),IE_Released,this,&ADZVehicle::EndBoost);
    Input->BindAction(TEXT("Shoot"),IE_Pressed,this,&ADZVehicle::StartFire);
    Input->BindAction(TEXT("Shoot"),IE_Released,this,&ADZVehicle::StopFire);
    Input->BindAction(TEXT("Reload"),IE_Pressed,this,&ADZVehicle::ReloadWeapon);
    Input->BindAction(TEXT("SearchContainer"),IE_Pressed,this,&ADZVehicle::VisitGarage);
}
void ADZVehicle::GroundSnap(float Dt)
{
    FVector Pos=GetActorLocation();
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DZGroundSnap),false,this);
    const FVector Start(Pos.X,Pos.Y,Pos.Z+320.f);
    const FVector End(Pos.X,Pos.Y,Pos.Z-1800.f);
    if (GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params))
    {
        const float GroundZ=Hit.ImpactPoint.Z+125.f;
        Pos.Z=FMath::FInterpTo(Pos.Z,GroundZ,Dt,11.f);
        SetActorLocation(Pos,false);
    }
}
void ADZVehicle::Tick(float Dt)
{
    Super::Tick(Dt);
    WeaponClock=FMath::Max(0.f,WeaponClock-Dt);
    if (bFiring && Driver && WeaponClock<=0.f) FireWeapon();
    if (!Driver || Health<=0.f) return;
    const bool bHeli=VehicleType==EDZVehicleType::Helicopter;
    const float TopSpeed=bHeli?4200.f:(VehicleType==EDZVehicleType::ArmoredTruck?2700.f:3750.f);
    const float TargetSpeed=Throttle*TopSpeed*(bBoost?1.34f:1.f);
    Speed=FMath::FInterpTo(Speed,TargetSpeed,Dt,bHeli?1.1f:2.1f);
    const float YawRate=(bHeli?49.f:82.f)*(bHeli?1.f:FMath::Clamp(FMath::Abs(Speed)/950.f,.25f,1.f));
    const float YawInput=Steering+(MouseSteer*.11f);
    AddActorWorldRotation(FRotator(0,YawInput*YawRate*Dt,0));
    FVector Motion=GetActorForwardVector()*Speed*Dt;
    if(bHeli)
    {
        VerticalSpeed=FMath::FInterpTo(VerticalSpeed,Lift*1350.f,Dt,2.1f);
        Motion+=GetActorRightVector()*Steering*680.f*Dt;
        Motion.Z+=VerticalSpeed*Dt;
    }
    FHitResult Impact;
    AddActorWorldOffset(Motion,true,&Impact);
    if (Impact.bBlockingHit) Speed*=.22f;
    if(bHeli)
    {
        FVector Pos=GetActorLocation();
        Pos.Z=FMath::Clamp(Pos.Z,185.f,19000.f);
        SetActorLocation(Pos,false);
        RotorAngle=FMath::Fmod(RotorAngle+Dt*1200.f,360.f);
        Pieces[5]->SetRelativeRotation(FRotator(0,RotorAngle,0));
        Pieces[6]->SetRelativeRotation(FRotator(0,RotorAngle,0));
    }
    else GroundSnap(Dt);
    if (CameraBoom)
        CameraBoom->SetRelativeRotation(FRotator(FMath::Clamp(-14.f+LookPitchValue*9.f,-26.f,-4.f),0,0));
}
void ADZVehicle::FireWeapon()
{
    if (!Driver || Health<=0.f || Ammo<=0) {bFiring=false;return;}
    WeaponClock=.12f;
    --Ammo;
    const FVector Start=Camera->GetComponentLocation();
    const FVector End=Start+Camera->GetForwardVector()*35000.f;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DZMountedWeapon),true,this);
    Params.AddIgnoredActor(Driver.Get());
    if(GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params) && Hit.GetActor())
    {
        UGameplayStatics::ApplyDamage(Hit.GetActor(),VehicleType==EDZVehicleType::ArmoredTruck?105.f:83.f,GetController(),this,nullptr);
    }
}
float ADZVehicle::TakeDamage(float Damage,const FDamageEvent& E,AController* EventInstigator,AActor* Causer)
{
    if (Health<=0.f || Damage<=0.f)return 0.f;
    const float Applied=FMath::Min(Health,Damage);
    Health-=Applied;
    if(Health<=0.f)
    {
        if(AHorrorPulse* Pulse=GetWorld()->SpawnActor<AHorrorPulse>(GetActorLocation(),FRotator::ZeroRotator))
            Pulse->SetBlastColor(FLinearColor(1,.4f,.07f));
        if (Driver)
        {
            AHorrorPlayer* Injured=Driver;
            Exit();
            UGameplayStatics::ApplyDamage(Injured,35.f,EventInstigator,this,nullptr);
        }
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
        SetActorTickEnabled(false);
        SetLifeSpan(1.f);
    }
    return Applied;
}

void ADZVehicle::ServiceAtGarage()
{
    Health=MaxHealth;
    Ammo=FMath::Max(Ammo,220);
}
void ADZVehicle::VisitGarage()
{
    if(!Driver) return;
    TArray<AActor*> Garages;
    UGameplayStatics::GetAllActorsOfClass(this,ADZGarage::StaticClass(),Garages);
    ADZGarage* Nearest=nullptr;
    float BestDist=2600.f*2600.f;
    for(AActor* A:Garages)
    {
        ADZGarage* G=Cast<ADZGarage>(A);
        if(!G) continue;
        const float Distance=FVector::DistSquared2D(GetActorLocation(),G->GetActorLocation());
        if(Distance<BestDist && FMath::Abs(GetActorLocation().Z-G->GetActorLocation().Z)<1000.f)
        { BestDist=Distance; Nearest=G; }
    }
    if(Nearest) Nearest->Interact(Driver,this);
    else Driver->ShowLootMessage(TEXT("Přijeď k terminálu garáže. Z = servis."));
}
