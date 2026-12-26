#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HorrorEnemy.generated.h"
class UStaticMeshComponent;
class UPointLightComponent;
class ADZDefense;
class USkeletalMesh;
class UAnimInstance;
class UAnimSequence;
UENUM(BlueprintType)
enum class EEnemySpecies : uint8 { ZombieHuman, ZombieDog, ZombieCrow, ZombieDeer, Mutant };
class AHorrorEnemy;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyDied, AHorrorEnemy*, Enemy);
UCLASS()
class HORRORGAME_API AHorrorEnemy : public ACharacter
{
    GENERATED_BODY()
public:
    AHorrorEnemy();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Infection") EEnemySpecies Species = EEnemySpecies::ZombieHuman;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat") float MaxHealth = 100.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat") float AttackDamage = 14.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat") float AttackRange = 150.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat") float AttackCooldown = 1.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI") float DetectionRange = 6500.f;
    /** Assign a properly licensed, fully rigged creature mesh in a Blueprint subclass.
        If missing, the original segmented procedural mesh is used. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Infection | Cinematic Art")
    TSoftObjectPtr<USkeletalMesh> OptionalRiggedEnemy;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Infection | Cinematic Art")
    TSubclassOf<UAnimInstance> OptionalEnemyAnimClass;
    UPROPERTY(BlueprintAssignable, Category="Events") FOnEnemyDied OnEnemyDied;
    virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer) override;
    virtual void Tick(float DeltaTime) override;
    UFUNCTION(BlueprintPure) bool IsDead() const { return bDead; }
    UFUNCTION(BlueprintCallable, Category="Magic") void ApplyTimeSnare(float Seconds);
    UFUNCTION(BlueprintCallable, Category="Magic") void ApplyIllusion(FVector TargetPoint, float Seconds);
protected:
    virtual void BeginPlay() override;
    void ConfigureSpecies();
    bool ConfigureDetailedArt();
    void AnimateDetailedArt(float DeltaTime);
    void UpdateD8RigAnimation(float DeltaTime);
    void PlayD8RigAnimation(UAnimSequence* Clip, bool bLoop);
    void Die();
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> InfectionGlow;
    UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Limbs;
    float Health = 100.f;
    TWeakObjectPtr<ADZDefense> NearbyDefense;
    float DefenseScanTimer = 0.f;
    float ModelTime = 0.f;
    float DeathPose = 0.f;
    float HurtVisual = 0.f;
    bool bHasDetailedArt = false;
    bool bUsingRiggedArt = false;
    bool bD8AnimatedRig = false;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8Idle;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8Walk;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8Run;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8Attack;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8Hit;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8Death;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8Current;
    float D8ActionSeconds = 0.f;
    float AttackTimer = 0.f;
    float WanderTimer = 0.f;
    bool bDead = false;
    float TimeSnareSeconds=0.f;
    float IllusionSeconds=0.f;
    FVector IllusionPoint=FVector::ZeroVector;
};
