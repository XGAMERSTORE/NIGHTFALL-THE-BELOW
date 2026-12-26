#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DeadZoneSaveGame.generated.h"

UCLASS()
class HORRORGAME_API UDeadZoneSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) TArray<int32> DestroyedNestIds;
    // Stable weak point keys for unfinished mega nest missions.
    // Key = NestId * 32 + (inner ? 16 : 0) + GrowthIndex, 0 <= GrowthIndex < 16.
    UPROPERTY(SaveGame) TArray<int32> DestroyedMegaGrowthIds;
    UPROPERTY(SaveGame) bool bCoreDestroyed = false;
    UPROPERTY(SaveGame) int32 SabrinaQuestStage=0;
    UPROPERTY(SaveGame) int32 SabrinaRitualMask=0;
    UPROPERTY(SaveGame) int32 SabrinaTargetNestId=-1;
    // The additional economy state is opt-in for backwards-compatible old saves.
    UPROPERTY(SaveGame) bool bEconomyInitialized = false;
    UPROPERTY(SaveGame) TArray<int32> OpenedCacheIds;
    UPROPERTY(SaveGame) TArray<int32> PurchasedGarageIds;
    UPROPERTY(SaveGame) int32 Credits = 400;
    UPROPERTY(SaveGame) int32 RifleMagazine = 32;
    UPROPERTY(SaveGame) int32 RifleReserve = 320;
    UPROPERTY(SaveGame) int32 PistolMagazine = 15;
    UPROPERTY(SaveGame) int32 PistolReserve = 60;
    UPROPERTY(SaveGame) int32 MedkitsStored = 4;
    UPROPERTY(SaveGame) int32 GrenadesStored = 9;
    UPROPERTY(SaveGame) int32 PlatesStored = 2;
    UPROPERTY(SaveGame) int32 TurretsStored = 4;
    UPROPERTY(SaveGame) int32 BarriersStored = 6;
    UPROPERTY(SaveGame) int32 SparePartsStored = 0;
    UPROPERTY(SaveGame) int32 VestInBag = 0;
    UPROPERTY(SaveGame) int32 HelmetInBag = 0;
    UPROPERTY(SaveGame) int32 BackpackInBag = 0;
    UPROPERTY(SaveGame) int32 VestTier = 0;
    UPROPERTY(SaveGame) int32 HelmetTier = 0;
    UPROPERTY(SaveGame) int32 BackpackTier = 0;
    UPROPERTY(SaveGame) float VestCondition = 0.f;
    UPROPERTY(SaveGame) float HelmetCondition = 0.f;
};
