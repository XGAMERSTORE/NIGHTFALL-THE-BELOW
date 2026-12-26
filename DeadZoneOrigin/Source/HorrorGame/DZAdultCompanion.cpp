#include "DZAdultCompanion.h"
#include "DeadZoneVisuals.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"

ADZAdultCompanion::ADZAdultCompanion()
{
    PrimaryActorTick.bCanEverTick=false;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("SafehouseRoot"));
    RootComponent=SceneRoot;
    Torso=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MaraTorso"));
    Head=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MaraHead"));
    ArmL=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MaraArmL"));
    ArmR=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MaraArmR"));
    LegL=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MaraLegL"));
    LegR=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MaraLegR"));
    SafehouseFloor=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SafehouseFloor"));
    SafehouseRoof=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RainCanopy"));
    PrivacyPanel=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrivacyPanel"));
    SupplyBox=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SafehouseSupplies"));
    Lantern=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SafehouseLantern"));
    Nameplate=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Nameplate"));
    for (UStaticMeshComponent* PartComponent : {Torso.Get(),Head.Get(),ArmL.Get(),ArmR.Get(),LegL.Get(),LegR.Get(),SafehouseFloor.Get(),SafehouseRoof.Get(),PrivacyPanel.Get(),SupplyBox.Get(),Lantern.Get()})
    {
        PartComponent->SetupAttachment(SceneRoot);
        PartComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    Nameplate->SetupAttachment(SceneRoot);
    Nameplate->SetRelativeLocation(FVector(0,0,250));
    Nameplate->SetRelativeRotation(FRotator(0,180,0));
    Nameplate->SetWorldSize(23.f);
    Nameplate->SetText(FText::FromString(TEXT("MARA • 28 | N: ROZHOVOR")));
    Nameplate->SetTextRenderColor(FColor(125,245,227));
}
void ADZAdultCompanion::BeginPlay()
{
    Super::BeginPlay();
    UMaterialInterface* Skin=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.55f,.35f,.26f));
    UMaterialInterface* Shelter=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.09f,.13f,.14f));
    UMaterialInterface* Screen=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.12f,.19f,.18f));
    UMaterialInterface* LanternColor=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.63f,.35f,.13f));
    struct FPart {UStaticMeshComponent* Part;const TCHAR* Segment;const TCHAR* Fallback;FVector Scale;FVector Offset;};
    const FPart Pieces[]={{Torso,TEXT("Torso"),TEXT("Sphere"),FVector(.30f,.24f,.49f),FVector(0,0,4)},
        {Head,TEXT("Head"),TEXT("Sphere"),FVector(.17f),FVector(0,0,72)},
        {ArmL,TEXT("ArmL"),TEXT("Cube"),FVector(.13f,.13f,.59f),FVector(1,-31,32)},
        {ArmR,TEXT("ArmR"),TEXT("Cube"),FVector(.13f,.13f,.59f),FVector(1,31,32)},
        {LegL,TEXT("LegL"),TEXT("Cube"),FVector(.16f,.14f,.72f),FVector(0,-15,-10)},
        {LegR,TEXT("LegR"),TEXT("Cube"),FVector(.16f,.14f,.72f),FVector(0,15,-10)}};
    for(const FPart& Part:Pieces)
    {
        UStaticMesh* AdultPartMesh=DeadZoneVisuals::CharacterMesh(TEXT("Survivor"),Part.Segment);
        Part.Part->SetStaticMesh(AdultPartMesh?AdultPartMesh:DeadZoneVisuals::Shape(Part.Fallback));
        Part.Part->SetRelativeLocation(Part.Offset);
        Part.Part->SetRelativeScale3D(AdultPartMesh?FVector::OneVector:Part.Scale);
        if(!AdultPartMesh) Part.Part->SetMaterial(0,Skin);
    }
    const auto Setup=[&](UStaticMeshComponent* Part,const TCHAR* Shape,FVector Position,FVector Scale,UMaterialInterface* Material)
    {
        Part->SetStaticMesh(DeadZoneVisuals::Shape(Shape));
        Part->SetRelativeLocation(Position);
        Part->SetRelativeScale3D(Scale);
        Part->SetMaterial(0,Material);
    };
    // This compact shelter visibly marks the safe, private place for narrative choices.
    Setup(SafehouseFloor,TEXT("Cube"),FVector(-90,-30,-107),FVector(7.7f,7.8f,.19f),Shelter);
    Setup(SafehouseRoof,TEXT("Cube"),FVector(-90,-30,240),FVector(7.8f,7.8f,.21f),Shelter);
    Setup(PrivacyPanel,TEXT("Cube"),FVector(-370,-30,67),FVector(.21f,7.4f,2.5f),Screen);
    Setup(SupplyBox,TEXT("Cube"),FVector(-110,240,-47),FVector(1.7f,1.1f,1.1f),Shelter);
    Setup(Lantern,TEXT("Sphere"),FVector(-20,-100,210),FVector(.15f),LanternColor);
    UPointLightComponent* WarmLight=NewObject<UPointLightComponent>(this,TEXT("SafehouseWarmLight"));
    WarmLight->SetupAttachment(Lantern);
    WarmLight->SetIntensity(2400.f);
    WarmLight->SetAttenuationRadius(850.f);
    WarmLight->SetLightColor(FLinearColor(1.f,.48f,.21f));
    AddInstanceComponent(WarmLight);
    WarmLight->RegisterComponent();
}
FString ADZAdultCompanion::Talk(int32 DestroyedNests)
{
    if (RelationshipStage==0)
    {
        RelationshipStage=1;
        return TEXT("Mara: Jsem Mara, je mi 28. Dáváš tomuhle místu ještě naději?");
    }
    if (RelationshipStage==1 && DestroyedNests>=1)
    {
        RelationshipStage=2;
        return TEXT("Mara: Viděla jsem, cos udělal s tím hnízdem. Jsi někdo, komu můžu věřit.");
    }
    if (RelationshipStage==2 && DestroyedNests>=3)
    {
        RelationshipStage=3;
        return TEXT("Mara: Nechci být pořád sama. Jestli chceš, můžeme spolu strávit klidný večer. Bez tlaku.");
    }
    if (RelationshipStage>=3) return TEXT("Mara: Jsem ráda, že jsi zpátky. Klidně si můžeme jen povídat.");
    return TEXT("Mara: Až bude trochu bezpečněji, chci ti říct víc. Znič další hnízda a vrať se.");
}
