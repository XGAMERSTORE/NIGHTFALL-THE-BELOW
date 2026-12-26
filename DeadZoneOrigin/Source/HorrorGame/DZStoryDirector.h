#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZStoryDirector.generated.h"
class AHorrorPlayer;
class ADZStoryNPC;
class AHorrorSpawner;
class UStaticMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;

/** Parallel narrative quest: Sabrina, Greendale, ritual stones, Riverdale and corrupted mega nest. */
UCLASS()
class HORRORGAME_API ADZStoryDirector : public AActor
{
    GENERATED_BODY()
public:
    ADZStoryDirector();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    UFUNCTION(BlueprintPure, Category="Story") FString GetQuestText() const;
    UFUNCTION(BlueprintPure, Category="Story") FString GetTownNameAt(const FVector& Position) const;
    UFUNCTION(BlueprintPure, Category="Story") int32 GetQuestStage() const {return QuestStage;}
    UFUNCTION(BlueprintCallable, Category="Story") void TryInteract(AHorrorPlayer* Player);
    UFUNCTION(BlueprintPure, Category="Story") FVector GetQuestLocation() const;
    UFUNCTION(BlueprintPure, Category="Story") bool IsComplete() const {return QuestStage>=7;}
    static FVector2D GreendaleLocation() {return FVector2D(-155000.f,290000.f);}
    static FVector2D RiverdaleLocation() {return FVector2D(305000.f,210000.f);}
private:
    void SaveQuest();
    void CompleteStage(int32 NewStage, AHorrorPlayer* Player, const FString& Notice);
    void SpawnResidents();
    void SpawnRitualStones();
    void ChooseNestTarget();
    FVector GroundAt(float X,float Y) const;
    UPROPERTY() TArray<TObjectPtr<ADZStoryNPC>> Residents;
    UPROPERTY() TArray<TObjectPtr<AActor>> RitualStones;
    int32 QuestStage=0;
    int32 RitualMask=0;
    int32 TargetNestId=-1;
};
