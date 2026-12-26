#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZTornado.generated.h"
class USceneComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
/** Grounded, visibly rotating funnel. Applies damage and swirling impulses to nearby characters. */
UCLASS()
class HORRORGAME_API ADZTornado : public AActor
{
    GENERATED_BODY()
public:
    ADZTornado();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tornado") float HazardRadius=1750.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tornado") float DamagePerSecond=9.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tornado") float Lifetime=48.f;
private:
    void CreateFunnel();
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Funnel;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> StormGlow;
    float Age=0.f;
    float HitTimer=0.f;
};
