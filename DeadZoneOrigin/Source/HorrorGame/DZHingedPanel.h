#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZHingedPanel.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EDZHingedPanelKind : uint8
{
    Door UMETA(DisplayName="Door"),
    Window UMETA(DisplayName="Window")
};

// Runtime hinged door/window; the mesh is offset from its hinge and sweeps an arc.
// A standalone actor is required here: instanced architectural meshes cannot rotate
// independently on player interaction and preserve their own collision state.
UCLASS()
class HORRORGAME_API ADZHingedPanel : public AActor
{
    GENERATED_BODY()
public:
    ADZHingedPanel();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
    UFUNCTION(BlueprintCallable, Category="Architecture") void TogglePanel();
    UFUNCTION(BlueprintPure, Category="Architecture") FString GetInteractionDescription() const;
    UFUNCTION(BlueprintPure, Category="Architecture") bool IsOpen() const { return bOpen; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Architecture") EDZHingedPanelKind PanelKind=EDZHingedPanelKind::Door;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Architecture", meta=(ClampMin="60.0")) float WidthCm=390.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Architecture", meta=(ClampMin="50.0")) float HeightCm=430.f;
    // For opposite door leaf, the panel extends toward the negative local Y axis.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Architecture") bool bReverseLeaf=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Architecture") bool bInitiallyOpen=false;

protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere, Category="Architecture") TObjectPtr<USceneComponent> Hinge;
    UPROPERTY(VisibleAnywhere, Category="Architecture") TObjectPtr<UStaticMeshComponent> Leaf;
    UPROPERTY(VisibleAnywhere, Category="Architecture") TObjectPtr<UStaticMeshComponent> Handle;
private:
    void UpdateShape();
    bool bOpen=false;
    float CurrentYaw=0.f;
};
