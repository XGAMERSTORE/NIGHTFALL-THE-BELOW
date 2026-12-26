#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DZSabrinaCompanion.generated.h"

class AHorrorPlayer;
class AHorrorEnemy;
class UPointLightComponent;
class UTextRenderComponent;
class UStaticMeshComponent;
class USkeletalMesh;
class UAnimInstance;
class UAnimSequence;

/** Magical combat ally. Narrative/romance 18+ systems never involve this character. */
UENUM(BlueprintType)
enum class EDZSabrinaSpell : uint8
{
    Hellfire, Lightning, Telekinesis, Healing, Protection, Chronostasis,
    Exorcism, WitchSight, AstralProjection, Teleportation, Levitation, Illusion,
    Resurrection, Weather, Ritual
};

UCLASS(Blueprintable)
class HORRORGAME_API ADZSabrinaCompanion : public ACharacter
{
    GENERATED_BODY()
public:
    ADZSabrinaCompanion();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer) override;

    UFUNCTION(BlueprintPure, Category="Sabrina") float GetMagic() const { return Magic; }
    UFUNCTION(BlueprintPure, Category="Sabrina") float GetHealth() const { return Health; }
    UFUNCTION(BlueprintPure, Category="Sabrina") bool IsFollowing() const { return bFollowing; }
    UFUNCTION(BlueprintPure, Category="Sabrina") FString GetCurrentSpellName() const;
    UFUNCTION(BlueprintPure, Category="Sabrina") FString GetMagicStatus() const { return MagicStatus; }
    UFUNCTION(BlueprintPure, Category="Sabrina") bool IsAvailable() const { return bAvailable; }
    UFUNCTION(BlueprintCallable, Category="Sabrina") void CycleSpell();
    UFUNCTION(BlueprintCallable, Category="Sabrina") void ToggleFollow();
    UFUNCTION(BlueprintCallable, Category="Sabrina") void SummonNearPlayer();
    UFUNCTION(BlueprintCallable, Category="Sabrina") bool CastSelectedSpell();
    UFUNCTION(BlueprintCallable, Category="Sabrina") bool TryResurrect(AHorrorPlayer* Patient);

    /** Set a licensed/owned rigged MetaHuman-style mesh in a Blueprint subclass for cinematic fidelity. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sabrina | Cinematic")
    TSoftObjectPtr<USkeletalMesh> OptionalCinematicMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sabrina | Cinematic")
    TSubclassOf<UAnimInstance> OptionalAnimationClass;

    /** Optional matching animations for a custom Sabrina rig. Both clips MUST use the rig skeleton. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sabrina | Cinematic")
    TSoftObjectPtr<UAnimSequence> OptionalIdleAnimation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sabrina | Cinematic")
    TSoftObjectPtr<UAnimSequence> OptionalWalkAnimation;

    /** When D7 Hiker was imported, prefer its realistic human proportions over blocky art. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sabrina | Cinematic")
    bool bUseD7HumanFallback=true;

    /** True only when a playable rig and animations were validated. */
    UFUNCTION(BlueprintPure, Category="Sabrina | Cinematic")
    bool IsCinematicMeshActive() const { return bDetailedArt && bValidatedSkeletalAnimation; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UStaticMeshComponent> Torso;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UStaticMeshComponent> Hair;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UStaticMeshComponent> ArmL;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UStaticMeshComponent> ArmR;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UStaticMeshComponent> LegL;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UStaticMeshComponent> LegR;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UStaticMeshComponent> Spellbook;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UPointLightComponent> HandGlow;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sabrina | Art") TObjectPtr<UTextRenderComponent> Nameplate;

private:
    AHorrorPlayer* FindPlayer() const;
    AHorrorEnemy* FindEnemy(float MaxDistance) const;
    AActor* FindInfectedNest(float MaxDistance) const;
    bool CastSpell(EDZSabrinaSpell Spell, bool bManual);
    void PutMagicEffect(FVector Start, FVector End, FLinearColor Color, float Size=1.f);
    void ConfigureArt();
    void AnimateArt(float Dt);
    void UpdateCinematicAnimation(float DeltaSeconds);
    void AIAction();
    float Health=340.f;
    float Magic=100.f;
    float AiTimer=.7f;
    float SpellCooldown=0.f;
    float ReviveCooldown=0.f;
    float StunnedSeconds=0.f;
    float MotionSeconds=0.f;
    float MagicNoticeSeconds=0.f;
    float FlySeconds=0.f;
    int32 SpellIndex=0;
    bool bFollowing=true;
    bool bAvailable=true;
    bool bDetailedArt=false;
    bool bValidatedSkeletalAnimation=false;
    bool bCinematicWalking=false;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> CinematicIdle;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> CinematicWalk;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> CinematicCast;
    float CinematicCastTimeLeft=0.f;
    FString MagicStatus=TEXT("Sabrina připravena");
};
