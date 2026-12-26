#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZLootTypes.h"
#include "DZLootContainer.generated.h"
class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class AHorrorPlayer;

/** Deterministically seeded, one-time searchable container with savegame persistence. */
UCLASS()
class HORRORGAME_API ADZLootContainer : public AActor
{
    GENERATED_BODY()
public:
    ADZLootContainer();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") int32 ContainerId=-1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot") EDZContainerKind Kind=EDZContainerKind::Cupboard;
    UFUNCTION(BlueprintPure, Category="Loot") bool IsOpened() const {return bOpened;}
    UFUNCTION(BlueprintPure, Category="Loot") FString GetDescription() const;
    UFUNCTION(BlueprintCallable, Category="Loot") bool Search(AHorrorPlayer* Player);
protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Interaction;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Door;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Handle;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Glow;
    bool bOpened=false;
    FString LootReceipt;
    void BuildAppearance();
    void Deliver(AHorrorPlayer* Player, EDZLootItem Item, int32 Quantity);
};
