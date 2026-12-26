#include "DZLootContainer.h"
#include "HorrorPlayer.h"
#include "DeadZoneSaveGame.h"
#include "DeadZoneVisuals.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

ADZLootContainer::ADZLootContainer()
{
    PrimaryActorTick.bCanEverTick=false;
    Interaction=CreateDefaultSubobject<UBoxComponent>(TEXT("SearchInteraction"));
    RootComponent=Interaction;
    Interaction->SetBoxExtent(FVector(85,85,125));
    Interaction->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Interaction->SetCollisionResponseToAllChannels(ECR_Ignore);
    Interaction->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ContainerBody"));
    Body->SetupAttachment(RootComponent);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Door=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HingedDoorOrLid"));
    Door->SetupAttachment(RootComponent);
    Door->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Handle=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MetalHandle"));
    Handle->SetupAttachment(RootComponent);
    Handle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Glow=CreateDefaultSubobject<UPointLightComponent>(TEXT("SearchGlow"));
    Glow->SetupAttachment(RootComponent);
    Glow->SetIntensity(140.f);
    Glow->SetAttenuationRadius(230.f);
    Glow->SetCastShadows(false);
}
void ADZLootContainer::BeginPlay()
{
    Super::BeginPlay();
    if(const UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0)))
        bOpened=ContainerId>=0 && Save->OpenedCacheIds.Contains(ContainerId);
    BuildAppearance();
}
void ADZLootContainer::BuildAppearance()
{
    const bool bTall=Kind==EDZContainerKind::Cupboard || Kind==EDZContainerKind::Wardrobe ||
        Kind==EDZContainerKind::MedicalCabinet || Kind==EDZContainerKind::GunLocker;
    const FVector BodyScale=bTall?FVector(1.2f,.83f,2.15f):FVector(1.65f,1.08f,.78f);
    const FVector ColorPos=bTall?FVector(0,0,112):FVector(0,0,48);
    const FLinearColor Tint=Kind==EDZContainerKind::MedicalCabinet?FLinearColor(.78f,.84f,.8f):
        Kind==EDZContainerKind::GunLocker?FLinearColor(.13f,.20f,.24f):
        Kind==EDZContainerKind::MilitaryChest?FLinearColor(.12f,.21f,.13f):
        Kind==EDZContainerKind::Wardrobe?FLinearColor(.27f,.16f,.105f):
        Kind==EDZContainerKind::CashRegister?FLinearColor(.17f,.17f,.19f):
        Kind==EDZContainerKind::Toolbox?FLinearColor(.35f,.13f,.10f):FLinearColor(.26f,.24f,.19f);
    Body->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube")));
    Body->SetRelativeScale3D(BodyScale);
    Body->SetRelativeLocation(ColorPos);
    Body->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,Tint));
    Door->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube")));
    Door->SetRelativeScale3D(bTall?FVector(.065f,.73f,1.95f):FVector(1.5f,.98f,.11f));
    Door->SetRelativeLocation(bTall?FVector(-65,0,112):FVector(0,0,92));
    Door->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,Tint*.75f));
    Handle->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube")));
    Handle->SetRelativeScale3D(FVector(.17f,.16f,.09f));
    Handle->SetRelativeLocation(bTall?FVector(-73,43,122):FVector(-40,0,105));
    Handle->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,FLinearColor(.66f,.61f,.41f)));
    const FLinearColor LightTint=Kind==EDZContainerKind::MedicalCabinet?FLinearColor(.26f,1.f,.49f):
        (Kind==EDZContainerKind::MilitaryChest || Kind==EDZContainerKind::GunLocker)?FLinearColor(.95f,.35f,.22f):FLinearColor(.92f,.78f,.41f);
    Glow->SetLightColor(LightTint);
    Glow->SetRelativeLocation(FVector(0,0,bTall?210:100));
    Interaction->SetBoxExtent(bTall?FVector(100,88,160):FVector(116,90,95));
    if(bOpened)
    {
        Door->SetRelativeRotation(bTall?FRotator(0,-55.f,0):FRotator(0,35.f,0));
        Glow->SetVisibility(false);
    }
}
FString ADZLootContainer::GetDescription() const
{
    switch(Kind)
    {
        case EDZContainerKind::Cupboard: return TEXT("kuchyňskou skříňku");
        case EDZContainerKind::Wardrobe: return TEXT("šatní skříň");
        case EDZContainerKind::MedicalCabinet: return TEXT("lékárničkovou skříň");
        case EDZContainerKind::GunLocker: return TEXT("trezor se zbraněmi");
        case EDZContainerKind::MilitaryChest: return TEXT("vojenskou truhlu");
        case EDZContainerKind::SupplyChest: return TEXT("zásobovací bednu");
        case EDZContainerKind::CashRegister: return TEXT("pokladnu");
        case EDZContainerKind::Toolbox: return TEXT("skříň s nářadím");
    }
    return TEXT("úložný prostor");
}
void ADZLootContainer::Deliver(AHorrorPlayer* Player,EDZLootItem Item,int32 Amount)
{
    if(!Player || Amount<=0) return;
    Player->ReceiveLoot(Item,Amount);
    const TCHAR* Name=TEXT("zásoby");
    switch(Item)
    {
        case EDZLootItem::Credits: Name=TEXT("Kč"); break;
        case EDZLootItem::RifleRounds: Name=TEXT("puškové náboje"); break;
        case EDZLootItem::PistolRounds: Name=TEXT("pistolové náboje"); break;
        case EDZLootItem::FirstAid: Name=TEXT("lékárničky"); break;
        case EDZLootItem::Grenade: Name=TEXT("granáty"); break;
        case EDZLootItem::ArmorPlate: Name=TEXT("pláty"); break;
        case EDZLootItem::Vest: Name=TEXT("vesta Lv"); break;
        case EDZLootItem::Helmet: Name=TEXT("helma Lv"); break;
        case EDZLootItem::Backpack: Name=TEXT("batoh Lv"); break;
        case EDZLootItem::TurretKit: Name=TEXT("věže"); break;
        case EDZLootItem::BarrierKit: Name=TEXT("barikády"); break;
        case EDZLootItem::SpareParts: Name=TEXT("náhradní díly"); break;
    }
    if(!LootReceipt.IsEmpty()) LootReceipt+=TEXT(" | ");
    LootReceipt+=FString::Printf(TEXT("%d %s"),Amount,Name);
}
bool ADZLootContainer::Search(AHorrorPlayer* Player)
{
    if(!Player || bOpened || ContainerId<0 || FVector::DistSquared(GetActorLocation(),Player->GetActorLocation())>800.f*800.f) return false;
    LootReceipt.Empty();
    FRandomStream R(29131+ContainerId*7919);
    // Fixed seeded rolls prevent changing loot by saving and reopening.
    switch(Kind)
    {
        case EDZContainerKind::Cupboard:
            Deliver(Player,EDZLootItem::Credits,R.RandRange(12,95));
            if(R.FRand()<.70f) Deliver(Player,EDZLootItem::FirstAid,1);
            if(R.FRand()<.35f) Deliver(Player,EDZLootItem::PistolRounds,R.RandRange(6,20));
            break;
        case EDZContainerKind::Wardrobe:
            Deliver(Player,EDZLootItem::Credits,R.RandRange(10,115));
            Deliver(Player,R.FRand()<.48f?EDZLootItem::Vest:EDZLootItem::Helmet,R.RandRange(1,3));
            if(R.FRand()<.45f) Deliver(Player,EDZLootItem::Backpack,R.RandRange(1,3));
            break;
        case EDZContainerKind::MedicalCabinet:
            Deliver(Player,EDZLootItem::FirstAid,R.RandRange(2,4));
            Deliver(Player,EDZLootItem::ArmorPlate,R.RandRange(1,3));
            break;
        case EDZContainerKind::GunLocker:
            Deliver(Player,EDZLootItem::RifleRounds,R.RandRange(50,155));
            Deliver(Player,EDZLootItem::PistolRounds,R.RandRange(24,72));
            if(R.FRand()<.65f) Deliver(Player,EDZLootItem::Grenade,1);
            break;
        case EDZContainerKind::MilitaryChest:
            Deliver(Player,EDZLootItem::RifleRounds,R.RandRange(85,210));
            Deliver(Player,EDZLootItem::ArmorPlate,R.RandRange(2,4));
            Deliver(Player,EDZLootItem::Credits,R.RandRange(125,360));
            if(R.FRand()<.55f) Deliver(Player,EDZLootItem::TurretKit,1);
            break;
        case EDZContainerKind::SupplyChest:
            Deliver(Player,EDZLootItem::Credits,R.RandRange(30,155));
            Deliver(Player,EDZLootItem::FirstAid,R.RandRange(1,2));
            Deliver(Player,EDZLootItem::BarrierKit,R.RandRange(1,2));
            break;
        case EDZContainerKind::CashRegister:
            Deliver(Player,EDZLootItem::Credits,R.RandRange(150,530));
            break;
        case EDZContainerKind::Toolbox:
            Deliver(Player,EDZLootItem::SpareParts,R.RandRange(1,4));
            Deliver(Player,EDZLootItem::Credits,R.RandRange(35,125));
            if(R.FRand()<.25f) Deliver(Player,EDZLootItem::BarrierKit,1);
            break;
    }
    bOpened=true;
    Door->SetRelativeRotation((Kind==EDZContainerKind::Wardrobe || Kind==EDZContainerKind::GunLocker || Kind==EDZContainerKind::Cupboard || Kind==EDZContainerKind::MedicalCabinet)?FRotator(0,-55.f,0):FRotator(0,35.f,0));
    Glow->SetVisibility(false);
    UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    if(!Save) Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::CreateSaveGameObject(UDeadZoneSaveGame::StaticClass()));
    if(Save) { Save->OpenedCacheIds.AddUnique(ContainerId); UGameplayStatics::SaveGameToSlot(Save,TEXT("DeadZoneAutosave"),0); }
    Player->SaveProgress();
    Player->ShowLootMessage(FString::Printf(TEXT("KOŘIST: %s"),*LootReceipt.Left(150)));
    return true;
}
