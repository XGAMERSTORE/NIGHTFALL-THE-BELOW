#pragma once
#include "CoreMinimal.h"
#include "DZLootTypes.generated.h"

/** Gameplay resources shared by world containers, player inventory and garages. */
UENUM(BlueprintType)
enum class EDZLootItem : uint8
{
    Credits, RifleRounds, PistolRounds, FirstAid, Grenade, ArmorPlate,
    Vest, Helmet, Backpack, TurretKit, BarrierKit, SpareParts
};

UENUM(BlueprintType)
enum class EDZContainerKind : uint8
{
    Cupboard, Wardrobe, MedicalCabinet, GunLocker, MilitaryChest,
    SupplyChest, CashRegister, Toolbox
};
