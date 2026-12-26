#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DZCatFamiliar.generated.h"
class AHorrorPlayer;
class UStaticMeshComponent;
class USkeletalMesh;
class UAnimSequence;
class USceneComponent;

/** Original familiar. A small non-blocking companion, with optional skeletal art. */
UCLASS(Blueprintable)
class HORRORGAME_API ADZCatFamiliar : public ACharacter
{
    GENERATED_BODY()
public:
    ADZCatFamiliar();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void ToggleFollow();
    bool Recall(AHorrorPlayer* Player);
    FString GetStatus() const;
    bool IsFollowing() const { return bFollowing; }
    UPROPERTY(EditAnywhere, Category="Familiar|Art") TSoftObjectPtr<USkeletalMesh> CatRig;
    UPROPERTY(EditAnywhere, Category="Familiar|Art") TSoftObjectPtr<UAnimSequence> CatIdle;
    UPROPERTY(EditAnywhere, Category="Familiar|Art") TSoftObjectPtr<UAnimSequence> CatWalk;
private:
    AHorrorPlayer* FindPlayer() const;
    void BuildFallback();
    UStaticMeshComponent* Piece(const TCHAR* Label, const TCHAR* Shape, FVector Position, FVector Scale, FRotator Rotation, FLinearColor Color);
    UPROPERTY() TObjectPtr<USceneComponent> ArtRoot;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Paws;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tail;
    UPROPERTY() TObjectPtr<UAnimSequence> Idle;
    UPROPERTY() TObjectPtr<UAnimSequence> Walk;
    bool bRigged=false;
    bool bWalking=false;
    bool bFollowing=true;
    bool bRiding=false;
    float ScanClock=0.f, PathClock=0.f, AidCooldown=0.f, NoticeClock=0.f, StuckClock=0.f, Motion=0.f;
    FVector LastPosition=FVector::ZeroVector;
    TArray<FVector> PathPoints;
    FString Notice;
};
