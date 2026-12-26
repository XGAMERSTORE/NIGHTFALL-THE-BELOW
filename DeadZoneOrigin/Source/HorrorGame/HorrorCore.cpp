#include "HorrorCore.h"
#include "HorrorPulse.h"
#include "DeadZoneVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
AHorrorCore::AHorrorCore()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("CoreRoot"));
    Spire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlackSpire"));
    Spire->SetupAttachment(RootComponent);
    Spire->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cone")));
    Spire->SetRelativeScale3D(FVector(45,45,105));
    Heart = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Heart"));
    Heart->SetupAttachment(RootComponent);
    Heart->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Sphere")));
    Heart->SetRelativeLocation(FVector(0,0,0));
    Heart->SetRelativeScale3D(FVector(12));
    Aura = CreateDefaultSubobject<UPointLightComponent>(TEXT("CoreAura"));
    Aura->SetupAttachment(Heart);
    Aura->SetIntensity(850000.f);
    Aura->SetAttenuationRadius(14000.f);
    Aura->SetLightColor(FLinearColor(1,.015f,.01f));
}
void AHorrorCore::BeginPlay()
{
    Super::BeginPlay();
    Health = MaxHealth;
    if(bEmbeddedNestCore)
    {
        // Small interior heart, rather than the enormous final endgame spire.
        Spire->SetRelativeScale3D(FVector(2.7f,2.7f,5.0f));
        Heart->SetRelativeLocation(FVector(0,0,300.f));
        Heart->SetRelativeScale3D(FVector(2.4f));
        Aura->SetIntensity(22000.f);
        Aura->SetAttenuationRadius(4400.f);
    }
    UMaterialInterface* Iron=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Metal.M_Metal"));
    UMaterialInterface* Flesh=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Infection.M_Infection"));
    Spire->SetMaterial(0,Iron?Iron:DeadZoneVisuals::ColorMaterial(this,FLinearColor(.035f,.035f,.04f)));
    Heart->SetMaterial(0,Flesh?Flesh:DeadZoneVisuals::ColorMaterial(this,FLinearColor(.8f,.06f,.01f)));
}
void AHorrorCore::SetVulnerable(bool bNewVulnerable)
{
    bVulnerable = bNewVulnerable;
    Aura->SetLightColor(bVulnerable ? FLinearColor(.3f,1.f,.1f) : FLinearColor(1,.015f,.01f));
}
float AHorrorCore::TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer)
{
    if (!bVulnerable || Damage <= 0) return 0;
    float Applied = Super::TakeDamage(Damage, Event, EventInstigator, Causer);
    Health -= Applied;
    if (Health <= 0)
    {
        OnCoreDestroyed.Broadcast();
        if (AHorrorPulse* Pulse = GetWorld()->SpawnActor<AHorrorPulse>(GetActorLocation()+FVector(0,0,2000), FRotator::ZeroRotator)) Pulse->SetBlastColor(FLinearColor(.15f,1.f,.12f));
        Destroy();
    }
    return Applied;
}
