#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorCore.generated.h"
class UStaticMeshComponent;
class UPointLightComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCoreDestroyed);
UCLASS()
class HORRORGAME_API AHorrorCore : public AActor
{
    GENERATED_BODY()
public:
    AHorrorCore();
    UPROPERTY(EditAnywhere, Category="Core") float MaxHealth = 6500.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Core") bool bEmbeddedNestCore = false;
    UPROPERTY(BlueprintAssignable) FOnCoreDestroyed OnCoreDestroyed;
    UFUNCTION(BlueprintCallable) void SetVulnerable(bool bNewVulnerable);
    UFUNCTION(BlueprintPure) bool IsVulnerable() const { return bVulnerable; }
    UFUNCTION(BlueprintPure) float GetHealthFraction() const { return MaxHealth > 0 ? Health/MaxHealth : 0; }
    virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer) override;
protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Spire;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Heart;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Aura;
    float Health = 0.f;
    bool bVulnerable = false;
};
