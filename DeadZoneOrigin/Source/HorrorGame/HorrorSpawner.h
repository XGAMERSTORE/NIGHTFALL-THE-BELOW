#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorEnemy.h"
#include "TimerManager.h"
#include "HorrorSpawner.generated.h"
class UStaticMeshComponent;
class UPointLightComponent;
class ADZMegaNestZone;
class AHorrorWorldDirector;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpawnerDestroyed, AHorrorSpawner*, Spawner);
UCLASS()
class HORRORGAME_API AHorrorSpawner : public AActor
{
    GENERATED_BODY()
public:
    AHorrorSpawner();
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objectives") int32 NestId = -1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner") TArray<TSubclassOf<AHorrorEnemy>> EnemyClasses;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner") TArray<EEnemySpecies> SpeciesPool;
    UPROPERTY(EditAnywhere, Category="Spawner") float MaxHealth = 1200.f;
    UPROPERTY(EditAnywhere, Category="Spawner") float SpawnInterval = 4.2f;
    UPROPERTY(EditAnywhere, Category="Spawner") int32 MaxAlive = 7;
    UPROPERTY(EditAnywhere, Category="Spawner") float SpawnRadius = 1100.f;
    UPROPERTY(EditAnywhere, Category="Spawner") float ActivationRange = 15000.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mega Nest") bool bMegaNest = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mega Nest") int32 DefenseNodeCount = 5;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mega Nest") float ZoneRadius = 6200.f;
    UPROPERTY(BlueprintAssignable) FOnSpawnerDestroyed OnSpawnerDestroyed;
    virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer) override;
    UFUNCTION(BlueprintPure) float GetHealthPercent() const { return MaxHealth > 0 ? Health / MaxHealth : 0; }
    UFUNCTION(BlueprintPure) bool IsMegaNestLocked() const;
    UFUNCTION(BlueprintPure) ADZMegaNestZone* GetMegaZone() const { return MegaZone.Get(); }
protected:
    virtual void BeginPlay() override;
    void SpawnTick();
    UFUNCTION() void HandleEnemyDied(AHorrorEnemy* Enemy);
    void DestroySpawner();
    void InitializeMegaNest();
    void UpdateMegaNestState();
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Base;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Tumor;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> OuterShell;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> InnerChamber;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SpineCrown;
    UPROPERTY() TObjectPtr<ADZMegaNestZone> MegaZone;
    UPROPERTY() TObjectPtr<AHorrorWorldDirector> TerrainDirector;
    int32 LastMegaPhase=-1;
    float Health = 0.f;
    int32 Alive = 0;
    FTimerHandle SpawnTimer;
};
