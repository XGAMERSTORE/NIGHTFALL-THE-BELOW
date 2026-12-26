#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HorrorGameMode.generated.h"
class AHorrorSpawner;
class AHorrorCore;
class AHorrorWorldDirector;
UCLASS()
class HORRORGAME_API AHorrorGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHorrorGameMode();
    virtual void StartPlay() override;
    UPROPERTY(BlueprintReadOnly, Category="Mission") int32 SpawnersRemaining=0;
    UPROPERTY(BlueprintReadOnly, Category="Mission") int32 SpawnersTotal=0;
    UFUNCTION(BlueprintPure) AHorrorCore* GetCore() const { return Core; }
    UFUNCTION(BlueprintPure) bool IsVictory() const { return bVictory; }
    UFUNCTION(BlueprintPure) bool IsCoreExposed() const { return bCoreExposed; }
protected:
    virtual void BeginPlay() override;
    UFUNCTION() void OnSpawnerDestroyed(AHorrorSpawner* Spawner);
    UFUNCTION() void OnCoreDestroyed();
    UFUNCTION(BlueprintImplementableEvent,Category="Cinematics") void OnAllSpawnersDestroyed();
    UFUNCTION(BlueprintImplementableEvent,Category="Cinematics") void OnVictory();
    UPROPERTY() TObjectPtr<AHorrorCore> Core;
    UPROPERTY() TObjectPtr<AHorrorWorldDirector> WorldDirector;
    bool bVictory=false;
    bool bCoreExposed=false;
};
