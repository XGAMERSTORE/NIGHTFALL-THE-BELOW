#include "HorrorWorldDirector.h"
#include "DZWeatherDirector.h"
#include "DZStoryDirector.h"
#include "HorrorSpawner.h"
#include "HorrorCore.h"
#include "DZVehicle.h"
#include "DZAdultCompanion.h"
#include "DZCatFamiliar.h"
#include "DZDefense.h"
#include "DZLootContainer.h"
#include "DZGarage.h"
#include "DZHingedPanel.h"
#include "DeadZoneSaveGame.h"
#include "DeadZoneVisuals.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/SkyAtmosphere.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

AHorrorWorldDirector::AHorrorWorldDirector()
{
    PrimaryActorTick.bCanEverTick=false;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("WorldRoot"));
}
UHierarchicalInstancedStaticMeshComponent* AHorrorWorldDirector::Group(const TCHAR* Name,const TCHAR* ShapeName,FLinearColor Tint,bool bSolid)
{
    UHierarchicalInstancedStaticMeshComponent* Mesh=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,FName(Name));
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetStaticMesh(DeadZoneVisuals::Shape(ShapeName));
    FString GroupName(Name);
    FString MaterialName;
    if (GroupName.Contains(TEXT("Ground"))) MaterialName=TEXT("Ground");
    else if (GroupName.Contains(TEXT("Road"))) MaterialName=TEXT("Road");
    else if (GroupName.Contains(TEXT("Concrete"))) MaterialName=TEXT("Concrete");
    else if (GroupName.Contains(TEXT("Roof")) || GroupName.Contains(TEXT("Chimney"))) MaterialName=TEXT("Metal");
    else if (GroupName.Contains(TEXT("Trunks"))) MaterialName=TEXT("Bark");
    else if (GroupName.Contains(TEXT("Branches"))) MaterialName=TEXT("Foliage");
    else if (GroupName.Contains(TEXT("Rock"))) MaterialName=TEXT("Rock");
    else if (GroupName.Contains(TEXT("Scorched"))) MaterialName=TEXT("Infection");
    else if (GroupName.Contains(TEXT("Totem"))) MaterialName=TEXT("Bone");
    else if (GroupName.Contains(TEXT("CorePerimeter"))) MaterialName=TEXT("Metal");
    UMaterialInterface* ImportedMaterial=MaterialName.IsEmpty()?nullptr:
        LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Generated/Materials/M_%s.M_%s"),*MaterialName,*MaterialName));
    Mesh->SetMaterial(0,ImportedMaterial?ImportedMaterial:DeadZoneVisuals::ColorMaterial(this,Tint));
    // Runtime-driven foliage WPO shader: no movement until the editor installation script has created it.
    if (GroupName.Contains(TEXT("Branches")))
    {
        UMaterialInterface* WindMaster=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Production/Weather/M_DZLivingFoliage.M_DZLivingFoliage"));
        if(WindMaster)
        {
            UMaterialInstanceDynamic* WindInstance=UMaterialInstanceDynamic::Create(WindMaster,this);
            Mesh->SetMaterial(0,WindInstance);
            WindMaterials.Add(WindInstance);
        }
    }
    if(GroupName.Contains(TEXT("Road")) || GroupName.Contains(TEXT("Concrete")))
    {
        const TCHAR* MasterPath=GroupName.Contains(TEXT("Road"))?
            TEXT("/Game/Production/Weather/M_DZWetRoad.M_DZWetRoad"):
            TEXT("/Game/Production/Weather/M_DZWetConcrete.M_DZWetConcrete");
        if(UMaterialInterface* WetMaster=LoadObject<UMaterialInterface>(nullptr,MasterPath))
        {
            UMaterialInstanceDynamic* WetInstance=UMaterialInstanceDynamic::Create(WetMaster,this);
            Mesh->SetMaterial(0,WetInstance);
            WetMaterials.Add(WetInstance);
        }
    }
    Mesh->SetMobility(EComponentMobility::Static);
    Mesh->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    Mesh->SetCollisionResponseToAllChannels(bSolid ? ECR_Block : ECR_Ignore);
    AddInstanceComponent(Mesh);
    Mesh->RegisterComponent();
    return Mesh;
}
void AHorrorWorldDirector::SetSurfaceWetness(float Wetness)
{
    for(UMaterialInstanceDynamic* Instance:WetMaterials)
        if(Instance)Instance->SetScalarParameterValue(TEXT("Wetness"),FMath::Clamp(Wetness,0.f,1.f));
}
void AHorrorWorldDirector::SetFoliageWind(float Strength)
{
    for(UMaterialInstanceDynamic* Instance:WindMaterials)
        if(Instance)Instance->SetScalarParameterValue(TEXT("WindStrength"),FMath::Clamp(Strength,0.f,4.5f));
}

void AHorrorWorldDirector::Add(UHierarchicalInstancedStaticMeshComponent* C,const FVector& Position,const FVector& Scale,const FRotator& Rotation)
{
    if(!C) return;
    const FString GroupName=C->GetName();
    // All scenery (trees, rocks, obelisks, buildings) stands on terrain.
    // Road geometry is kept on the preserved flat road corridors.
    const bool bRoad=GroupName.Contains(TEXT("Road"));
    const float Z=bRoad?0.f:TerrainHeightAt(Position.X,Position.Y);
    C->AddInstance(FTransform(Rotation,Position+FVector(0.f,0.f,Z),Scale));
}

namespace
{
    float SmoothPlateau(float Distance, float FlatRadius, float BlendWidth)
    {
        const float T=FMath::Clamp((Distance-FlatRadius)/BlendWidth,0.f,1.f);
        return T*T*(3.f-2.f*T);
    }
    float GaussianPeak(float X,float Y,float CX,float CY,float Radius,float Height)
    {
        const float DX=(X-CX)/Radius;
        const float DY=(Y-CY)/Radius;
        return Height*FMath::Exp(-.5f*(DX*DX+DY*DY));
    }
}

float AHorrorWorldDirector::MainRiverXAt(float Y) const
{
    // Broad winding north/south valley, all in Unreal centimetres.
    return -65000.f+25000.f*FMath::Sin(Y/58000.f)+12500.f*FMath::Sin(Y/22000.f+.55f);
}
float AHorrorWorldDirector::TributaryYAt(float X) const
{
    return -165000.f+32000.f*FMath::Sin(X/110000.f+.22f)+13000.f*FMath::Sin(X/33000.f);
}
float AHorrorWorldDirector::MainRiverWaterZAt(float Y) const
{
    // Slight downhill water surface from the northern highlands to the south.
    const float Inland=SmoothPlateau(WorldHalfSize-FMath::Abs(Y),0.f,70000.f);
    return SeaLevelCm+(Y+WorldHalfSize)*.0006f*Inland;
}
float AHorrorWorldDirector::TributaryWaterZAt(float X) const
{
    float Junction=-80000.f;
    for(int32 I=0;I<6;++I) Junction=MainRiverXAt(TributaryYAt(Junction));
    const float Inland=SmoothPlateau(WorldHalfSize-X,0.f,70000.f);
    const float JunctionLevel=MainRiverWaterZAt(TributaryYAt(Junction));
    return FMath::Lerp(SeaLevelCm,JunctionLevel+.00045f*(X-Junction),Inland);
}
float AHorrorWorldDirector::RiverLateralDistanceAt(float X,float Y) const
{
    const float MainDist=FMath::Abs(X-MainRiverXAt(Y));
    float Junction=-80000.f;
    for(int32 I=0;I<6;++I) Junction=MainRiverXAt(TributaryYAt(Junction));
    const float BranchDist=X>Junction?FMath::Abs(Y-TributaryYAt(X)):FLT_MAX;
    return FMath::Min(MainDist,BranchDist);
}

float AHorrorWorldDirector::TerrainHeightAt(float X,float Y) const
{
    // All units are Unreal centimetres (1m=100cm). Mountains up to ~700-850m.
    // Analytic function makes positions continuous at chunk boundaries; WorldSeed
    // is only used as a deterministic low-frequency phase offset.
    const float SeedPhase=FMath::Fmod(FMath::Abs((float)WorldSeed),997.f)*.001f;
    const float Rolling=2150.f
        + 1400.f*FMath::Sin(X/47000.f+SeedPhase)*FMath::Cos(Y/66000.f)
        + 2100.f*FMath::Sin((X+Y)/83000.f-SeedPhase)
        + 850.f*FMath::Cos(Y/15000.f)*FMath::Sin(X/21000.f);
    float H=Rolling
        + GaussianPeak(X,Y,-390000.f, 398000.f,115000.f,55000.f) // north-west ridge
        + GaussianPeak(X,Y, 438000.f, 435000.f, 94000.f,76000.f) // north-east peaks
        + GaussianPeak(X,Y,-425000.f,-405000.f, 97000.f,47000.f) // south-west ridge
        + GaussianPeak(X,Y, 350000.f,-420000.f,117000.f,62000.f) // south ridge
        + GaussianPeak(X,Y, 450000.f,  52000.f, 94000.f,26000.f) // eastern hills
        + GaussianPeak(X,Y,-420000.f,  50000.f,115000.f,30000.f); // western uplands

    // Steeper mountain micro-ridges, decreasing near sea-level valleys.
    const float Alpine=FMath::Clamp((H-17000.f)/50000.f,0.f,1.f);
    H+=Alpine*(2600.f*FMath::Sin(X/9700.f+Y/7500.f)
        +1600.f*FMath::Cos(X/15500.f-Y/9100.f));
    H=FMath::Max(0.f,H);

    // Preserve gameplay infrastructure at z=0. Smoothly blend the elevations
    // back to mountain ranges instead of making roads hover or buildings sink.
    float BuildMask=1.f;
    // Old paved axes: central crossroads and 2 auxiliary ring roads.
    for(const float RoadX:{0.f,-125000.f,310000.f})
        BuildMask=FMath::Min(BuildMask,SmoothPlateau(FMath::Abs(X-RoadX),2500.f,42500.f));
    for(const float RoadY:{0.f,125000.f,-310000.f})
        BuildMask=FMath::Min(BuildMask,SmoothPlateau(FMath::Abs(Y-RoadY),2500.f,42500.f));

    // Flat city districts: all 72 enterable buildings and hundreds of facades.
    const FVector2D Towns[]={
        FVector2D(-300000.f,-210000.f), FVector2D(270000.f,-310000.f),
        FVector2D(-155000.f,290000.f), FVector2D(305000.f,210000.f),
        FVector2D(-330000.f,245000.f), FVector2D(125000.f,-95000.f)};
    for(const FVector2D& Town:Towns)
        BuildMask=FMath::Min(BuildMask,SmoothPlateau(FVector2D::Distance(FVector2D(X,Y),Town),74000.f,32000.f));

    // Start, early loot buildings and the fortress are walkable plateaux.
    BuildMask=FMath::Min(BuildMask,SmoothPlateau(FVector2D(X,Y).Size(),36000.f,28000.f));
    BuildMask=FMath::Min(BuildMask,SmoothPlateau(FVector2D::Distance(FVector2D(X,Y),FVector2D(385000.f,370000.f)),18500.f,30000.f));
    // Eight remote outposts have doors, garages and loot inside.
    const FVector2D Outposts[]={
        FVector2D(-265000.f,90000.f),FVector2D(-75000.f,-270000.f),
        FVector2D(90000.f,345000.f),FVector2D(355000.f,-70000.f),
        FVector2D(-420000.f,-60000.f),FVector2D(25000.f,-405000.f),
        FVector2D(395000.f,310000.f),FVector2D(-95000.f,85000.f)};
    for(const FVector2D& Outpost:Outposts)
        BuildMask=FMath::Min(BuildMask,SmoothPlateau(FVector2D::Distance(FVector2D(X,Y),Outpost),7000.f,20000.f));

    float Elevation=H*BuildMask;
    // Carve BOTH channels directly into the walkable terrain mesh.
    // Water surfaces are generated separately; bed is below their water level.
    const float MainDistance=FMath::Abs(X-MainRiverXAt(Y));
    const float MainInfluence=1.f-SmoothPlateau(MainDistance,2400.f,11000.f);
    Elevation=FMath::Lerp(Elevation,MainRiverWaterZAt(Y)-165.f,MainInfluence);
    float Junction=-80000.f;
    for(int32 I=0;I<6;++I) Junction=MainRiverXAt(TributaryYAt(Junction));
    if(X>Junction)
    {
        const float SideDistance=FMath::Abs(Y-TributaryYAt(X));
        const float BranchInfluence=1.f-SmoothPlateau(SideDistance,1700.f,8500.f);
        Elevation=FMath::Lerp(Elevation,TributaryWaterZAt(X)-145.f,BranchInfluence);
    }
    // A genuine shore: the last ~0.6 km gradually descends below sea level.
    // Irregular coastline is deterministic and continuous across mesh chunks.
    // City centres, fortress and road plots lie far enough inland to remain dry.
    const float EdgeDistance=WorldHalfSize-FMath::Max(FMath::Abs(X),FMath::Abs(Y));
    const float ShoreNoise=2800.f*FMath::Sin((X+Y*.5f)/26500.f)
        +1900.f*FMath::Sin((Y-X*.32f)/17000.f);
    const float InlandFactor=SmoothPlateau(EdgeDistance+ShoreNoise,8000.f,58000.f);
    return FMath::Lerp(SeaLevelCm-1850.f,Elevation,InlandFactor);
}

void AHorrorWorldDirector::CreateTerrain()
{
    // 100 independent 1-km mesh chunks => 10 x 10 km = 100km².
    // Resolution default 32×32 cells/chunk (204,800 triangles total).
    // Separate grass and exposed-rock sections, both with walkable collision.
    const int32 Chunks=FMath::Clamp(TerrainChunksPerAxis,2,20);
    const int32 Cells=FMath::Clamp(TerrainCellsPerChunk,8,64);
    const float ChunkSize=WorldHalfSize*2.f/(float)Chunks;
    UMaterialInterface* Green=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Ground.M_Ground"));
    UMaterialInterface* Stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_Rock.M_Rock"));
    if(!Green) Green=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.15f,.22f,.11f));
    if(!Stone) Stone=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.25f,.24f,.23f));
    UMaterialInterface* Beach=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Materials/M_CoastalSand.M_CoastalSand"));
    if(!Beach) Beach=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.28f,.26f,.20f));
    auto WetTerrainMat=[&](const TCHAR* Name,UMaterialInterface* Existing)->UMaterialInterface*
    {
        const FString Path=FString::Printf(TEXT("/Game/Production/Weather/M_DZWet%s.M_DZWet%s"),Name,Name);
        UMaterialInterface* Master=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!Master)return Existing;
        UMaterialInstanceDynamic* Instance=UMaterialInstanceDynamic::Create(Master,this);
        WetMaterials.Add(Instance);
        return Instance;
    };
    Green=WetTerrainMat(TEXT("Ground"),Green);
    Stone=WetTerrainMat(TEXT("Rock"),Stone);
    Beach=WetTerrainMat(TEXT("CoastalSand"),Beach);

    for(int32 CY=0;CY<Chunks;++CY)
    for(int32 CX=0;CX<Chunks;++CX)
    {
        const float MinX=-WorldHalfSize+CX*ChunkSize;
        const float MinY=-WorldHalfSize+CY*ChunkSize;
        const float Step=ChunkSize/(float)Cells;
        UProceduralMeshComponent* Terrain=NewObject<UProceduralMeshComponent>(this,
            FName(*FString::Printf(TEXT("Terrain_%02d_%02d"),CX,CY)));
        Terrain->SetupAttachment(RootComponent);
        Terrain->SetRelativeLocation(FVector(MinX,MinY,0.f));
        Terrain->SetMobility(EComponentMobility::Static);
        Terrain->bUseAsyncCooking=true;
        Terrain->bUseComplexAsSimpleCollision=true;
        Terrain->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Terrain->SetCollisionResponseToAllChannels(ECR_Block);
        AddInstanceComponent(Terrain);
        Terrain->RegisterComponent();

        TArray<FVector> Vertices;
        TArray<FVector> Normals;
        TArray<FVector2D> UVs;
        TArray<int32> GrassTriangles;
        TArray<int32> RockTriangles;
        TArray<int32> BeachTriangles;
        Vertices.Reserve((Cells+1)*(Cells+1));
        Normals.Reserve((Cells+1)*(Cells+1));
        UVs.Reserve((Cells+1)*(Cells+1));
        GrassTriangles.Reserve(Cells*Cells*6);
        RockTriangles.Reserve(Cells*Cells*6);
        BeachTriangles.Reserve(Cells*Cells*6);
        const float Derivative=300.f;
        for(int32 Y=0;Y<=Cells;++Y)
        for(int32 X=0;X<=Cells;++X)
        {
            const float LocalX=X*Step;
            const float LocalY=Y*Step;
            const float WorldX=MinX+LocalX;
            const float WorldY=MinY+LocalY;
            const float H=TerrainHeightAt(WorldX,WorldY);
            Vertices.Add(FVector(LocalX,LocalY,H));
            // Central-difference slope makes vertex normals seamless across chunks.
            const float DX=(TerrainHeightAt(WorldX+Derivative,WorldY)-TerrainHeightAt(WorldX-Derivative,WorldY))/(2.f*Derivative);
            const float DY=(TerrainHeightAt(WorldX,WorldY+Derivative)-TerrainHeightAt(WorldX,WorldY-Derivative))/(2.f*Derivative);
            Normals.Add(FVector(-DX,-DY,1.f).GetSafeNormal());
            UVs.Add(FVector2D(WorldX/3200.f,WorldY/3200.f));
        }
        for(int32 Y=0;Y<Cells;++Y)
        for(int32 X=0;X<Cells;++X)
        {
            const int32 A=Y*(Cells+1)+X;
            const int32 B=A+1;
            const int32 C=A+(Cells+1);
            const int32 D=C+1;
            const float MeanHeight=(Vertices[A].Z+Vertices[B].Z+Vertices[C].Z+Vertices[D].Z)*.25f;
            const float MeanSlope=1.f-(Normals[A].Z+Normals[B].Z+Normals[C].Z+Normals[D].Z)*.25f;
            const float MX=MinX+(X+.5f)*Step;
            const float MY=MinY+(Y+.5f)*Step;
            const float DistToEdge=WorldHalfSize-FMath::Max(FMath::Abs(MX),FMath::Abs(MY));
            const bool bBeach=DistToEdge<76000.f && MeanHeight<SeaLevelCm+850.f && MeanSlope<.20f;
            TArray<int32>& Tris=bBeach?BeachTriangles:
                ((MeanHeight>27500.f || MeanSlope>.18f)?RockTriangles:GrassTriangles);
            Tris.Add(A); Tris.Add(B); Tris.Add(C);
            Tris.Add(B); Tris.Add(D); Tris.Add(C);
        }
        const TArray<FLinearColor> NoVertexColors;
        const TArray<FProcMeshTangent> NoTangents;
        if(!GrassTriangles.IsEmpty())
        {
            Terrain->CreateMeshSection_LinearColor(0,Vertices,GrassTriangles,Normals,UVs,NoVertexColors,NoTangents,true,false);
            Terrain->SetMaterial(0,Green);
        }
        if(!RockTriangles.IsEmpty())
        {
            Terrain->CreateMeshSection_LinearColor(1,Vertices,RockTriangles,Normals,UVs,NoVertexColors,NoTangents,true,false);
            Terrain->SetMaterial(1,Stone);
        }
        if(!BeachTriangles.IsEmpty())
        {
            Terrain->CreateMeshSection_LinearColor(2,Vertices,BeachTriangles,Normals,UVs,NoVertexColors,NoTangents,true,false);
            Terrain->SetMaterial(2,Beach);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("DEAD ZONE terrain generated: %d chunks, %d cells each, 10x10km, collisions enabled"),Chunks*Chunks,Cells);
}

void AHorrorWorldDirector::CreateOcean()
{
    // One broad ocean surrounding the 10x10km island, visible through lowered
    // coastal terrain. The sea surface has no collision: the seabed below does.
    // It is NOT a physics-enabled WaterBody and swimming is not implemented.
    const float Extent=WorldHalfSize+FMath::Clamp(OceanBeyondMapCm,100000.f,4000000.f);
    UMaterialInterface* Water=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Generated/Materials/M_OceanWater.M_OceanWater"));
    if(!Water) Water=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.016f,.105f,.145f));
    UMaterialInterface* SeabedMaterial=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Generated/Materials/M_CoastalSand.M_CoastalSand"));
    if(!SeabedMaterial) SeabedMaterial=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.075f,.09f,.075f));

    auto BuildPlane=[&](const TCHAR* Name,float Z,bool bCollide,UMaterialInterface* Mat)
    {
        UProceduralMeshComponent* Plane=NewObject<UProceduralMeshComponent>(this,FName(Name));
        Plane->SetupAttachment(RootComponent);
        Plane->SetMobility(EComponentMobility::Static);
        Plane->bUseComplexAsSimpleCollision=bCollide;
        Plane->SetCollisionEnabled(bCollide?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
        Plane->SetCollisionResponseToAllChannels(bCollide?ECR_Block:ECR_Ignore);
        AddInstanceComponent(Plane);
        Plane->RegisterComponent();
        const TArray<FVector> Vertices={
            FVector(-Extent,-Extent,Z),FVector(Extent,-Extent,Z),
            FVector(-Extent,Extent,Z),FVector(Extent,Extent,Z)};
        const TArray<int32> Tris={0,1,2,1,3,2}; // +Z-facing triangles
        const TArray<FVector> Normals={FVector::UpVector,FVector::UpVector,
            FVector::UpVector,FVector::UpVector};
        const float TexScale=2.f*Extent/10000.f; // repeating ~100m texture scale
        const TArray<FVector2D> UVs={FVector2D(0.f,0.f),FVector2D(TexScale,0.f),
            FVector2D(0.f,TexScale),FVector2D(TexScale,TexScale)};
        const TArray<FLinearColor> NoColors;
        const TArray<FProcMeshTangent> NoTangents;
        Plane->CreateMeshSection_LinearColor(0,Vertices,Tris,Normals,UVs,NoColors,NoTangents,bCollide,false);
        Plane->SetMaterial(0,Mat);
    };
    BuildPlane(TEXT("OceanSurface"),SeaLevelCm,false,Water);
    // Shallow safety floor far below the visible water: players do not fall
    // infinitely if they step off the island, although swimming is not supported.
    BuildPlane(TEXT("OceanSeabed"),SeaLevelCm-3600.f,true,SeabedMaterial);
    UE_LOG(LogTemp,Display,TEXT("DEAD ZONE ocean created: island 10x10km, sea extends %.1fkm beyond map"),OceanBeyondMapCm/100000.f);
}

void AHorrorWorldDirector::CreateRivers()
{
    // Real 3D mesh water surfaces follow the same analytical banks carved in
    // TerrainHeightAt(). Two routes, mesh triangles every ~50 m, no collision:
    // the terrain is the physical riverbed so players can walk into the water.
    UMaterialInterface* Water=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Generated/Materials/M_RiverWater.M_RiverWater"));
    if(!Water) Water=DeadZoneVisuals::ColorMaterial(this,FLinearColor(.045f,.19f,.23f));

    auto EmitRiver=[&](const TCHAR* Name,bool bMain,float Start,float End,float HalfWidth,int32 Segments)
    {
        UProceduralMeshComponent* Surface=NewObject<UProceduralMeshComponent>(this,FName(Name));
        Surface->SetupAttachment(RootComponent);
        Surface->SetMobility(EComponentMobility::Static);
        Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(Surface);
        Surface->RegisterComponent();
        TArray<FVector> Vertices, Normals;
        TArray<FVector2D> UV;
        TArray<int32> Indices;
        Vertices.Reserve((Segments+1)*2);
        Normals.Reserve((Segments+1)*2);
        UV.Reserve((Segments+1)*2);
        Indices.Reserve(Segments*6);
        for(int32 I=0;I<=Segments;++I)
        {
            const float T=(float)I/(float)Segments;
            const float Along=FMath::Lerp(Start,End,T);
            const float Delta=350.f;
            const float PathX=bMain?MainRiverXAt(Along):Along;
            const float PathY=bMain?Along:TributaryYAt(Along);
            const float Rate=bMain?
                (MainRiverXAt(Along+Delta)-MainRiverXAt(Along-Delta))/(2.f*Delta):
                (TributaryYAt(Along+Delta)-TributaryYAt(Along-Delta))/(2.f*Delta);
            const FVector2D Side=bMain?FVector2D(1.f,-Rate).GetSafeNormal():
                FVector2D(-Rate,1.f).GetSafeNormal();
            const float Z=(bMain?MainRiverWaterZAt(Along):TributaryWaterZAt(Along))+12.f;
            for(int32 Direction=-1;Direction<=1;Direction+=2)
            {
                Vertices.Add(FVector(PathX+Side.X*HalfWidth*Direction,
                    PathY+Side.Y*HalfWidth*Direction,Z));
                Normals.Add(FVector::UpVector);
                UV.Add(FVector2D(T*130.f,Direction<0?0.f:1.f));
            }
            if(I<Segments)
            {
                const int32 A=I*2;
                // Winding chosen so visible surface faces +Z (top side).
                if(bMain)
                {
                    Indices.Add(A); Indices.Add(A+1); Indices.Add(A+2);
                    Indices.Add(A+1); Indices.Add(A+3); Indices.Add(A+2);
                }
                else
                {
                    Indices.Add(A); Indices.Add(A+2); Indices.Add(A+1);
                    Indices.Add(A+1); Indices.Add(A+2); Indices.Add(A+3);
                }
            }
        }
        TArray<FLinearColor> EmptyColors;
        TArray<FProcMeshTangent> EmptyTangents;
        Surface->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,UV,EmptyColors,EmptyTangents,false,false);
        Surface->SetMaterial(0,Water);
    };
    EmitRiver(TEXT("RiverNorthSouth"),true,-WorldHalfSize,WorldHalfSize,2350.f,260);
    float Junction=-80000.f;
    for(int32 I=0;I<6;++I) Junction=MainRiverXAt(TributaryYAt(Junction));
    EmitRiver(TEXT("RiverEastTributary"),false,Junction,WorldHalfSize,1650.f,160);
    UE_LOG(LogTemp,Display,TEXT("DEAD ZONE rivers generated: main river + east tributary, eroded channels and water surfaces"));
}

void AHorrorWorldDirector::GenerateWorld()
{
    if (bGenerated || !GetWorld()) return;
    bGenerated=true;
    Random.Initialize(WorldSeed);
    CreateEnvironment();
    CreateAccessibleSettlements();
    CreateStoryTowns();
    CreateObjectives();
    CreateTransport();
    // The weather controller is spawned after world lights/fog. Story runs independently of world-core objectives.
    if(!UGameplayStatics::GetActorOfClass(this,ADZWeatherDirector::StaticClass()))
        GetWorld()->SpawnActor<ADZWeatherDirector>();
    if(!UGameplayStatics::GetActorOfClass(this,ADZStoryDirector::StaticClass()))
        GetWorld()->SpawnActor<ADZStoryDirector>();
    // D14: the witch is the player; spawn only the original cat familiar.
    if (!UGameplayStatics::GetActorOfClass(this,ADZCatFamiliar::StaticClass()))
        GetWorld()->SpawnActor<ADZCatFamiliar>(FVector(220.f,-160.f,TerrainHeightAt(220.f,-160.f)+65.f),FRotator::ZeroRotator);
    if (USoundBase* Ambient=LoadObject<USoundBase>(nullptr,TEXT("/Game/Generated/Audio/AmbientWind.AmbientWind")))
        UGameplayStatics::SpawnSound2D(this,Ambient,.65f);
}
void AHorrorWorldDirector::CreateEnvironment()
{
    // True heightfield mesh with hills and collision, replacing 400 flat cubes.
    CreateTerrain();
    CreateRivers();
    CreateOcean();
    auto* Asphalt=Group(TEXT("BrokenRoads"),TEXT("Cube"),FLinearColor(.09f,.085f,.09f),true);
    auto* Concrete=Group(TEXT("ConcreteCity"),TEXT("Cube"),FLinearColor(.17f,.16f,.15f),true);
    auto* Roofs=Group(TEXT("DarkRoofs"),TEXT("Cube"),FLinearColor(.065f,.07f,.077f),true);
    // Mesh instancing keeps the many small architectural details affordable.
    auto* Windows=Group(TEXT("FactoryGlassWindows"),TEXT("Cube"),FLinearColor(.028f,.046f,.052f),false);
    auto* WindowFrames=Group(TEXT("FactoryWindowFrames"),TEXT("Cube"),FLinearColor(.13f,.15f,.16f),false);
    auto* Shutters=Group(TEXT("FactoryBoardedShutters"),TEXT("Cube"),FLinearColor(.16f,.12f,.09f),false);
    auto* DoorFrames=Group(TEXT("FactoryDoorFrames"),TEXT("Cube"),FLinearColor(.20f,.19f,.17f),false);
    auto* RooftopVents=Group(TEXT("FactoryRoofVents"),TEXT("Cylinder"),FLinearColor(.10f,.11f,.12f),true);
    auto* Antennas=Group(TEXT("FactoryChimneys"),TEXT("Cylinder"),FLinearColor(.13f,.12f,.12f),true);
    auto* TreeTrunks=Group(TEXT("DeadForestTrunks"),TEXT("Cylinder"),FLinearColor(.18f,.12f,.10f),false);
    auto* TreeCrowns=Group(TEXT("RottenBranches"),TEXT("Cone"),FLinearColor(.05f,.095f,.065f),false);
    auto* Rocks=Group(TEXT("JaggedRocks"),TEXT("Cube"),FLinearColor(.115f,.115f,.13f),true);
    auto* Fissures=Group(TEXT("ScorchedEarth"),TEXT("Cube"),FLinearColor(.10f,.035f,.038f),false);
    auto* Totems=Group(TEXT("BoneTotems"),TEXT("Cone"),FLinearColor(.27f,.26f,.22f),true);

    // Keep the old road grid at its original coordinates: TerrainHeightAt()
    // carves smooth flat road valleys so driving doesn't clip into the hills.
    constexpr float Tile=50000.f;

    // Main highways intersecting smaller industrial roads.
    for (int32 I=-10; I<10; ++I)
    {
        const float V=(I+.5f)*Tile;
        // End paved roads before the waterline instead of leaving floating strips.
        if(FMath::Abs(V)>WorldHalfSize-60000.f) continue;
        Add(Asphalt,FVector(V,0,10),FVector(500,8,.16f));
        Add(Asphalt,FVector(0,V,10),FVector(8,500,.16f));
        Add(Asphalt,FVector(V,125000,10),FVector(500,5,.16f));
        Add(Asphalt,FVector(-125000,V,10),FVector(5,500,.16f));
        Add(Asphalt,FVector(V,-310000,10),FVector(500,5,.16f));
        Add(Asphalt,FVector(310000,V,10),FVector(5,500,.16f));
    }

    const TArray<FVector2D> TownCenters={
        FVector2D(-300000,-210000),FVector2D(270000,-310000),
        FVector2D(-155000,290000),FVector2D(305000,210000),
        FVector2D(-330000,245000),FVector2D(125000,-95000)};
    for (const FVector2D& Center:TownCenters)
    {
        for (int32 I=0; I<90; ++I)
        {
            const float X=Center.X+Random.FRandRange(-49000,49000);
            const float Y=Center.Y+Random.FRandRange(-41000,41000);
            // Leave safe, collision-free plots for actual enterable interiors.
            bool bReservedForScavenging=false;
            for(int32 Row=0;Row<3 && !bReservedForScavenging;++Row)
                for(int32 Col=0;Col<4;++Col)
                    if(FVector2D::Distance(FVector2D(X,Y),Center+FVector2D((Col-1.5f)*9200.f,(Row-1.f)*9400.f))<3600.f)
                        { bReservedForScavenging=true; break; }
            if(bReservedForScavenging) continue;
            const float Height=Random.FRandRange(550,3500);
            const float SX=Random.FRandRange(3,11), SY=Random.FRandRange(3,10);
            const FRotator Yaw(0,Random.RandRange(0,3)*90.f,0);
            const FVector Base(X,Y,0);
            auto AtLocal=[&](const FVector& Offset) {return Base+Yaw.RotateVector(Offset);};
            Add(Concrete,AtLocal(FVector(0,0,Height*.5f)),FVector(SX,SY,Height/100.f),Yaw);
            Add(Roofs,AtLocal(FVector(0,0,Height+35.f)),FVector(SX+.24f,SY+.24f,.7f),Yaw);
            // The original towers were plain rectangular blocks: add visible windows and
            // intermittent boarded openings on their road-facing walls.
            const int32 Floors=FMath::Clamp(FMath::FloorToInt(Height/295.f),1,11);
            const int32 Bays=FMath::Clamp(FMath::FloorToInt(SX*100.f/185.f),2,6);
            for(int32 Floor=0;Floor<Floors;++Floor)
            {
                const float Z=Floor*295.f+165.f;
                if(Z+85.f>=Height) continue;
                for(int32 Bay=0;Bay<Bays;++Bay)
                {
                    const float LocalX=(Bay-(Bays-1)*.5f)*172.f;
                    if(FMath::Abs(LocalX)+65.f>=SX*50.f) continue;
                    const FVector GlassAt=AtLocal(FVector(LocalX,-SY*50.f-7.f,Z));
                    Add(WindowFrames,GlassAt,FVector(1.38f,.12f,1.84f),Yaw);
                    Add(Windows,AtLocal(FVector(LocalX,-SY*50.f-15.f,Z)),FVector(1.16f,.13f,1.64f),Yaw);
                    // Some windows are shuttered or boarded rather than identical blue rectangles.
                    if(Random.FRand()<.18f)
                        Add(Shutters,AtLocal(FVector(LocalX,-SY*50.f-23.f,Z)),FVector(1.25f,.13f,.23f),Yaw);
                }
            }
            Add(DoorFrames,AtLocal(FVector(0,-SY*50.f-13.f,135.f)),FVector(1.6f,.15f,2.65f),Yaw);
            if(I%6==0)
                Add(RooftopVents,AtLocal(FVector(SX*14.f,SY*12.f,Height+155.f)),FVector(.8f,.8f,2.4f),Yaw);
            if(I%9==0)
                Add(Antennas,AtLocal(FVector(0,0,Height+900.f)),FVector(.9f,.9f,18.f));
        }
    }

    // Untended overgrown forest with thousands of batched render instances.
    for (int32 I=0; I<TreeCount; ++I)
    {
        float X=Random.FRandRange(-WorldHalfSize+6000,WorldHalfSize-6000);
        float Y=Random.FRandRange(-WorldHalfSize+6000,WorldHalfSize-6000);
        const FVector2D Pos(X,Y);
        bool bTooUrban=false;
        for (const FVector2D& C:TownCenters) if (FVector2D::Distance(Pos,C)<57000) { bTooUrban=true; break; }
        if (bTooUrban || FMath::Abs(X)<1700 || FMath::Abs(Y)<1700 || Pos.Size()<11000
            || RiverLateralDistanceAt(X,Y)<10500.f) continue;
        // Don't grow trees on very steep rock faces / highest alpine ridges.
        const float Elevation=TerrainHeightAt(X,Y);
        if(Elevation<SeaLevelCm+280.f || Elevation>46000.f
            || FMath::Abs(TerrainHeightAt(X+1200.f,Y)-Elevation)>1800.f
            || FMath::Abs(TerrainHeightAt(X,Y+1200.f)-Elevation)>1800.f) continue;
        const float H=Random.FRandRange(500,1700);
        const float Width=Random.FRandRange(1.1f,3.2f);
        Add(TreeTrunks,FVector(X,Y,H*.27f),FVector(Width,Width,H/185.f),FRotator(0,Random.FRandRange(0,360),0));
        Add(TreeCrowns,FVector(X,Y,H*.77f),FVector(Width*4,Width*4,H/120.f),FRotator(0,Random.FRandRange(0,360),0));
    }

    // Broken stone, infected ground and ruins.
    for (int32 I=0; I<2400; ++I)
    {
        const float X=Random.FRandRange(-WorldHalfSize+3000,WorldHalfSize-3000);
        const float Y=Random.FRandRange(-WorldHalfSize+3000,WorldHalfSize-3000);
        if (FMath::Abs(X)<1700 || FMath::Abs(Y)<1700 || FVector2D(X,Y).Size()<8000
            || RiverLateralDistanceAt(X,Y)<2600.f) continue;
        if(TerrainHeightAt(X,Y)<SeaLevelCm+140.f) continue;
        const float H=Random.FRandRange(120,1300);
        if (I%4==0) Add(Fissures,FVector(X,Y,14),FVector(Random.FRandRange(10,50),Random.FRandRange(2,8),.07f),FRotator(0,Random.FRandRange(0,360),0));
        else Add(Rocks,FVector(X,Y,H*.40f),FVector(Random.FRandRange(2,13),Random.FRandRange(2,9),H/100.f),FRotator(Random.FRandRange(-12,12),Random.FRandRange(0,360),Random.FRandRange(-10,10)));
    }

    // Isolated coastal boulders along four genuine map edges (not an old
    // circular invisible wall that cut through forests and near cities).
    for (int32 I=0; I<230; ++I)
    {
        const int32 Edge=I%4;
        const float Along=Random.FRandRange(-WorldHalfSize,WorldHalfSize);
        const float Coastal=WorldHalfSize-Random.FRandRange(6500.f,44000.f);
        const float X=(Edge==0)?Coastal:((Edge==1)?-Coastal:Along);
        const float Y=(Edge==2)?Coastal:((Edge==3)?-Coastal:Along);
        const float TerrainZ=TerrainHeightAt(X,Y);
        // A few outcrops breach the water, most remain on dry shores.
        if(TerrainZ<SeaLevelCm-900.f) continue;
        const float H=Random.FRandRange(450.f,1950.f);
        Add(Rocks,FVector(X,Y,H*.4f),
            FVector(Random.FRandRange(3.f,10.f),Random.FRandRange(3.f,10.f),H/100.f),
            FRotator(0.f,Random.FRandRange(0.f,180.f),0.f));
    }

    // Environmental storytelling: isolated fields of bone-like black obelisks.
    for (int32 I=0; I<115; ++I)
    {
        const float X=Random.FRandRange(-WorldHalfSize*.88f,WorldHalfSize*.88f);
        const float Y=Random.FRandRange(-WorldHalfSize*.88f,WorldHalfSize*.88f);
        if (FVector2D(X,Y).Size()<10000) continue;
        const float H=Random.FRandRange(350,1600);
        Add(Totems,FVector(X,Y,H*.5f),FVector(Random.FRandRange(.7f,2),Random.FRandRange(.7f,2),H/100.f),FRotator(0,Random.FRandRange(0,360),0));
    }

    // Fog + low moonlight + cold overcast ambient. Effects are gameplay-time actors.
    if (AExponentialHeightFog* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>())
    {
        Fog->GetComponent()->SetFogDensity(.0135f);
        Fog->GetComponent()->SetFogHeightFalloff(.09f);
        Fog->GetComponent()->SetVolumetricFog(true);
        Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(.035f,.075f,.085f));
    }
    GetWorld()->SpawnActor<ASkyAtmosphere>();
    if (ADirectionalLight* Moon=GetWorld()->SpawnActor<ADirectionalLight>())
    {
        Moon->SetActorRotation(FRotator(-17,-37,0));
        Moon->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Moon->GetLightComponent()->SetIntensity(.85f);
        Moon->GetLightComponent()->SetAtmosphereSunLight(true);
        Moon->GetLightComponent()->SetLightColor(FLinearColor(.42f,.59f,.74f));
    }
    if (ASkyLight* Sky=GetWorld()->SpawnActor<ASkyLight>())
    {
        Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Sky->GetLightComponent()->SetIntensity(.45f);
        Sky->GetLightComponent()->SetRealTimeCaptureEnabled(true);
    }
    if (APostProcessVolume* Grade=GetWorld()->SpawnActor<APostProcessVolume>())
    {
        Grade->bUnbound=true;
        Grade->Settings.bOverride_VignetteIntensity=true;
        Grade->Settings.VignetteIntensity=.20f;
        Grade->Settings.bOverride_ColorSaturation=true;
        Grade->Settings.ColorSaturation=FVector4(.84f,.87f,.90f,1.f);
        Grade->Settings.bOverride_BloomIntensity=true;
        Grade->Settings.BloomIntensity=.38f;
        Grade->Settings.bOverride_ColorContrast=true;
        Grade->Settings.ColorContrast=FVector4(1.05f,1.04f,1.025f,1.f);
        Grade->Settings.bOverride_AutoExposureBias=true;
        Grade->Settings.AutoExposureBias=.25f;
        Grade->Settings.bOverride_MotionBlurAmount=true;
        Grade->Settings.MotionBlurAmount=0.f;
        Grade->Settings.bOverride_FilmGrainIntensity=true;
        Grade->Settings.FilmGrainIntensity=.08f;
    }
}
void AHorrorWorldDirector::CreateObjectives()
{
    UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    const FVector CoreLocation(385000,370000,5100);
    auto* Core=GetWorld()->SpawnActor<AHorrorCore>(CoreLocation,FRotator::ZeroRotator);
    auto* Ring=Group(TEXT("CorePerimeter"),TEXT("Cube"),FLinearColor(.11f,.035f,.035f),true);
    // Visual structure for mega hives is now authored by ADZMegaNestZone;
    // do not recreate the old opaque spheres, cones, or giant block huts.
    for (int32 I=0; I<28; ++I)
    {
        const float A=I*2.f*PI/28.f;
        const float X=CoreLocation.X+FMath::Cos(A)*7400;
        const float Y=CoreLocation.Y+FMath::Sin(A)*7400;
        Add(Ring,FVector(X,Y,670),FVector(3.5f,3.5f,13.4f),FRotator(0,FMath::RadiansToDegrees(A),0));
    }

    for (int32 I=0; I<NestCount; ++I)
    {
        if (Save && Save->DestroyedNestIds.Contains(I)) continue;
        const bool bMegaNest = (I % 9 == 0) || (I == NestCount-1);
        const float Angle=I*2.f*PI/NestCount+Random.FRandRange(-.17f,.17f);
        const float Radius=FMath::Lerp(47000.f,425000.f,FMath::Pow((I+1.f)/NestCount,.74f));
        const float NX=FMath::Cos(Angle)*Radius;
        const float NY=FMath::Sin(Angle)*Radius;
        const FVector Position(NX,NY,TerrainHeightAt(NX,NY)+190.f);
        if (FVector::DistSquared2D(Position,CoreLocation)<17500.f*17500.f) continue;

        // Mega nests construct an enterable courtyard, chamber, gates, weakpoints,
        // and an almost invisible dome in ADZMegaNestZone after spawning.
        const FTransform Transform(FRotator(0,Random.FRandRange(0,360),0),Position);
        AHorrorSpawner* Nest=GetWorld()->SpawnActorDeferred<AHorrorSpawner>(AHorrorSpawner::StaticClass(),Transform);
        if (!Nest) continue;
        Nest->NestId=I;
        Nest->bMegaNest = bMegaNest;
        if (bMegaNest)
        {
            Nest->MaxAlive=16;
            Nest->MaxHealth=7500.f;
            Nest->SpawnInterval=1.95f;
            Nest->SpawnRadius=2600.f;
            Nest->ActivationRange=28000.f;
            Nest->ZoneRadius = 18000.f;
            Nest->DefenseNodeCount = 6;
            Nest->SpeciesPool = {EEnemySpecies::ZombieHuman,EEnemySpecies::ZombieHuman,EEnemySpecies::ZombieDog,EEnemySpecies::ZombieDeer,EEnemySpecies::Mutant,EEnemySpecies::Mutant};
        }
        else
        {
            Nest->MaxAlive=(I%5==0)?10:6;
            if (I%4==0) Nest->SpeciesPool={EEnemySpecies::ZombieDog,EEnemySpecies::ZombieDeer,EEnemySpecies::ZombieCrow};
            else if (I%6==0) Nest->SpeciesPool={EEnemySpecies::Mutant,EEnemySpecies::ZombieHuman};
        }
        UGameplayStatics::FinishSpawningActor(Nest,Transform);
    }
}

void AHorrorWorldDirector::CreateTransport()
{
    // Spawn discoverable usable transports close to the safe starting point and farther towns.
    struct FVehicleSpot { FVector Position; EDZVehicleType Type; float Yaw; };
    const FVehicleSpot Spots[] = {
        {FVector(1800,900,240), EDZVehicleType::Buggy,35.f},
        {FVector(-1900,1350,260), EDZVehicleType::ArmoredTruck,-20.f},
        {FVector(1750,-2350,360), EDZVehicleType::Helicopter,110.f},
        {FVector(-152000,-87000,260), EDZVehicleType::Buggy,90.f},
        {FVector(133000,-125000,280), EDZVehicleType::ArmoredTruck,45.f},
        {FVector(-51000,156000,320), EDZVehicleType::Helicopter,0.f},
        {FVector(93000,105000,260), EDZVehicleType::Buggy,130.f},
        {FVector(-94000,45000,320), EDZVehicleType::Helicopter,70.f},
        {FVector(194000,-210000,260), EDZVehicleType::ArmoredTruck,-80.f},
        {FVector(-300000,-210000,270), EDZVehicleType::Buggy,15.f},
        {FVector(272000,-305000,300), EDZVehicleType::ArmoredTruck,15.f},
        {FVector(-157000,291000,330), EDZVehicleType::Helicopter,15.f},
        {FVector(306000,211000,270), EDZVehicleType::Buggy,15.f},
        {FVector(-327000,243000,300), EDZVehicleType::ArmoredTruck,15.f}
    };
    for(const FVehicleSpot& Spot:Spots)
    {
        const FTransform Transform(FRotator(0,Spot.Yaw,0),Spot.Position+FVector(0.f,0.f,TerrainHeightAt(Spot.Position.X,Spot.Position.Y)));
        ADZVehicle* Vehicle=GetWorld()->SpawnActorDeferred<ADZVehicle>(ADZVehicle::StaticClass(),Transform);
        if(Vehicle)
        {
            Vehicle->VehicleType=Spot.Type;
            UGameplayStatics::FinishSpawningActor(Vehicle,Transform);
        }
    }
    for(int32 I=0;I<2;++I)
    {
        const FVector Position(450.f, I?1400.f:-1400.f,110.f);
        const FTransform Transform(FRotator(0,I?90.f:-90.f,0),Position);
        if(ADZDefense* Turret=GetWorld()->SpawnActorDeferred<ADZDefense>(ADZDefense::StaticClass(),Transform))
        {
            Turret->DefenseType=EDZDefenseType::AutoTurret;
            UGameplayStatics::FinishSpawningActor(Turret,Transform);
        }
    }
}


void AHorrorWorldDirector::SpawnHingedPanel(const FVector& HingeLocation,
    const FRotator& Orientation,bool bWindow,bool bReverse,float WidthCm,float HeightCm)
{
    const FTransform Transform(Orientation,HingeLocation);
    ADZHingedPanel* Panel=GetWorld()->SpawnActorDeferred<ADZHingedPanel>(ADZHingedPanel::StaticClass(),Transform);
    if(!Panel) return;
    Panel->PanelKind=bWindow?EDZHingedPanelKind::Window:EDZHingedPanelKind::Door;
    Panel->bReverseLeaf=bReverse;
    Panel->WidthCm=WidthCm;
    Panel->HeightCm=HeightCm;
    UGameplayStatics::FinishSpawningActor(Panel,Transform);
}

void AHorrorWorldDirector::CreateAccessibleSettlements()
{
    auto* Floor=Group(TEXT("ScavengeConcreteFloors"),TEXT("Cube"),FLinearColor(.20f,.21f,.20f),true);
    auto* Walls=Group(TEXT("ScavengeConcreteWalls"),TEXT("Cube"),FLinearColor(.27f,.29f,.26f),true);
    auto* Roof=Group(TEXT("ScavengeMetalRoofs"),TEXT("Cube"),FLinearColor(.13f,.15f,.17f),true);
    auto* Racks=Group(TEXT("ScavengeMetalRacks"),TEXT("Cube"),FLinearColor(.20f,.17f,.14f),true);
    auto* Desks=Group(TEXT("ScavengeWoodenFurniture"),TEXT("Cube"),FLinearColor(.24f,.15f,.10f),true);
    auto* Signs=Group(TEXT("ScavengeShopSigns"),TEXT("Cube"),FLinearColor(.64f,.26f,.12f),false);
    auto* Posts=Group(TEXT("ScavengeStreetPosts"),TEXT("Cylinder"),FLinearColor(.20f,.22f,.24f),true);
    auto* GroundRoad=Group(TEXT("ScavengeAccessRoads"),TEXT("Cube"),FLinearColor(.09f,.10f,.11f),false);
    auto* ShackFloor=Group(TEXT("ShackFloors"),TEXT("Cube"),FLinearColor(.20f,.17f,.14f),true);
    auto* ShackWalls=Group(TEXT("ShackWalls"),TEXT("Cube"),FLinearColor(.17f,.13f,.10f),true);
    auto* ShackRoof=Group(TEXT("ShackRoofs"),TEXT("Cube"),FLinearColor(.09f,.08f,.08f),true);
    auto* ShackPosts=Group(TEXT("ShackPosts"),TEXT("Cylinder"),FLinearColor(.17f,.14f,.10f),true);
    auto SpawnCache=[&](const FVector& At,int32 ID,EDZContainerKind Kind)
    {
        const FTransform T(FRotator(0,0,0),At);
        if(ADZLootContainer* Cache=GetWorld()->SpawnActorDeferred<ADZLootContainer>(ADZLootContainer::StaticClass(),T))
        {
            Cache->ContainerId=ID;
            Cache->Kind=Kind;
            UGameplayStatics::FinishSpawningActor(Cache,T);
        }
    };
    auto Building=[&](FVector C,int32 ID,int32 BuildingKind)
    {
        Add(Floor,C+FVector(0,0,10),FVector(22,17,.34f));
        Add(Walls,C+FVector(1100,0,290),FVector(.45f,17,5.35f));
        for(int32 Side : TArray<int32>{-1,1})
        {
            const float WallY=Side*850.f;
            Add(Walls,C+FVector(0,WallY,120),FVector(22,.45f,2.0f));
            Add(Walls,C+FVector(0,WallY,480),FVector(22,.45f,1.55f));
            Add(Walls,C+FVector(-637.5f,WallY,315),FVector(9.25f,.45f,1.9f));
            Add(Walls,C+FVector(637.5f,WallY,315),FVector(9.25f,.45f,1.9f));
            SpawnHingedPanel(C+FVector(Side<0?-175.f:175.f,WallY,220.f),FRotator(0,90,0),true,Side<0,350.f,190.f);
        }
        Add(Walls,C+FVector(-1100,625,290),FVector(.45f,4.5f,5.35f));
        Add(Walls,C+FVector(-1100,-625,290),FVector(.45f,4.5f,5.35f));
        Add(Walls,C+FVector(-1100,0,501),FVector(.45f,7.8f,1.14f));
        SpawnHingedPanel(C+FVector(-1100,-390,20),FRotator::ZeroRotator,false,false,385.f,420.f);
        SpawnHingedPanel(C+FVector(-1100,390,20),FRotator::ZeroRotator,false,true,385.f,420.f);
        Add(Walls,C+FVector(100,-545,285),FVector(.26f,6.1f,5.3f));
        Add(Walls,C+FVector(100,545,285),FVector(.26f,6.1f,5.3f));
        Add(Walls,C+FVector(100,0,501),FVector(.26f,4.8f,1.14f));
        SpawnHingedPanel(C+FVector(100,-239,20),FRotator::ZeroRotator,false,false,475.f,420.f);
        Add(Roof,C+FVector(0,0,570),FVector(22.2f,17.2f,.28f));
        Add(Signs,C+FVector(-1120,0,494),FVector(.10f,4.0f,.65f));
        Add(GroundRoad,C+FVector(-1900,0,4),FVector(18,6,.08f));
        for(int32 YSign : TArray<int32>{-1,1})
        {
            Add(Posts,C+FVector(-1050,YSign*920,380),FVector(.24f,.24f,7.2f));
            Add(Desks,C+FVector(420,YSign*610,108),FVector(4.8f,1.95f,.32f));
            Add(Racks,C+FVector(780,YSign*570,270),FVector(1.6f,1.25f,3.6f));
        }
        const EDZContainerKind K0=BuildingKind==1?EDZContainerKind::MedicalCabinet:
            BuildingKind==2?EDZContainerKind::GunLocker:BuildingKind==3?EDZContainerKind::MilitaryChest:
            BuildingKind==4?EDZContainerKind::CashRegister:BuildingKind==5?EDZContainerKind::Toolbox:EDZContainerKind::Wardrobe;
        const EDZContainerKind K1=BuildingKind==1?EDZContainerKind::MedicalCabinet:
            BuildingKind==2?EDZContainerKind::GunLocker:BuildingKind==3?EDZContainerKind::SupplyChest:
            BuildingKind==4?EDZContainerKind::CashRegister:BuildingKind==5?EDZContainerKind::Toolbox:EDZContainerKind::Cupboard;
        SpawnCache(C+FVector(700, 330,25),ID*10+0,K0);
        SpawnCache(C+FVector(700,-330,25),ID*10+1,K1);
        SpawnCache(C+FVector(-200,570,25),ID*10+2,BuildingKind%3==0?EDZContainerKind::Wardrobe:EDZContainerKind::SupplyChest);
        SpawnCache(C+FVector(-200,-570,25),ID*10+3,BuildingKind%3==1?EDZContainerKind::MedicalCabinet:EDZContainerKind::Cupboard);
        SpawnCache(C+FVector(490,-260,25),ID*10+4,BuildingKind==2?EDZContainerKind::MilitaryChest:
            BuildingKind==4?EDZContainerKind::CashRegister:EDZContainerKind::Toolbox);
        if(BuildingKind==5)
        {
            const FVector TerminalLocation=C+FVector(0,470,165);
            const FTransform T(FRotator::ZeroRotator,TerminalLocation);
            if(ADZGarage* G=GetWorld()->SpawnActorDeferred<ADZGarage>(ADZGarage::StaticClass(),T))
            {
                G->GarageId=ID;
                const int32 Offer=(ID/12)%3;
                G->Stock=Offer==2?EDZVehicleType::Helicopter:(Offer==1?EDZVehicleType::ArmoredTruck:EDZVehicleType::Buggy);
                G->Price=G->Stock==EDZVehicleType::Helicopter?2600:(G->Stock==EDZVehicleType::ArmoredTruck?1450:650);
                UGameplayStatics::FinishSpawningActor(G,T);
            }
        }
    };
    auto Shack=[&](FVector C,int32 ID)
    {
        Add(ShackFloor,C+FVector(0,0,12),FVector(11,8,.26f));
        for(int32 CornerX : TArray<int32>{-1,1})
            for(int32 CornerY : TArray<int32>{-1,1})
                Add(ShackPosts,C+FVector(CornerX*480.f,CornerY*330.f,160),FVector(.16f,.16f,4.2f));
        Add(ShackWalls,C+FVector(0,380,190),FVector(11,.42f,3.5f));
        Add(ShackWalls,C+FVector(0,-380,190),FVector(11,.42f,3.5f));
        Add(ShackWalls,C+FVector(550,0,190),FVector(.42f,8.f,3.5f));
        Add(ShackWalls,C+FVector(-550,190,190),FVector(.42f,4.0f,3.5f));
        Add(ShackWalls,C+FVector(-550,-215,190),FVector(.42f,3.5f,3.5f));
        Add(ShackRoof,C+FVector(0,0,405),FVector(12,.45f,6.5f),FRotator(0,0,26));
        Add(ShackRoof,C+FVector(0,0,405),FVector(12,.45f,6.5f),FRotator(0,0,-26));
        SpawnHingedPanel(C+FVector(-550,-18,20),FRotator::ZeroRotator,false,false,180.f,360.f);
        SpawnHingedPanel(C+FVector(0,380,145),FRotator(0,90,0),true,false,180.f,120.f);
        SpawnCache(C+FVector(210,120,25),4000+ID*10,EDZContainerKind::Cupboard);
        SpawnCache(C+FVector(215,-120,25),4000+ID*10+1,EDZContainerKind::Wardrobe);
        SpawnCache(C+FVector(-180,130,25),4000+ID*10+2,EDZContainerKind::SupplyChest);
    };

    const FVector2D Districts[]={
        FVector2D(-300000,-210000),FVector2D(270000,-310000),
        FVector2D(-155000,290000),FVector2D(305000,210000),
        FVector2D(-330000,245000),FVector2D(125000,-95000)};
    for(int32 D=0;D<6;++D)
    {
        for(int32 Row=0;Row<3;++Row)
            for(int32 Col=0;Col<4;++Col)
            {
                const int32 LocalID=Row*4+Col;
                FVector Center(Districts[D].X+(Col-1.5f)*9200.f,Districts[D].Y+(Row-1.f)*9400.f,0);
                Building(Center,D*12+LocalID,LocalID==0?5:(LocalID%5));
            }
    }
    const FVector SafeBlocks[]={
        FVector(6200,8500,0),FVector(6200,-8500,0),FVector(16500,8500,0),
        FVector(16500,-8500,0),FVector(27000,9500,0),FVector(27000,-9500,0)};
    for(int32 I=0;I<6;++I) Building(SafeBlocks[I],80+I,I==2?5:(I%5));
    const FVector Remote[]={
        FVector(-265000,90000,0),FVector(-75000,-270000,0),FVector(90000,345000,0),
        FVector(355000,-70000,0),FVector(-420000,-60000,0),FVector(25000,-405000,0),
        FVector(395000,310000,0),FVector(-95000,85000,0)};
    for(int32 I=0;I<8;++I) Building(Remote[I],100+I,I==4?5:(I%5));

    const FVector ShackBases[]={
        FVector(-210000,-145000,0),FVector(-180000,-165000,0),FVector(-148000,-184000,0),
        FVector(180000,-250000,0),FVector(205000,-236000,0),FVector(240000,-221000,0),
        FVector(-245000,252000,0),FVector(-226000,272000,0),FVector(-206000,292000,0),
        FVector(289000,168000,0),FVector(310000,182000,0),FVector(332000,196000,0),
        FVector(-358000,190000,0),FVector(-382000,210000,0),FVector(-406000,232000,0),
        FVector(118000,-118000,0),FVector(143000,-128000,0),FVector(167000,-138000,0)};
    for(int32 I=0; I<18; ++I)
    {
        Shack(ShackBases[I], I);
    }
}


void AHorrorWorldDirector::CreateStoryTowns()
{
    // Greendale and Riverdale receive distinct playable neighborhoods and landmarks.
    // Exterior shells use instancing; every small row house has an openable entrance.
    auto* ResidentialFloor=Group(TEXT("StoryResidentialConcreteFloor"),TEXT("Cube"),FLinearColor(.19f,.20f,.19f),true);
    auto* ResidentialWalls=Group(TEXT("StoryResidentialConcreteWalls"),TEXT("Cube"),FLinearColor(.25f,.23f,.20f),true);
    auto* ResidentialRoof=Group(TEXT("StoryResidentialRoof"),TEXT("Cube"),FLinearColor(.13f,.14f,.16f),true);
    auto* ResidentialWindows=Group(TEXT("StoryResidentialGlassWindows"),TEXT("Cube"),FLinearColor(.11f,.22f,.25f),false);
    auto* IronFences=Group(TEXT("StoryTownMetalFences"),TEXT("Cube"),FLinearColor(.12f,.13f,.12f),true);
    auto* Tombstones=Group(TEXT("GreendaleRockTombstones"),TEXT("Cube"),FLinearColor(.21f,.23f,.21f),true);
    auto* TownRoads=Group(TEXT("StoryTownRoads"),TEXT("Cube"),FLinearColor(.075f,.075f,.085f),false);
    auto* Square=Group(TEXT("StoryTownConcreteSquare"),TEXT("Cube"),FLinearColor(.2f,.21f,.20f),true);
    // Town residents now use these eight real street shelters during dangerous weather.
    auto* ShelterRoofs=Group(TEXT("D3TownShelterMetalRoofs"),TEXT("Cube"),FLinearColor(.12f,.13f,.14f),true);
    auto* ShelterPillars=Group(TEXT("D3TownShelterPillars"),TEXT("Cylinder"),FLinearColor(.17f,.18f,.18f),true);
    auto* ShelterBenches=Group(TEXT("D3TownShelterBenches"),TEXT("Cube"),FLinearColor(.18f,.13f,.10f),true);
    auto* ShelterLamps=Group(TEXT("D3TownShelterLampGlass"),TEXT("Sphere"),FLinearColor(.95f,.71f,.39f),false);
    // D5: physical gathering area for townsfolk, assembled from reusable instances.
    auto* MarketBenches=Group(TEXT("D5MarketWoodBenches"),TEXT("Cube"),FLinearColor(.23f,.15f,.10f),true);
    auto* MarketStallRoofs=Group(TEXT("D5MarketMetalRoofs"),TEXT("Cube"),FLinearColor(.17f,.16f,.13f),true);
    auto* MarketStallPosts=Group(TEXT("D5MarketWoodPosts"),TEXT("Cylinder"),FLinearColor(.26f,.19f,.12f),true);
    auto* MarketLanterns=Group(TEXT("D5MarketGlassLanterns"),TEXT("Sphere"),FLinearColor(.72f,.47f,.21f),false);
    struct FTown { float X;float Y;const TCHAR* Name;FLinearColor Color; };
    const FTown Towns[] = {
        {-155000.f,290000.f,TEXT("GREENDALE"),FLinearColor(.27f,.15f,.38f)},
        {305000.f,210000.f,TEXT("RIVERDALE"),FLinearColor(.3f,.24f,.16f)}
    };
    for(int32 T=0;T<2;++T)
    {
        const FTown& Place=Towns[T];
        const FVector City(Place.X,Place.Y,0.f);
        Add(Square,City+FVector(0,0,3),FVector(34.f,34.f,.08f));
        // Three simple accessible market stalls, with room for NPC gatherings.
        // Realistic imported marketplace meshes can replace these components later.
        for(int32 Stall=0;Stall<3;++Stall)
        {
            const FVector StallPos=City+FVector((Stall-1)*1000.f,1500.f,0.f);
            Add(MarketStallRoofs,StallPos+FVector(0,0,365),FVector(6.6f,3.7f,.23f));
            Add(MarketBenches,StallPos+FVector(0,-80,108),FVector(5.6f,2.5f,.32f));
            for(const float XSide:{-250.f,250.f})
                for(const float YSide:{-120.f,120.f})
                    Add(MarketStallPosts,StallPos+FVector(XSide,YSide,180.f),FVector(.14f,.14f,3.5f));
            Add(MarketLanterns,StallPos+FVector(0,0,352),FVector(.38f));
        }
        for(int32 Seat=0;Seat<4;++Seat)
        {
            const float Angle=Seat*.5f*PI;
            Add(MarketBenches,City+FVector(FMath::Cos(Angle)*2700.f,FMath::Sin(Angle)*2700.f,90.f),FVector(4.f,1.2f,.4f),FRotator(0,FMath::RadiansToDegrees(Angle),0));
        }
        // Open-sided shelters are placed away from the main roads; no solid wall blocks access.
        const FVector2D ShelterOffsets[] = {
            FVector2D(4500.f,4500.f), FVector2D(-4500.f,4500.f),
            FVector2D(4500.f,-4500.f), FVector2D(-4500.f,-4500.f)
        };
        for(const FVector2D& Offset : ShelterOffsets)
        {
            const FVector Shelter(City.X+Offset.X,City.Y+Offset.Y,0.f);
            Add(ShelterRoofs,Shelter+FVector(0,0,363),FVector(7.2f,5.6f,.25f));
            Add(ShelterBenches,Shelter+FVector(0,230,78),FVector(4.5f,.85f,.35f));
            for(int32 XSide : {-1,1})
                for(int32 YSide : {-1,1})
                    Add(ShelterPillars,Shelter+FVector(290.f*XSide,205.f*YSide,177.f),FVector(.19f,.19f,3.55f));
            Add(ShelterLamps,Shelter+FVector(0,0,336),FVector(.38f,.38f,.16f));
            const FVector LampAt(Shelter.X,Shelter.Y,TerrainHeightAt(Shelter.X,Shelter.Y)+330.f);
            if(APointLight* WarmLight=GetWorld()->SpawnActor<APointLight>(LampAt,FRotator::ZeroRotator))
            {
                WarmLight->Tags.Add(TEXT("DZTownNightLamp"));
                WarmLight->GetLightComponent()->SetIntensity(2600.f);
                if (UPointLightComponent* PointLight = Cast<UPointLightComponent>(WarmLight->GetLightComponent()))
                {
                    PointLight->SetAttenuationRadius(1400.f);
                }
                WarmLight->GetLightComponent()->SetLightColor(FLinearColor(.9f,.55f,.32f));
                WarmLight->GetLightComponent()->SetCastShadows(false);
            }
        }
        // Center sign is genuine 3D text, not a label painted on a concept map.
        UTextRenderComponent* Sign=NewObject<UTextRenderComponent>(this,T==0?TEXT("GreendaleWelcome"):TEXT("RiverdaleWelcome"));
        Sign->SetupAttachment(RootComponent);
        Sign->SetText(FText::FromString(Place.Name));
        Sign->SetWorldSize(500.f);
        Sign->SetRelativeLocation(City+FVector(0,0,TerrainHeightAt(City.X,City.Y)+800.f));
        Sign->SetRelativeRotation(FRotator(0,90.f,0));
        Sign->SetTextRenderColor(T==0?FColor(174,135,202):FColor(216,194,149));
        AddInstanceComponent(Sign);Sign->RegisterComponent();
        // 16 additional accessible row houses per town; placed around existing 12 shops.
        for(int32 H=0;H<16;++H)
        {
            const float A=H*2.f*PI/16.f;
            const float R=(H%2==0)?37000.f:45000.f;
            FVector Center(Place.X+FMath::Cos(A)*R,Place.Y+FMath::Sin(A)*R,0.f);
            Add(ResidentialFloor,Center+FVector(0,0,15),FVector(12.f,9.f,.3f));
            Add(ResidentialWalls,Center+FVector(0,-450.f,250.f),FVector(12.f,.34f,4.8f));
            Add(ResidentialWalls,Center+FVector(0,450.f,250.f),FVector(12.f,.34f,4.8f));
            Add(ResidentialWalls,Center+FVector(600.f,0,250),FVector(.34f,9.f,4.8f));
            // West entrance opening: lower wall posts and a lintel.
            Add(ResidentialWalls,Center+FVector(-600.f,-310.f,250.f),FVector(.34f,2.8f,4.8f));
            Add(ResidentialWalls,Center+FVector(-600.f,310.f,250.f),FVector(.34f,2.8f,4.8f));
            Add(ResidentialWalls,Center+FVector(-600.f,0.f,455.f),FVector(.34f,3.2f,.9f));
            Add(ResidentialRoof,Center+FVector(0,0,520),FVector(12.3f,9.3f,.28f));
            Add(ResidentialWindows,Center+FVector(15.f,-463.f,240.f),FVector(2.8f,.06f,2.5f));
            Add(ResidentialWindows,Center+FVector(15.f,463.f,240.f),FVector(2.8f,.06f,2.5f));
            SpawnHingedPanel(Center+FVector(-600.f,-130.f,24.f),FRotator::ZeroRotator,false,false,250.f,390.f);
            // A physical loot container in each of the 32 new row houses.
            const FTransform LootTransform(FRotator::ZeroRotator,
                Center+FVector(160.f,120.f,TerrainHeightAt(Center.X,Center.Y)+45.f));
            if(ADZLootContainer* HomeCache=GetWorld()->SpawnActorDeferred<ADZLootContainer>(
                ADZLootContainer::StaticClass(),LootTransform))
            {
                HomeCache->ContainerId=6000+T*100+H;
                HomeCache->Kind=(H%3==0)?EDZContainerKind::MedicalCabinet:EDZContainerKind::Wardrobe;
                UGameplayStatics::FinishSpawningActor(HomeCache,LootTransform);
            }
            // Backyard fencing, separate from the walkable doorway.
            Add(IronFences,Center+FVector(1000.f,0,105.f),FVector(.17f,17.f,2.f));
        }
        // A symbolic town landmark: Greendale cemetery versus Riverdale industrial zone.
        for(int32 K=0;K<12;++K)
        {
            const float Offset=K*720.f-4000.f;
            FVector Pos=City+FVector((T==0?-28000.f:25000.f),Offset,115.f);
            if(T==0)Add(Tombstones,Pos,FVector(1.0f,.6f,2.25f));
            else Add(IronFences,Pos,FVector(.24f,.24f,8.f));
        }
        Add(TownRoads,City+FVector(0,0,5),FVector(850.f,5.f,.08f));
        Add(TownRoads,City+FVector(0,0,5),FVector(5.f,850.f,.08f));
    }
}
