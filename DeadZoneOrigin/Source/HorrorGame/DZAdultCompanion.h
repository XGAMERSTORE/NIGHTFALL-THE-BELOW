#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZAdultCompanion.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** An ordinary, living, explicitly adult survivor. Never an infected NPC. */
UCLASS()
class HORRORGAME_API ADZAdultCompanion : public AActor
{
    GENERATED_BODY()
public:
    ADZAdultCompanion();
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintPure, Category="Adult Narrative")
    int32 GetRelationshipStage() const { return RelationshipStage; }
    UFUNCTION(BlueprintPure, Category="Adult Narrative")
    bool CanOfferPrivateMoment() const { return RelationshipStage >= 3; }
    UFUNCTION(BlueprintCallable, Category="Adult Narrative")
    FString Talk(int32 DestroyedNests);
    UFUNCTION(BlueprintPure, Category="Adult Narrative")
    FString GetCompanionName() const { return TEXT("Mara (28)"); }

private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Torso;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ArmL;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ArmR;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LegL;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LegR;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Nameplate;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SafehouseFloor;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SafehouseRoof;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> PrivacyPanel;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SupplyBox;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Lantern;
    int32 RelationshipStage=0;
};
