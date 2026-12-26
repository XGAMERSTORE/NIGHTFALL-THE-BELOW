#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorWorldDirector.generated.h"
class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
UCLASS()
class HORRORGAME_API AHorrorWorldDirector : public AActor
{
    GENERATED_BODY()
public:
    AHorrorWorldDirector();
    UFUNCTION(BlueprintCallable) void GenerateWorld();
    UFUNCTION(BlueprintCallable, Category="Weather") void SetFoliageWind(float WindStrength);
    UFUNCTION(BlueprintCallable, Category="Weather") void SetSurfaceWetness(float Wetness);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World") int32 WorldSeed=240919;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World") float WorldHalfSize=500000.f; // 10 x 10 km world (centimeters)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World") int32 NestCount=36;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World") int32 TreeCount=6100;
    // World remains 10x10 km of land; ocean extends outside it on all sides.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Ocean") float SeaLevelCm=-500.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Ocean", meta=(ClampMin="100000",ClampMax="4000000")) float OceanBeyondMapCm=1500000.f;

    // Ten 1-km streamed-ready terrain chunks in each direction; 32 quads per side.
    // Exposed for tuning in Unreal. This is a runtime procedural terrain prototype.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Terrain", meta=(ClampMin="2",ClampMax="20")) int32 TerrainChunksPerAxis=10;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Terrain", meta=(ClampMin="8",ClampMax="64")) int32 TerrainCellsPerChunk=32;
    UFUNCTION(BlueprintPure, Category="World|Terrain") float TerrainHeightAt(float X, float Y) const;
    UFUNCTION(BlueprintPure, Category="World|Rivers") float MainRiverXAt(float Y) const;
    UFUNCTION(BlueprintPure, Category="World|Rivers") float TributaryYAt(float X) const;
    UFUNCTION(BlueprintPure, Category="World|Rivers") float MainRiverWaterZAt(float Y) const;
    UFUNCTION(BlueprintPure, Category="World|Rivers") float TributaryWaterZAt(float X) const;
    UFUNCTION(BlueprintPure, Category="World|Rivers") float RiverLateralDistanceAt(float X,float Y) const;
private:
    UHierarchicalInstancedStaticMeshComponent* Group(const TCHAR* Name,const TCHAR* ShapeName,FLinearColor Tint,bool bSolid);
    void Add(UHierarchicalInstancedStaticMeshComponent* GroupComponent,const FVector& Position,const FVector& Scale,const FRotator& Rotation=FRotator::ZeroRotator);
    void CreateEnvironment();
    void CreateTerrain();
    void CreateRivers();
    void CreateOcean();
    void CreateObjectives();
    void CreateTransport();
    void CreateAccessibleSettlements();
    void CreateStoryTowns();
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> WindMaterials;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> WetMaterials;
    void SpawnHingedPanel(const FVector& HingeLocation, const FRotator& Orientation, bool bWindow, bool bReverse, float WidthCm, float HeightCm);
    bool bGenerated=false;
    FRandomStream Random;
};
