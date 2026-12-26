#include "DZGarage.h"
#include "HorrorPlayer.h"
#include "DeadZoneSaveGame.h"
#include "DeadZoneVisuals.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ADZGarage::ADZGarage()
{
    PrimaryActorTick.bCanEverTick=false;
    Interaction=CreateDefaultSubobject<UBoxComponent>(TEXT("WorkshopTerminalHitbox"));
    RootComponent=Interaction;
    Interaction->SetBoxExtent(FVector(145.f,145.f,160.f));
    Interaction->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Interaction->SetCollisionResponseToAllChannels(ECR_Ignore);
    Interaction->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Terminal=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Terminal3D"));
    Terminal->SetupAttachment(RootComponent);
    Terminal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Signal=CreateDefaultSubobject<UPointLightComponent>(TEXT("WorkshopSignal"));
    Signal->SetupAttachment(RootComponent);
    Signal->SetIntensity(430.f);
    Signal->SetAttenuationRadius(460.f);
    Signal->SetCastShadows(false);
    Sign=CreateDefaultSubobject<UTextRenderComponent>(TEXT("WorkshopSign"));
    Sign->SetupAttachment(RootComponent);
    Sign->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    Sign->SetWorldSize(38.f);
}
void ADZGarage::BeginPlay()
{
    Super::BeginPlay();
    Terminal->SetStaticMesh(DeadZoneVisuals::Shape(TEXT("Cube")));
    Terminal->SetRelativeScale3D(FVector(1.15f,.72f,1.45f));
    Terminal->SetRelativeLocation(FVector(0,0,-35.f));
    Terminal->SetMaterial(0,DeadZoneVisuals::ColorMaterial(this,FLinearColor(.13f,.22f,.23f)));
    Signal->SetRelativeLocation(FVector(0,0,103.f));
    Signal->SetLightColor(FLinearColor(.15f,.85f,.70f));
    Sign->SetText(FText::FromString(TEXT("GARAZ / SERVIS")));
    Sign->SetRelativeLocation(FVector(-55.f,-15.f,125.f));
    Sign->SetRelativeRotation(FRotator(0,180.f,0));
    Sign->SetTextRenderColor(FColor(120,240,205));
    if(const UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0)))
        bPurchased=GarageId>=0 && Save->PurchasedGarageIds.Contains(GarageId);
    if(bPurchased) SpawnGarageVehicle();
}
ADZVehicle* ADZGarage::FindServiceVehicle() const
{
    TArray<AActor*> Actors;
    UGameplayStatics::GetAllActorsOfClass(this,ADZVehicle::StaticClass(),Actors);
    ADZVehicle* Best=nullptr;
    float BestDistance=2900.f*2900.f;
    for(AActor* Actor:Actors)
    {
        ADZVehicle* V=Cast<ADZVehicle>(Actor);
        if(!V || V->GetHealth()<=0.f) continue;
        const float D=FVector::DistSquared2D(V->GetActorLocation(),GetActorLocation());
        if(D<BestDistance && FMath::Abs(V->GetActorLocation().Z-GetActorLocation().Z)<850.f)
        { BestDistance=D; Best=V; }
    }
    return Best;
}
ADZVehicle* ADZGarage::SpawnGarageVehicle()
{
    if(!GetWorld()) return nullptr;
    const FVector SpawnPosition=GetActorLocation()+GetActorForwardVector()*-1850.f+GetActorRightVector()*550.f+FVector(0,0,70);
    const FTransform T(FRotator(0,GetActorRotation().Yaw,0),SpawnPosition);
    ADZVehicle* V=GetWorld()->SpawnActorDeferred<ADZVehicle>(ADZVehicle::StaticClass(),T);
    if(V)
    {
        V->VehicleType=Stock;
        UGameplayStatics::FinishSpawningActor(V,T);
        StoredVehicle=V;
    }
    return V;
}
FString ADZGarage::GetInteractionDescription() const
{
    if(const ADZVehicle* V=FindServiceVehicle())
    {
        if(V->GetHealth()<V->GetMaxHealth()-5.f || V->GetVehicleAmmo()<120)
            return TEXT("Z: SERVIS VOZIDLA (3 DÍLY / 180 Kč)");
        return TEXT("Z: SERVIS (VOZIDLO JE V POŘÁDKU)");
    }
    if(bPurchased) return TEXT("Z: VYZVEDNOUT ZAKOUPENÉ VOZIDLO (ZDARMA)");
    return FString::Printf(TEXT("Z: KOUPIT %s — %d Kč"),Stock==EDZVehicleType::Helicopter?TEXT("VRTULNÍK"):
        Stock==EDZVehicleType::ArmoredTruck?TEXT("OBRNĚNEC"):TEXT("BUGGY"),Price);
}
bool ADZGarage::Interact(AHorrorPlayer* Player,ADZVehicle* CurrentVehicle)
{
    if(!Player || GarageId<0 || (!CurrentVehicle && FVector::DistSquared2D(Player->GetActorLocation(),GetActorLocation())>2500.f*2500.f)) return false;
    ADZVehicle* Vehicle=CurrentVehicle?CurrentVehicle:FindServiceVehicle();
    if(Vehicle)
    {
        if(Vehicle->GetHealth()>=Vehicle->GetMaxHealth()-5.f && Vehicle->GetVehicleAmmo()>=120)
        { Player->ShowLootMessage(TEXT("Garáž: vozidlo je připravené.")); return false; }
        const bool bParts=Player->TryUseSpareParts(3);
        if(!bParts && !Player->TrySpendCredits(180))
        { Player->ShowLootMessage(TEXT("Servis stojí 3 náhradní díly nebo 180 Kč.")); return false; }
        Vehicle->ServiceAtGarage();
        Player->SaveProgress();
        Player->ShowLootMessage(bParts?TEXT("Servis hotov za 3 náhradní díly."):TEXT("Vozidlo opraveno za 180 Kč."));
        return true;
    }
    if(!bPurchased)
    {
        if(!Player->TrySpendCredits(Price))
        { Player->ShowLootMessage(FString::Printf(TEXT("Potřebuješ %d Kč na vozidlo."),Price)); return false; }
        bPurchased=true;
        UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
        if(!Save) Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::CreateSaveGameObject(UDeadZoneSaveGame::StaticClass()));
        if(Save) { Save->PurchasedGarageIds.AddUnique(GarageId); UGameplayStatics::SaveGameToSlot(Save,TEXT("DeadZoneAutosave"),0); }
    }
    if(!SpawnGarageVehicle()) { Player->ShowLootMessage(TEXT("Pro vozidlo není volné místo.")); return false; }
    Player->SaveProgress();
    Player->ShowLootMessage(TEXT("Vozidlo připraveno před garáží. X = nastoupit."));
    return true;
}
