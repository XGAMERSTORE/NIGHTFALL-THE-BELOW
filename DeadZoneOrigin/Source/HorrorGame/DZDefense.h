#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZDefense.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UENUM(BlueprintType)
enum class EDZDefenseType : uint8
{
    AutoTurret UMETA(DisplayName="Automatická věž"),
    Barricade UMETA(DisplayName="Obranná barikáda")
};

/** Player-built world defenses. Autoturrets use visibility traces to avoid shooting through scenery. */
UCLASS()
class HORRORGAME_API ADZDefense : public AActor
{
    GENERATED_BODY()
public:
    ADZDefense();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense") EDZDefenseType DefenseType = EDZDefenseType::AutoTurret;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense") float DetectionRadius = 4500.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense") float FireInterval = .3f;
    UFUNCTION(BlueprintPure) float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
    UFUNCTION(BlueprintPure) bool IsOperational() const { return Health > 0.f; }
    virtual float TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> BaseCollision;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Pedestal;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> TurretHead;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GunBarrel;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Indicator;
    float MaxHealth = 420.f;
    float Health = 420.f;
    float FireClock = 0.f;
    void AcquireAndFire();
};
