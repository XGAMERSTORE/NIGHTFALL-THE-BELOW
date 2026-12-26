#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZSabrinaMagicFX.generated.h"
class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;

/** Lightweight authored spell light/beam effect. Production Niagara effects may replace it. */
UCLASS()
class HORRORGAME_API ADZSabrinaMagicFX : public AActor
{
    GENERATED_BODY()
public:
    ADZSabrinaMagicFX();
    virtual void Tick(float DeltaSeconds) override;
    void SetupSpell(FVector Target, FLinearColor Tint, float Radius=1.f);
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> FXRoot;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Orb;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Beam;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Halo;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Radiance;
    float Age=0.f;
    float Size=1.f;
    float BeamLength=0.f;
};
