#pragma once
#include "CoreMinimal.h"
class UStaticMesh;
class UMaterialInstanceDynamic;
class UObject;
namespace DeadZoneVisuals
{
    UStaticMesh* Shape(const TCHAR* Name);
    UStaticMesh* CharacterMesh(const TCHAR* Character, const TCHAR* Part);
    UStaticMesh* VehicleMesh(const TCHAR* Name);
    UMaterialInstanceDynamic* ColorMaterial(UObject* Owner, const FLinearColor& Color);
}
