#include "DZTornado.h"
#include "Components/SceneComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"

ADZTornado::ADZTornado()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.12f;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("TornadoRoot"));
    RootComponent=SceneRoot;
    Funnel=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RotatingFunnel"));
    Funnel->SetupAttachment(SceneRoot);
    Funnel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Funnel->bUseAsyncCooking=true;
    Funnel->SetCastShadow(false);
    StormGlow=CreateDefaultSubobject<UPointLightComponent>(TEXT("StormGlow"));
    StormGlow->SetupAttachment(SceneRoot);
    StormGlow->SetRelativeLocation(FVector(0.f,0.f,3400.f));
    StormGlow->SetLightColor(FLinearColor(.12f,.22f,.30f));
    StormGlow->SetIntensity(25000.f);
    StormGlow->SetAttenuationRadius(5500.f);
}

void ADZTornado::BeginPlay()
{
    Super::BeginPlay();
    CreateFunnel();
    UMaterialInterface* Cloud=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Production/Weather/M_DZTornadoMist.M_DZTornadoMist"));
    if(Cloud) Funnel->SetMaterial(0,Cloud);
    else
    {
        // No gigantic opaque default-material cone if the optional shader hasn't been imported.
        Funnel->SetVisibility(false);
        UE_LOG(LogTemp,Warning,TEXT("DEAD ZONE tornado: Run Tools/InstallLivingWeatherShadersInUnreal.py for translucent funnel."));
    }
}
void ADZTornado::CreateFunnel()
{
    constexpr int32 Rings=23, Sides=32;
    TArray<FVector> Vertices; TArray<int32> Triangles; TArray<FVector> Normals;
    TArray<FVector2D> UVs; TArray<FLinearColor> Colors; TArray<FProcMeshTangent> Tangents;
    Vertices.Reserve(Rings*Sides);
    for(int32 R=0;R<Rings;++R)
    {
        const float T=(float)R/(Rings-1);
        const float Radius=150.f+FMath::Pow(T,1.55f)*2700.f;
        const float Z=T*7500.f;
        for(int32 S=0;S<Sides;++S)
        {
            const float A=S*(2.f*PI/Sides)+T*2.0f;
            const float Rad=Radius*(1.f+.08f*FMath::Sin(5.f*A+T*15.f));
            Vertices.Add(FVector(FMath::Cos(A)*Rad,FMath::Sin(A)*Rad,Z));
            Normals.Add(FVector(FMath::Cos(A),FMath::Sin(A),.14f).GetSafeNormal());
            UVs.Add(FVector2D((float)S/Sides,T));
            Colors.Add(FLinearColor(1.f,1.f,1.f,.32f+.3f*T));
            Tangents.Add(FProcMeshTangent(-FMath::Sin(A),FMath::Cos(A),0.f));
        }
    }
    for(int32 R=0;R<Rings-1;++R)
        for(int32 S=0;S<Sides;++S)
        {
            const int32 A=R*Sides+S, B=R*Sides+(S+1)%Sides;
            const int32 C=(R+1)*Sides+S, D=(R+1)*Sides+(S+1)%Sides;
            Triangles.Add(A);Triangles.Add(C);Triangles.Add(B);
            Triangles.Add(B);Triangles.Add(C);Triangles.Add(D);
        }
    Funnel->CreateMeshSection_LinearColor(0,Vertices,Triangles,Normals,UVs,Colors,Tangents,false);
}
void ADZTornado::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Age+=DeltaSeconds;
    if(Age>=Lifetime){Destroy();return;}
    Funnel->AddLocalRotation(FRotator(0.f,DeltaSeconds*130.f,0.f));
    const FVector Drift(12.f*DeltaSeconds,20.f*DeltaSeconds,0.f);
    AddActorWorldOffset(Drift,false);
    HitTimer+=DeltaSeconds;
    if(HitTimer<.45f) return;
    const float Step=HitTimer; HitTimer=0.f;
    APawn* Pawn=UGameplayStatics::GetPlayerPawn(this,0);
    ACharacter* Character=Cast<ACharacter>(Pawn);
    if(!Character) return;
    const FVector Delta=Character->GetActorLocation()-GetActorLocation();
    const float Dist=Delta.Size2D();
    if(Dist>HazardRadius) return;
    const float Strength=1.f-FMath::Clamp(Dist/HazardRadius,0.f,1.f);
    FVector Tangent(-Delta.Y,Delta.X,0.f);
    Tangent=Tangent.GetSafeNormal();
    FVector Pull=-FVector(Delta.X,Delta.Y,0.f).GetSafeNormal();
    Character->LaunchCharacter((Tangent*460.f+Pull*270.f+FVector(0,0,580.f))*Strength,false,false);
    UGameplayStatics::ApplyDamage(Character,DamagePerSecond*Step*(.4f+Strength),nullptr,this,nullptr);
}
