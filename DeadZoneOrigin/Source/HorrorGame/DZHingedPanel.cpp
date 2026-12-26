#include "DZHingedPanel.h"
#include "DeadZoneVisuals.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

ADZHingedPanel::ADZHingedPanel()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("HingeOrigin"));
    Hinge=CreateDefaultSubobject<USceneComponent>(TEXT("RotatingHinge"));
    Hinge->SetupAttachment(RootComponent);
    Leaf=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SolidPanel"));
    Leaf->SetupAttachment(Hinge);
    Leaf->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Leaf->SetCollisionResponseToAllChannels(ECR_Block);
    Leaf->SetGenerateOverlapEvents(false);
    Leaf->SetMobility(EComponentMobility::Movable);
    Handle=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorOrWindowHandle"));
    Handle->SetupAttachment(Hinge);
    Handle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Handle->SetMobility(EComponentMobility::Movable);
}

void ADZHingedPanel::UpdateShape()
{
    if(!Leaf) return;
    Leaf->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube")));
    const float Sign=bReverseLeaf?-1.f:1.f;
    const float Thickness=PanelKind==EDZHingedPanelKind::Door?12.f:7.f;
    Leaf->SetRelativeLocation(FVector(0.f,Sign*WidthCm*.5f,HeightCm*.5f));
    Leaf->SetRelativeScale3D(FVector(Thickness/100.f,WidthCm/100.f,HeightCm/100.f));
    UMaterialInterface* Finish=nullptr;
    if(PanelKind==EDZHingedPanelKind::Window)
        Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_WindowGlass.M_WindowGlass"));
    if(!Finish)
        Finish=DeadZoneVisuals::ColorMaterial(this,PanelKind==EDZHingedPanelKind::Door?
            FLinearColor(.19f,.14f,.11f):FLinearColor(.09f,.16f,.19f));
    if(Finish) Leaf->SetMaterial(0,Finish);
    if(Handle)
    {
        Handle->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube")));
        Handle->SetRelativeLocation(FVector(Thickness*.7f,Sign*(WidthCm-25.f),HeightCm*.47f));
        Handle->SetRelativeScale3D(FVector(.13f,.29f,.095f));
        Handle->SetVisibility(true);
        Handle->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,FLinearColor(.40f,.39f,.33f)));
    }
}

void ADZHingedPanel::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    UpdateShape();
    bOpen=bInitiallyOpen;
    CurrentYaw=bOpen?(bReverseLeaf?-94.f:94.f):0.f;
    Hinge->SetRelativeRotation(FRotator(0.f,CurrentYaw,0.f));
    SetActorTickEnabled(false);
}

void ADZHingedPanel::BeginPlay()
{
    Super::BeginPlay();
    // Settings on deferred spawned actors are finalized in OnConstruction.
    UpdateShape();
}

void ADZHingedPanel::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Destination=bOpen?(bReverseLeaf?-94.f:94.f):0.f;
    CurrentYaw=FMath::FInterpConstantTo(CurrentYaw,Destination,DeltaSeconds,160.f);
    Hinge->SetRelativeRotation(FRotator(0.f,CurrentYaw,0.f));
    if(FMath::IsNearlyEqual(CurrentYaw,Destination,.1f)) SetActorTickEnabled(false);
}

void ADZHingedPanel::TogglePanel()
{
    bOpen=!bOpen;
    SetActorTickEnabled(true);
}

FString ADZHingedPanel::GetInteractionDescription() const
{
    const bool bWindow=PanelKind==EDZHingedPanelKind::Window;
    return FString::Printf(TEXT("C: %s %s"),bOpen?TEXT("Zavrit"):TEXT("Otevrit"),
        bWindow?TEXT("okno"):TEXT("dvere"));
}
