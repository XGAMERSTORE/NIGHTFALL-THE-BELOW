#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZMegaNestZone.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UPointLightComponent;
class ADZNestWeakPoint;
class AHorrorCore;
class AHorrorWorldDirector;

UENUM(BlueprintType)
enum class EDZMegaNestPhase : uint8
{
    OuterGrowths UMETA(DisplayName="Zničit vnější výrůstky"),
    InnerGrowths UMETA(DisplayName="Proniknout do vnitřní komory"),
    ExposedCore UMETA(DisplayName="Zničit jádro"),
    Liberated UMETA(DisplayName="Zóna osvobozena")
};

/** One huge, permeable quarantine bubble with an ENTERABLE, staged interior. */
UCLASS()
class HORRORGAME_API ADZMegaNestZone : public AActor
{
    GENERATED_BODY()
public:
    ADZMegaNestZone();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mega Nest") float DomeRadiusCm=17000.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mega Nest") int32 OuterGrowthCount=4;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mega Nest") int32 InnerGrowthCount=3;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mega Nest") int32 NestId=-1;
    UFUNCTION(BlueprintPure, Category="Mega Nest") bool IsLiberated() const {return Phase==EDZMegaNestPhase::Liberated;}
    UFUNCTION(BlueprintPure, Category="Mega Nest") int32 RemainingOuterGrowths() const;
    UFUNCTION(BlueprintPure, Category="Mega Nest") int32 RemainingInnerGrowths() const;
    UFUNCTION(BlueprintPure, Category="Mega Nest") EDZMegaNestPhase CurrentPhase() const {return Phase;}
    UFUNCTION(BlueprintPure, Category="Mega Nest") FString ObjectiveText() const;
    UFUNCTION(BlueprintPure, Category="Mega Nest") FVector GetObjectiveWorldLocation(const FVector& Observer) const;
    UFUNCTION(BlueprintCallable, Category="Mega Nest") void MarkLiberated();
    virtual void Tick(float DeltaTime) override;
protected:
    virtual void BeginPlay() override;
private:
    void CreateDome();
    void CreateArena();
    void CreateGrowthsAndCore();
    void UpdatePhase();
    void StartCorruptionPulse();
    UFUNCTION() void HandleGrowthDestroyed(ADZNestWeakPoint* Growth, int32 GrowthIndex);
    FVector GroundedOffset(float DX,float DY,float Up) const;
    UHierarchicalInstancedStaticMeshComponent* NewStructure(const TCHAR* Name,const TCHAR* MeshName,const TCHAR* ProductionMeshPath, bool bCollide);
    void PlaceStructure(UHierarchicalInstancedStaticMeshComponent* Component,const FVector& RelativeLocation,const FVector& Scale,const FRotator& Rotation=FRotator::ZeroRotator);
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> MembraneDome;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> EntrySeal;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> CoreLight;
    UPROPERTY() TObjectPtr<AHorrorCore> HeartCore;
    UPROPERTY() TArray<TObjectPtr<ADZNestWeakPoint>> OuterGrowths;
    UPROPERTY() TArray<TObjectPtr<ADZNestWeakPoint>> InnerGrowths;
    UPROPERTY() TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Architecture;
    UPROPERTY() TObjectPtr<AHorrorWorldDirector> CachedDirector;
    EDZMegaNestPhase Phase=EDZMegaNestPhase::OuterGrowths;
    float CorruptionTimer=0.f;
    bool bInitialized=false;
};
