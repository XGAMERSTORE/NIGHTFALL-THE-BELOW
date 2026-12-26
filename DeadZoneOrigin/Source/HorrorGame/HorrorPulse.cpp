#include "HorrorPulse.h"
#include "DeadZoneVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
AHorrorPulse::AHorrorPulse()
{
    PrimaryActorTick.bCanEverTick = true;
    Sphere = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Blast"));
    RootComponent = Sphere;
    Sphere->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Sphere")));
    Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sphere->SetVisibility(false);
    Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
    Flash->SetupAttachment(RootComponent);
    Flash->SetIntensity(45000.f);
    Flash->SetAttenuationRadius(3500.f);
    Flash->SetLightColor(FLinearColor(1, .06f, .02f));
}
void AHorrorPulse::BeginPlay() { Super::BeginPlay(); SetLifeSpan(0.6f); }
void AHorrorPulse::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Lifetime += DeltaSeconds;
    Flash->SetIntensity(FMath::Lerp(45000.f, 0.f, FMath::Clamp(Lifetime/.6f,0.f,1.f)));
}
void AHorrorPulse::SetBlastColor(FLinearColor Color) { Flash->SetLightColor(Color); }
