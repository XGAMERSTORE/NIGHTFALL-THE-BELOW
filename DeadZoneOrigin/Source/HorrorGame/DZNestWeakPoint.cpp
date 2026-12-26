#include "DZNestWeakPoint.h"
#include "HorrorPulse.h"
#include "DeadZoneVisuals.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"

ADZNestWeakPoint::ADZNestWeakPoint()
{
    PrimaryActorTick.bCanEverTick = false;
    HitShape = CreateDefaultSubobject<USphereComponent>(TEXT("GrowthDamageVolume"));
    RootComponent = HitShape;
    HitShape->InitSphereRadius(275.f);
    HitShape->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    OrganicGrowth = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("OrganicMesh"));
    OrganicGrowth->SetupAttachment(HitShape);
    OrganicGrowth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OrganicGrowth->SetCastShadow(true);
    PulseLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WeakPointGlow"));
    PulseLight->SetupAttachment(HitShape);
    PulseLight->SetIntensity(6500.f);
    PulseLight->SetAttenuationRadius(1200.f);
    PulseLight->SetLightColor(FLinearColor(1.f,.04f,.06f));
}

void ADZNestWeakPoint::BeginPlay()
{
    Super::BeginPlay();
    Health = MaxHealth;
    // Multiple lobes, ridges and spikes in a single solid-looking mesh, not a sphere.
    constexpr int32 Segments = 28;
    constexpr int32 Rings = 14;
    TArray<FVector> Vertices;
    TArray<FVector2D> UVs;
    TArray<FVector> Normals;
    TArray<int32> Triangles;
    for (int32 J=0; J<=Rings; ++J)
    {
        const float Theta=PI * static_cast<float>(J) / static_cast<float>(Rings);
        for (int32 I=0; I<=Segments; ++I)
        {
            const float Phi=2.f*PI*static_cast<float>(I) / static_cast<float>(Segments);
            const float Ripples=.79f + .15f*FMath::Sin(Phi*7.f+Theta*4.f)
                + .11f*FMath::Cos(Phi*11.f-Theta*6.f);
            const float Radius=260.f*Ripples;
            const FVector Normal(FMath::Sin(Theta)*FMath::Cos(Phi), FMath::Sin(Theta)*FMath::Sin(Phi), FMath::Cos(Theta));
            Vertices.Add(Normal*Radius);
            Normals.Add(Normal);
            UVs.Add(FVector2D(static_cast<float>(I)/Segments*2.f, static_cast<float>(J)/Rings));
            if (I<Segments && J<Rings)
            {
                const int32 A=J*(Segments+1)+I, B=A+1, C=A+Segments+1, D=C+1;
                Triangles.Add(A);Triangles.Add(C);Triangles.Add(B);
                Triangles.Add(B);Triangles.Add(C);Triangles.Add(D);
            }
        }
    }
    TArray<FLinearColor> EmptyColors;
    TArray<FProcMeshTangent> EmptyTangents;
    OrganicGrowth->CreateMeshSection_LinearColor(0,Vertices,Triangles,Normals,UVs,EmptyColors,EmptyTangents,false,false);
    UMaterialInterface* Flesh=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Infection.M_Infection"));
    if (!Flesh) Flesh=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.67f,.04f,.06f));
    OrganicGrowth->SetMaterial(0,Flesh);
    PulseLight->SetIntensity(bInnerGrowth ? 9000.f : 6000.f);
}

void ADZNestWeakPoint::SetGrowthProtected(bool bNewProtected)
{
    bProtected=bNewProtected;
    PulseLight->SetLightColor(bProtected ? FLinearColor(.15f,.18f,.36f) : FLinearColor(1.f,.04f,.06f));
    PulseLight->SetIntensity(bProtected ? 1600.f : 8400.f);
}

float ADZNestWeakPoint::TakeDamage(float Damage,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer)
{
    if (bProtected || Damage<=0.f || Health<=0.f) return 0.f;
    const float Applied=FMath::Min(Damage,Health);
    Health-=Applied;
    if(Health<=0.f)
    {
        // Broadcast before Destroy(): the arena records the exact growth index
        // while the actor is still valid. The stage advances on the next zone tick.
        OnGrowthDestroyed.Broadcast(this, GrowthIndex);
        if(AHorrorPulse* Burst=GetWorld()->SpawnActor<AHorrorPulse>(GetActorLocation(),FRotator::ZeroRotator))
            Burst->SetBlastColor(FLinearColor(.9f,.10f,.2f));
        Destroy();
    }
    return Applied;
}
