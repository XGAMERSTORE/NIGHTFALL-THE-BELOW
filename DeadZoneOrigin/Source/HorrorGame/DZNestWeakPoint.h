#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZNestWeakPoint.generated.h"

class USphereComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
class ADZNestWeakPoint;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNestGrowthDestroyed, ADZNestWeakPoint*, Growth, int32, GrowthIndex);

/** A shootable organic growth which controls a mega-nest's outer/inner shield. */
UCLASS()
class HORRORGAME_API ADZNestWeakPoint : public AActor
{
    GENERATED_BODY()
public:
    ADZNestWeakPoint();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Nest") bool bInnerGrowth = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Nest") int32 NestId = -1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Nest") int32 GrowthIndex = -1;
    UPROPERTY(BlueprintAssignable, Category="Nest") FOnNestGrowthDestroyed OnGrowthDestroyed;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Nest") float MaxHealth = 350.f;
    UFUNCTION(BlueprintPure, Category="Nest") float GetHealthFraction() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
    UFUNCTION(BlueprintPure, Category="Nest") bool IsGrowthProtected() const { return bProtected; }
    UFUNCTION(BlueprintCallable, Category="Nest") void SetGrowthProtected(bool bNewProtected);
    virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer) override;
protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> HitShape;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> OrganicGrowth;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> PulseLight;
    float Health = 350.f;
    bool bProtected = false;
};
