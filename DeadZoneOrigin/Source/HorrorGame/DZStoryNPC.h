#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZStoryNPC.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class AHorrorEnemy;
class AHorrorWorldDirector;
class ADZWeatherDirector;

/** Lightweight gameplay activity states. Full skeletal animation is a separate art task. */
UENUM(BlueprintType)
enum class EDZCitizenActivity : uint8
{
    Idle,
    Walking,
    Sheltering,
    Fleeing,
    Talking,
    Socializing,
    Working
};

UENUM(BlueprintType)
enum class EDZCitizenRole : uint8
{
    Resident,
    Guard,
    Medic,
    Merchant,
    Witch
};

/** Dynamic town resident: short patrols, weather sheltering and zombie threat avoidance. */
UCLASS()
class HORRORGAME_API ADZStoryNPC : public AActor
{
    GENERATED_BODY()
public:
    ADZStoryNPC();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Story") FString CharacterName=TEXT("Obyvatel");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Story") FString Dialogue=TEXT("Zůstaň ve střehu.");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Story") bool bWitch=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Story") bool bGreendale=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|AI") bool bCanWander=true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|AI") bool bQuestGiver=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|AI") EDZCitizenRole Occupation=EDZCitizenRole::Resident;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|AI", meta=(ClampMin="100",ClampMax="3500")) float WanderRadiusCm=1800.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|AI", meta=(ClampMin="30",ClampMax="260")) float WalkingSpeedCm=115.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|AI", meta=(ClampMin="400",ClampMax="6500")) float DangerRadiusCm=2400.f;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Citizen|AI") EDZCitizenActivity CurrentActivity=EDZCitizenActivity::Idle;
    UFUNCTION(BlueprintPure, Category="Story") FString GetNameAndDialogue() const;
    UFUNCTION(BlueprintPure, Category="Citizen|AI") FString GetActivityName() const;
    UFUNCTION(BlueprintPure, Category="Citizen|Animation") bool HasRiggedAnimations() const { return bHasRiggedAnimations; }
    // D6: locomotion uses real pose blending only when BS_TownLocomotion was imported.
    UFUNCTION(BlueprintPure, Category="Citizen|Animation") bool HasBlendSpaceLocomotion() const { return bUsingBlendSpace; }
    UFUNCTION(BlueprintPure, Category="Citizen|Animation") float GetAnimationSpeedCm() const { return SmoothedAnimationSpeed; }
    UFUNCTION(BlueprintPure, Category="Citizen|AI") bool IsUsingNavMesh() const { return bUsingNavMesh; }
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|AI") bool bPreferNavMesh=true;
    // Imported rig must share the skeleton of the idle / walk / run clips.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|Animation") bool bAllowRiggedResident=true;
    // D7 imported CC0 humans take priority over D6 segmented placeholder models.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|Animation") bool bPreferD7Characters=true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Citizen|Animation") float D7ModelYawDegrees=-90.f;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Citizen|Animation") bool bUsingD7Art=false;
    UFUNCTION(BlueprintPure, Category="Citizen|Animation") bool IsUsingD7Art() const { return bUsingD7Art; }

private:
    void FindThreat();
    void FindSocialPartner();
    void UpdateSocialInteraction(float DeltaTime);
    void MoveToWork(float DeltaTime);
    void SelectWanderPoint();
    void MoveTowards(const FVector& Destination, float Speed, float DeltaTime);
    FVector GroundPoint(const FVector& Position) const;
    void FaceDirection(const FVector& Direction, float DeltaTime);
    void UpdateAnimation(float DeltaTime, bool bMoving);
    FVector PickShelter() const;
    void ConfigureCharacterVisuals();
    FVector NextNavigationWaypoint(const FVector& Destination, float DeltaTime);

    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ArmPivotL;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ArmPivotR;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> LegPivotL;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> LegPivotR;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ArmL;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ArmR;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LegL;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LegR;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> RiggedBody;
    UPROPERTY() TObjectPtr<UAnimSequence> IdleAnimation;
    UPROPERTY() TObjectPtr<UAnimSequence> WalkAnimation;
    UPROPERTY() TObjectPtr<UAnimSequence> RunAnimation;
    UPROPERTY() TObjectPtr<UAnimSequence> CurrentAnimation;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Nameplate;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> MagicGlow;
    UPROPERTY() TObjectPtr<AHorrorWorldDirector> Terrain;
    UPROPERTY() TObjectPtr<ADZWeatherDirector> Weather;
    TWeakObjectPtr<AHorrorEnemy> NearestThreat;
    TWeakObjectPtr<ADZStoryNPC> SocialPartner;
    FRandomStream RoutineRandom;
    FVector Home=FVector::ZeroVector;
    FVector Target=FVector::ZeroVector;
    FVector Shelter=FVector::ZeroVector;
    FVector WorkAnchor=FVector::ZeroVector;
    FVector BodyBase=FVector::ZeroVector;
    float Time=0.f;
    float AnimationPhase=0.f;
    float DecisionClock=0.f;
    float DangerScanClock=0.f;
    float SocialSearchClock=0.f;
    float SocialClock=0.f;
    float SocialGesturePhase=0.f;
    float LastMeasuredSpeedCm=0.f;
    float SmoothedAnimationSpeed=0.f;
    float SpeedCm=0.f;
    float FleeMemory=0.f;
    float StuckClock=0.f;
    bool bHasImportedStaticMesh=false;
    bool bHasRiggedAnimations=false;
    bool bUsingBlendSpace=false;
    bool bUsingNavMesh=false;
    float LocomotionBlend=0.f;
    float NavRepathClock=0.f;
    TArray<FVector> NavWaypoints;
    int32 NavWaypointIndex=0;
    FVector CachedNavDestination=FVector::ZeroVector;
};
