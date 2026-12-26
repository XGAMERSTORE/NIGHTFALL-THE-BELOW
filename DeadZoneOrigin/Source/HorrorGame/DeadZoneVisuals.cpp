#include "DeadZoneVisuals.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"
namespace DeadZoneVisuals
{
    UStaticMesh* Shape(const TCHAR* Name)
    {
        return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name));
    }
    UStaticMesh* CharacterMesh(const TCHAR* Character, const TCHAR* Part)
    {
        const FString MeshName = FString::Printf(TEXT("SM_%s_%s"), Character, Part);
        const FString Path = FString::Printf(TEXT("/Game/Characters/%s/%s.%s"), Character, *MeshName, *MeshName);
        return LoadObject<UStaticMesh>(nullptr, *Path);
    }
    UStaticMesh* VehicleMesh(const TCHAR* Name)
    {
        const FString MeshName=FString::Printf(TEXT("SM_%s"),Name);
        return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Vehicles/%s.%s"),*MeshName,*MeshName));
    }
    UMaterialInstanceDynamic* ColorMaterial(UObject* Owner, const FLinearColor& Color)
    {
        UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Generated/Materials/M_Tint.M_Tint"));
        if (!Base) Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if (!Base) Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
        if (!Base) return nullptr;
        UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, Owner);
        // Engine BasicShapeMaterial exposes Color; fallback DefaultMaterial remains grey.
        Mat->SetVectorParameterValue(TEXT("Color"), Color);
        return Mat;
    }
}
