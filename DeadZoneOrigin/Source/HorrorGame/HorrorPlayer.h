#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DZLootTypes.h"
#include "HorrorPlayer.generated.h"
class UCameraComponent;
class USpringArmComponent;
class USkeletalMesh;
class UAnimInstance;
class UAnimSequence;
class USpotLightComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class ADZVehicle;
class ADZAdultCompanion;
class ADZSabrinaCompanion;
class ADZLootContainer;
class ADZGarage;
UCLASS()
class HORRORGAME_API AHorrorPlayer : public ACharacter
{
    GENERATED_BODY()
public:
    AHorrorPlayer();
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer) override;
    UFUNCTION(BlueprintPure) float GetHealth() const { return Health; }
    UFUNCTION(BlueprintPure) float GetMaxHealth() const { return MaxHealth; }
    UFUNCTION(BlueprintPure) float GetMagicCharge() const {return MagicCharge;}
    UFUNCTION(BlueprintPure) float GetMagicCooldown() const {return MagicCooldown;}
    UFUNCTION(BlueprintPure) FString GetMagicSpellName() const;
    UFUNCTION(BlueprintPure) bool HasHeroRig() const {return bD8RiggedPlayer;}
    UFUNCTION(BlueprintPure) float GetStamina() const { return Stamina; }
    UFUNCTION(BlueprintPure) int32 GetAmmo() const { return bPistolSelected?PistolLoaded:Ammo; }
    UFUNCTION(BlueprintPure) int32 GetReserveAmmo() const { return bPistolSelected?PistolReserve:ReserveAmmo; }
    UFUNCTION(BlueprintPure) bool IsPistolSelected() const {return bPistolSelected;}
    UFUNCTION(BlueprintPure) bool IsReloading() const {return bReloading;}
    UFUNCTION(BlueprintPure) float ReloadSecondsLeft() const {return ReloadTimeLeft;}
    UFUNCTION(BlueprintPure) FString CurrentWeapon() const {return bPistolSelected?TEXT("PISTOLE 9mm"):TEXT("ÚTOČNÁ PUŠKA");}
    UFUNCTION(BlueprintPure) int32 GetCredits() const {return Credits;}
    UFUNCTION(BlueprintPure) int32 GetVestTier() const {return VestTier;}
    UFUNCTION(BlueprintPure) int32 GetHelmetTier() const {return HelmetTier;}
    UFUNCTION(BlueprintPure) int32 GetBackpackTier() const {return BackpackTier;}
    UFUNCTION(BlueprintPure) int32 GetArmorPlates() const {return ArmorPlates;}
    UFUNCTION(BlueprintPure) float GetVestCondition() const {return VestCondition;}
    UFUNCTION(BlueprintPure) float GetHelmetCondition() const {return HelmetCondition;}
    UFUNCTION(BlueprintPure) bool IsInventoryVisible() const {return bInventoryVisible;}
    UFUNCTION(BlueprintPure) bool IsWorldMapVisible() const {return bWorldMapVisible;}
    UFUNCTION(BlueprintPure) FString GetInventorySummary() const;
    UFUNCTION(BlueprintPure) FString GetInteractionHint() const;
    UFUNCTION(BlueprintPure) FString GetLootMessage() const {return LootMessage;}
    UFUNCTION(BlueprintPure) float GetLootMessageSeconds() const {return LootMessageTime;}
    UFUNCTION(BlueprintCallable) void ReceiveLoot(EDZLootItem Item,int32 Amount);
    UFUNCTION(BlueprintCallable) bool TrySpendCredits(int32 Amount);
    UFUNCTION(BlueprintCallable) bool TryUseSpareParts(int32 Amount);
    UFUNCTION(BlueprintCallable) void ShowLootMessage(const FString& Message);
    UFUNCTION(BlueprintCallable) void SaveProgress();
    UFUNCTION(BlueprintPure) int32 GetGrenades() const { return Grenades; }
    UFUNCTION(BlueprintPure) int32 GetMedkits() const { return Medkits; }
    UFUNCTION(BlueprintPure) bool IsDead() const { return bDead; }
    UFUNCTION(BlueprintPure) bool IsGrappling() const { return bGrappling; }
    UFUNCTION(BlueprintCallable) void AddSupplies();
    UFUNCTION(BlueprintCallable, Category="Sabrina") void RestoreMagicHealth(float Amount);
    UFUNCTION(BlueprintCallable, Category="Sabrina") void GrantWitchShield(float Seconds);
    UFUNCTION(BlueprintPure, Category="Sabrina") float GetWitchShieldSeconds() const {return WitchShieldSeconds;}
    UFUNCTION(BlueprintCallable) void ActivateGlider();
    UFUNCTION(BlueprintCallable) void PrepareForVehicle();
    UFUNCTION(BlueprintPure) bool IsGliding() const { return bGliding; }
    UFUNCTION(BlueprintPure) int32 GetTurretKits() const { return TurretKits; }
    UFUNCTION(BlueprintPure) int32 GetBarrierKits() const { return BarrierKits; }
    // Optional 18+ story settings. No explicit sexual imagery/animation is included.
    UFUNCTION(BlueprintPure, Category="Mature Story") bool MatureStoryEnabled() const { return bMatureStoryEnabled; }
    UFUNCTION(BlueprintPure, Category="Mature Story") bool IsUnclothed() const { return bUnclothed; }
    UFUNCTION(BlueprintPure, Category="Mature Story") bool IsPrivateMomentPlaying() const { return bPrivateMomentPlaying; }
    UFUNCTION(BlueprintPure, Category="Mature Story") FString GetMatureStoryMessage() const { return MatureStoryMessage; }
    UFUNCTION(BlueprintPure, Category="Mature Story") float GetMatureMessageSeconds() const { return MatureMessageSeconds; }
    UFUNCTION(BlueprintPure, Category="Mature Story") bool IsMaraNear() const;

protected:
    virtual void BeginPlay() override;
    void MoveForward(float Value);
    void MoveRight(float Value);
    void LookYaw(float Value);
    void LookPitch(float Value);
    void StartJump();
    void EndJump();
    void BeginSprint();
    void EndSprint();
    void BeginShoot();
    void EndShoot();
    void Fire();
    void Reload();
    void FinishReload();
    void SelectRifle();
    void SelectPistol();
    void SearchNearby();
    void InteractStory();
    void CycleWeatherPreview();
    void SummonTornadoPreview();
#if WITH_EDITOR
    void DebugVisitStoryTowns();
#endif
    void InteractArchitecture();
    void ToggleInventory();
    void ToggleWorldMap();
    void EquipFoundArmor();
    void ApplyArmorPlate();
    void LoadProgress();
    void Grenade();
    void Heal();
    void ToggleFlashlight();
    void Grapple();
    void StopGrapple();
    void Restart();
    void TogglePerspective();
    void ToggleMatureStory();
    void TalkToMara();
    void RequestPrivateMoment();
    void FinishPrivateMoment();
    void ToggleUnclothed();
    void ApplyUnclothedAppearance();
    void ShowMatureMessage(const FString& Message, float Seconds=6.f);
    ADZAdultCompanion* NearbyAdultCompanion() const;

    void GraphicsEpic();
    void GraphicsCinematic();
    void TickMagic(float Dt);
    void CycleSabrinaSpell();
    void CommandSabrinaCast();
    void CommandSabrinaFollow();
    void CommandSabrinaSummon();
    void ToggleGlider();
    void InteractVehicle();
    void PlaceTurret();
    void PlaceBarricade();
    bool PlaceDefense(bool bTurret);
    void ApplyAvatarAppearance();
    void RefreshGearAppearance();
    void AnimateAvatar(float DeltaTime);
    void UpdateD8PlayerAnimation(float DeltaTime);
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere, Category="Character Art") TObjectPtr<UStaticMeshComponent> AvatarTorso;
    UPROPERTY(VisibleAnywhere, Category="Character Art") TObjectPtr<UStaticMeshComponent> AvatarHead;
    UPROPERTY(VisibleAnywhere, Category="Character Art") TObjectPtr<UStaticMeshComponent> AvatarArmL;
    UPROPERTY(VisibleAnywhere, Category="Character Art") TObjectPtr<UStaticMeshComponent> AvatarArmR;
    UPROPERTY(VisibleAnywhere, Category="Character Art") TObjectPtr<UStaticMeshComponent> AvatarLegL;
    UPROPERTY(VisibleAnywhere, Category="Character Art") TObjectPtr<UStaticMeshComponent> AvatarLegR;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Character Art", meta=(AllowPrivateAccess="true")) bool bThirdPerson=true;
    // Optional professionally rigged Unreal asset; takes precedence over generated body parts.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Character Art", meta=(AllowPrivateAccess="true"))
    TSoftObjectPtr<USkeletalMesh> CinematicSkeletalMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Character Art", meta=(AllowPrivateAccess="true"))
    TSubclassOf<UAnimInstance> CinematicAnimationBlueprint;
    bool bD8RiggedPlayer = false;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8PlayerIdle;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8PlayerWalk;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8PlayerCurrent;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> Flashlight;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> MuzzleFlash;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Rifle;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ArmorVestVisual;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ArmorHelmetVisual;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> BackpackVisual;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GliderLeft;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GliderRight;
    UPROPERTY(EditAnywhere, Category="Survival") float MaxHealth = 100.f;
    float Health = 100.f;
    float Stamina = 100.f;
    float FireTimer = 0.f;
    float AutoSaveClock = 0.f;
    float VisualTime = 0.f;
    float RecoilVisual = 0.f;
    float HitVisual = 0.f;
    float MuzzleTimer = 0.f;
    float GrappleTime = 0.f;
    FVector GrappleTarget = FVector::ZeroVector;
    int32 Ammo = 32;
    int32 ReserveAmmo = 320;
    int32 PistolLoaded=15;
    int32 PistolReserve=60;
    bool bPistolSelected=false;
    bool bReloading=false;
    float ReloadTimeLeft=0.f;
    int32 Credits=400;
    int32 ArmorPlates=2;
    int32 SpareParts=0;
    int32 VestInBag=0;
    int32 HelmetInBag=0;
    int32 BackpackInBag=0;
    int32 VestTier=0;
    int32 HelmetTier=0;
    int32 BackpackTier=0;
    float VestCondition=0.f;
    float HelmetCondition=0.f;
    bool bInventoryVisible=false;
    bool bWorldMapVisible=false;
    FString LootMessage;
    float LootMessageTime=0.f;
    int32 Grenades = 9;
    int32 Medkits = 4;
    int32 TurretKits = 4;
    int32 BarrierKits = 6;
    float DefenseCooldown = 0.f;
    float WitchShieldSeconds=0.f;
    float MagicCharge=100.f, MagicCooldown=0.f, MagicCastTime=0.f, MagicLevitation=0.f;
    int32 MagicIndex=0;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D8PlayerCast;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> D15PlayerRun;
#if WITH_EDITOR
    int32 DebugTownDestination = 0;
#endif
    bool bGliding = false;
    bool bDead = false;
    bool bSprinting = false;
    bool bHoldingFire = false;
    bool bGrappling = false;
    UPROPERTY(EditAnywhere, Category="Mature Story") bool bMatureStoryEnabled = false;
    bool bUnclothed = false;
    bool bPrivateMomentPlaying = false;
    bool bPrivateMomentPending = false;
    float PrivateConsentWindow = 0.f;
    float MatureMessageSeconds = 0.f;
    FString MatureStoryMessage;
    FTimerHandle PrivateMomentTimer;

};
