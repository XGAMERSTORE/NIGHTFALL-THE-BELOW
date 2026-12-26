#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZVehicle.h"
#include "DZGarage.generated.h"
class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;
class AHorrorPlayer;

/** Small discoverable workshop. Repairs/rearms nearby vehicles and sells persistent vehicle unlocks. */
UCLASS()
class HORRORGAME_API ADZGarage : public AActor
{
    GENERATED_BODY()
public:
    ADZGarage();
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Garage") int32 GarageId=-1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Garage") EDZVehicleType Stock=EDZVehicleType::Buggy;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Garage") int32 Price=700;
    UFUNCTION(BlueprintPure,Category="Garage") FString GetInteractionDescription() const;
    UFUNCTION(BlueprintCallable,Category="Garage") bool Interact(AHorrorPlayer* Player,ADZVehicle* CurrentVehicle=nullptr);
protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Interaction;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Terminal;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Signal;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Sign;
    UPROPERTY() TObjectPtr<ADZVehicle> StoredVehicle;
    bool bPurchased=false;
    ADZVehicle* FindServiceVehicle() const;
    ADZVehicle* SpawnGarageVehicle();
};
