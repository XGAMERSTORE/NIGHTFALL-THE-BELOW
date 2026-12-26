#include "DZSabrinaMagicFX.h"
#include "DeadZoneVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

ADZSabrinaMagicFX::ADZSabrinaMagicFX()
{
    PrimaryActorTick.bCanEverTick=true;
    FXRoot=CreateDefaultSubobject<USceneComponent>(TEXT("SpellRoot"));
    RootComponent=FXRoot;
    Orb=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WitchSpark"));
    Orb->SetupAttachment(FXRoot);
    Orb->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Sphere")));
    Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Orb->SetCastShadow(false);
    Beam=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpellRay"));
    Beam->SetupAttachment(FXRoot);
    Beam->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cylinder")));
    Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Beam->SetCastShadow(false);
    Halo=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WitchRuneFlash"));
    Halo->SetupAttachment(FXRoot);
    UStaticMesh* Sigil=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Sabrina/SM_WitchSigil.SM_WitchSigil"));
    Halo->SetStaticMesh(Sigil?Sigil:DeadZoneVisuals::Shape(TEXT("Sphere")));
    Halo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Halo->SetCastShadow(false);
    Radiance=CreateDefaultSubobject<UPointLightComponent>(TEXT("WitchLight"));
    Radiance->SetupAttachment(FXRoot);
    Radiance->SetIntensity(28000.f);
    Radiance->SetAttenuationRadius(1600.f);
    Radiance->SetCastShadows(false);
    SetLifeSpan(1.1f);
}
void ADZSabrinaMagicFX::SetupSpell(FVector Target,FLinearColor Tint,float Radius)
{
    Size=FMath::Clamp(Radius,.3f,4.f);
    if (UMaterialInterface* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Sabrina/Materials/M_WitchLight.M_WitchLight")))
    {
        UMaterialInstanceDynamic* Dynamic=UMaterialInstanceDynamic::Create(M,this);
        Dynamic->SetVectorParameterValue(TEXT("MagicColor"),Tint);
        Orb->SetMaterial(0,Dynamic);
        Beam->SetMaterial(0,Dynamic);
        Halo->SetMaterial(0,Dynamic);
    }
    else
    {
        UMaterialInterface* Fallback=DeadZoneVisuals::ColorMaterial(this,Tint);
        Orb->SetMaterial(0,Fallback); Beam->SetMaterial(0,Fallback); Halo->SetMaterial(0,Fallback);
    }
    Radiance->SetLightColor(Tint);
    const FVector Delta=Target-GetActorLocation();
    BeamLength=Delta.Size();
    Beam->SetVisibility(BeamLength>100.f);
    if (BeamLength>100.f)
    {
        Beam->SetWorldLocation(GetActorLocation()+Delta*.5f);
        Beam->SetWorldRotation(FRotationMatrix::MakeFromZ(Delta).Rotator());
        // BasicShapes cylinder is 100 cm tall, with a 50 cm radius.
        Beam->SetRelativeScale3D(FVector(.035f*Size,.035f*Size,BeamLength/100.f));
    }
    Orb->SetRelativeScale3D(FVector(.33f*Size));
    Halo->SetRelativeScale3D(FVector(1.8f));
}
void ADZSabrinaMagicFX::Tick(float Dt)
{
    Super::Tick(Dt);
    Age+=Dt;
    const float P=FMath::Clamp(Age/1.1f,0.f,1.f);
    const float Pulse=1.f+.24f*FMath::Sin(Age*21.f);
    Radiance->SetIntensity(28000.f*(1.f-P)*(1.f-P));
    Halo->SetRelativeScale3D(FVector(1.4f+2.6f*P)*Pulse);
    Halo->AddRelativeRotation(FRotator(0.f,Dt*130.f,0.f));
    Halo->SetVisibility(P<.45f);
    Beam->SetVisibility(BeamLength>100.f && P<.75f);
}
