#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "DZVehicle.generated.h"

class AHorrorPlayer;
class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UPointLightComponent;

UENUM(BlueprintType)
enum class EDZVehicleType : uint8
{
    Buggy UMETA(DisplayName="Průzkumná buggy"),
    ArmoredTruck UMETA(DisplayName="Obrněný nákladní vůz"),
    Helicopter UMETA(DisplayName="Vrtulník")
};

/** Lightweight arcade vehicle pawn: drivable on a flat generated terrain, flyable helicopter, armed. */
UCLASS()
class HORRORGAME_API ADZVehicle : public APawn
{
    GENERATED_BODY()
public:
    ADZVehicle();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual float TakeDamage(float Damage,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle") EDZVehicleType VehicleType=EDZVehicleType::Buggy;
    UFUNCTION(BlueprintCallable) bool Enter(AHorrorPlayer* NewDriver);
    UFUNCTION(BlueprintCallable) void Exit();
    UFUNCTION(BlueprintCallable) void ServiceAtGarage();
    void VisitGarage();
    UFUNCTION(BlueprintPure) AHorrorPlayer* GetDriver() const { return Driver; }
    UFUNCTION(BlueprintPure) float GetHealth() const { return Health; }
    UFUNCTION(BlueprintPure) float GetMaxHealth() const { return MaxHealth; }
    UFUNCTION(BlueprintPure) float GetSpeedKmh() const { return FMath::Abs(Speed)*.036f; }
    UFUNCTION(BlueprintPure) int32 GetVehicleAmmo() const { return Ammo; }
    UFUNCTION(BlueprintPure) bool IsAircraft() const { return VehicleType == EDZVehicleType::Helicopter; }
    UFUNCTION(BlueprintPure) FString VehicleName() const;
protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Collision;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Lights;
    UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    UPROPERTY() TObjectPtr<AHorrorPlayer> Driver;
    float Speed=0.f;
    float VerticalSpeed=0.f;
    float Throttle=0.f;
    float Steering=0.f;
    float Lift=0.f;
    float MouseSteer=0.f;
    float LookPitchValue=0.f;
    float Health=1000.f;
    float MaxHealth=1000.f;
    float WeaponClock=0.f;
    int32 Ammo=150;
    bool bBoost=false;
    bool bFiring=false;
    float RotorAngle=0.f;
    void BuildVisuals();
    void SetPart(int32 Index,const TCHAR* Shape,const FVector& Position,const FVector& Scale,const FLinearColor& Tint,const FRotator& Rotation=FRotator::ZeroRotator);
    void DriveForward(float Value);
    void DriveSide(float Value);
    void DriveLift(float Value);
    void DriveMouse(float Value);
    void LookUp(float Value);
    void BeginBoost();
    void EndBoost();
    void StartFire();
    void StopFire();
    void FireWeapon();
    void ReloadWeapon();
    void GroundSnap(float DeltaSeconds);
};
