#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorPulse.generated.h"
class UStaticMeshComponent;
class UPointLightComponent;
UCLASS()
class HORRORGAME_API AHorrorPulse : public AActor
{
    GENERATED_BODY()
public:
    AHorrorPulse();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void SetBlastColor(FLinearColor Color);
protected:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Sphere;
    UPROPERTY() TObjectPtr<UPointLightComponent> Flash;
    float Lifetime = 0.f;
};
