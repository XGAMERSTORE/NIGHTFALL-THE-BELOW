#include "DZWeatherDirector.h"
#include "DZTornado.h"
#include "HorrorWorldDirector.h"
#include "Components/SceneComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

ADZWeatherDirector::ADZWeatherDirector()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.20f;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("WeatherRoot"));
    RootComponent=SceneRoot;
    LocalRain=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("LocalRainStreaks"));
    LocalRain->SetupAttachment(SceneRoot);
    LocalRain->SetCastShadow(false);
    LocalRain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADZWeatherDirector::BeginPlay()
{
    Super::BeginPlay();
    Moon=Cast<ADirectionalLight>(UGameplayStatics::GetActorOfClass(this,ADirectionalLight::StaticClass()));
    Fog=Cast<AExponentialHeightFog>(UGameplayStatics::GetActorOfClass(this,AExponentialHeightFog::StaticClass()));
    SetWeather(EDZWeatherType::Fog);
    TArray<AActor*> TaggedLamps;
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("DZTownNightLamp"),TaggedLamps);
    for(AActor* Lamp : TaggedLamps)
        if(APointLight* PointLamp=Cast<APointLight>(Lamp)) TownLamps.Add(PointLamp);
    UMaterialInterface* Rain=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Production/Weather/M_DZRainStreak.M_DZRainStreak"));
    if(Rain) LocalRain->SetMaterial(0,Rain);
    else LocalRain->SetVisibility(false);
}
FString ADZWeatherDirector::GetWeatherName() const
{
    switch(CurrentWeather)
    {
        case EDZWeatherType::Clear: return TEXT("Zataženo");
        case EDZWeatherType::Fog: return TEXT("Mlha");
        case EDZWeatherType::Rain: return TEXT("Déšť");
        case EDZWeatherType::Thunderstorm: return TEXT("Bouře a tornáda");
        case EDZWeatherType::Eclipse: return TEXT("Čarodějné zatmění");
    }
    return TEXT("Neznámé");
}
FString ADZWeatherDirector::GetWeatherStatus() const
{
    const int32 Hours=FMath::FloorToInt(TimeOfDayHours)%24;
    const int32 Minutes=FMath::FloorToInt(FMath::Frac(TimeOfDayHours)*60.f);
    return FString::Printf(TEXT("%s | %02d:%02d | vítr %.0f%%"),*GetWeatherName(),Hours,Minutes,WindStrength*28.f);
}
bool ADZWeatherDirector::CalmStormByMagic()
{
    if(CurrentWeather!=EDZWeatherType::Thunderstorm && !IsValid(ActiveTornado.Get()))return false;
    CalmedSeconds=95.f;
    SetWeather(EDZWeatherType::Fog);
    return true;
}
void ADZWeatherDirector::DebugNextWeather()
{
    CalmedSeconds=0.f;
    SetWeather(static_cast<EDZWeatherType>((static_cast<int32>(CurrentWeather)+1)%5));
}
void ADZWeatherDirector::DebugSummonTornado()
{
    CalmedSeconds=0.f;
    SetWeather(EDZWeatherType::Thunderstorm);
    if(IsValid(ActiveTornado.Get()))ActiveTornado->Destroy();
    ActiveTornado=nullptr;
    // Spawn next frame via normal terrain-aware path in Tick().
}
void ADZWeatherDirector::SetWeather(EDZWeatherType NewWeather)
{
    CurrentWeather=NewWeather;
    if(CurrentWeather!=EDZWeatherType::Thunderstorm && IsValid(ActiveTornado.Get()))
    {
        ActiveTornado->Destroy(); ActiveTornado=nullptr;
    }
    UE_LOG(LogTemp,Display,TEXT("DEAD ZONE weather: %s"),*GetWeatherName());
}
void ADZWeatherDirector::Tick(float Dt)
{
    Super::Tick(Dt);
    Elapsed+=Dt;
    CalmedSeconds=FMath::Max(0.f,CalmedSeconds-Dt);
    if(bDynamicWeather && WeatherPeriodSeconds>15.f)
    {
        const int32 Index=FMath::FloorToInt(Elapsed/WeatherPeriodSeconds);
        if(Index!=WeatherIndex)
        {
            WeatherIndex=Index;
            constexpr EDZWeatherType Sequence[]={EDZWeatherType::Fog,EDZWeatherType::Clear,
                EDZWeatherType::Rain,EDZWeatherType::Thunderstorm,EDZWeatherType::Eclipse,
                EDZWeatherType::Rain,EDZWeatherType::Thunderstorm};
            SetWeather(Sequence[Index%UE_ARRAY_COUNT(Sequence)]);
        }
    }
    if(CalmedSeconds>0.f && CurrentWeather==EDZWeatherType::Thunderstorm)SetWeather(EDZWeatherType::Fog);
    TimeOfDayHours=FMath::Fmod(TimeOfDayHours+Dt*24.f/FMath::Max(100.f,FullDayDurationSeconds),24.f);
    const float BaseWind=CurrentWeather==EDZWeatherType::Thunderstorm?2.5f:
        CurrentWeather==EDZWeatherType::Rain?1.35f:CurrentWeather==EDZWeatherType::Eclipse?1.8f:.55f;
    WindStrength=BaseWind*(.87f+.13f*FMath::Sin(Elapsed*.71f)+.05f*FMath::Sin(Elapsed*2.7f));
    WindPhase=FMath::Fmod(WindPhase+Dt*WindStrength,10000.f);
    if(AHorrorWorldDirector* Director=Cast<AHorrorWorldDirector>(UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass())))
    {
        Director->SetFoliageWind(WindStrength);
        Director->SetSurfaceWetness(CurrentWeather==EDZWeatherType::Rain?.65f:
            CurrentWeather==EDZWeatherType::Thunderstorm?1.f:0.1f);
    }

    const float SunHeight=FMath::Sin((TimeOfDayHours-6.f)*(2.f*PI/24.f));
    const float Daylight=FMath::Clamp(SunHeight,0.f,1.f);
    UpdateTownLamps(Daylight);
    if(Moon)
    {
        Moon->SetActorRotation(FRotator(-FMath::Lerp(13.f,70.f,Daylight),-37.f,0.f));
        float Brightness=FMath::Lerp(.2f,2.6f,Daylight);
        if(CurrentWeather==EDZWeatherType::Thunderstorm) Brightness*=.36f;
        else if(CurrentWeather==EDZWeatherType::Eclipse) Brightness*=.08f;
        if(LightningRemaining>0.f) Brightness+=8.f;
        Moon->GetLightComponent()->SetIntensity(Brightness);
        Moon->GetLightComponent()->SetLightColor(LightningRemaining>0.f?
            FLinearColor(.75f,.83f,1.f):FLinearColor(.44f+.3f*Daylight,.59f+.25f*Daylight,.74f+.1f*Daylight));
    }
    if(Fog)
    {
        const float TargetFog=CurrentWeather==EDZWeatherType::Fog?.027f:
            CurrentWeather==EDZWeatherType::Rain?.013f:
            CurrentWeather==EDZWeatherType::Thunderstorm?.019f:
            CurrentWeather==EDZWeatherType::Eclipse?.023f:.005f;
        Fog->GetComponent()->SetFogDensity(TargetFog);
        Fog->GetComponent()->SetFogInscatteringColor(CurrentWeather==EDZWeatherType::Eclipse?
            FLinearColor(.045f,.017f,.07f):FLinearColor(.035f,.075f,.085f));
    }
    APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(Player)
    {
        SetActorLocation(Player->GetActorLocation()+FVector(0,0,250.f));
        RainVisualClock+=Dt;
        if(RainVisualClock>.20f)
        {
            RainVisualClock=0.f;
            const float RainIntensity=CurrentWeather==EDZWeatherType::Rain?.65f:
                CurrentWeather==EDZWeatherType::Thunderstorm?1.f:0.f;
            UpdateRain(Player->GetActorLocation(),RainIntensity);
        }
        if(bEnableTornadoes && CurrentWeather==EDZWeatherType::Thunderstorm && !IsValid(ActiveTornado.Get()))
        {
            const float Angle=FMath::Fmod(Elapsed*.37f,2.f*PI);
            FVector At=Player->GetActorLocation()+FVector(FMath::Cos(Angle)*11000.f,FMath::Sin(Angle)*11000.f,0.f);
            if(AHorrorWorldDirector* Director=Cast<AHorrorWorldDirector>(UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass())))
                At.Z=Director->TerrainHeightAt(At.X,At.Y);
            ActiveTornado=GetWorld()->SpawnActor<ADZTornado>(At,FRotator::ZeroRotator);
        }
    }
    if(CurrentWeather==EDZWeatherType::Thunderstorm)
    {
        LightningCountdown-=Dt;
        if(LightningCountdown<=0.f)
        {
            LightningRemaining=.15f;
            LightningCountdown=FMath::FRandRange(6.f,13.f);
        }
    }
    LightningRemaining=FMath::Max(0.f,LightningRemaining-Dt);
}
void ADZWeatherDirector::UpdateTownLamps(float Daylight)
{
    // Lit town streets react to day/night and magical eclipses, not constant full brightness.
    const float Fade=FMath::Clamp((Daylight-.12f)/.6f,0.f,1.f);
    const float Darkness=1.f-Fade*Fade*(3.f-2.f*Fade);
    const float StormDark=CurrentWeather==EDZWeatherType::Thunderstorm?.8f:0.f;
    const float EclipseDark=CurrentWeather==EDZWeatherType::Eclipse?1.f:0.f;
    const float TargetIntensity=2600.f*FMath::Max(Darkness,FMath::Max(StormDark,EclipseDark));
    for (const TWeakObjectPtr<APointLight>& Lamp : TownLamps)
    {
        if(APointLight* Point=Lamp.Get())
        {
            auto* Light = Point->GetLightComponent(); // ULightComponent* in UE 5.8
            if(Light)Light->SetIntensity(TargetIntensity);
        }
    }
}

void ADZWeatherDirector::UpdateRain(const FVector& Center,float Intensity)
{
    if(Intensity<=0.f){LocalRain->ClearMeshSection(0);return;}
    if(!LocalRain->IsVisible()) return;
    FRandomStream Rand(FMath::FloorToInt(Elapsed*3.f)+2419);
    TArray<FVector> Vertices;TArray<int32> Indices;TArray<FVector> Normals;
    TArray<FVector2D> UVs;TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;
    constexpr int32 DropCount=340;
    Vertices.Reserve(DropCount*4);Indices.Reserve(DropCount*6);
    for(int32 I=0;I<DropCount;++I)
    {
        const FVector P(Rand.FRandRange(-2000.f,2000.f),Rand.FRandRange(-2000.f,2000.f),Rand.FRandRange(-100.f,1350.f));
        const float Bend=WindStrength*42.f;
        const int32 B=Vertices.Num();
        Vertices.Add(P+FVector(-2.f,0,0));
        Vertices.Add(P+FVector(2.f,0,0));
        Vertices.Add(P+FVector(Bend-2.f,0,-125.f));
        Vertices.Add(P+FVector(Bend+2.f,0,-125.f));
        Indices.Add(B);Indices.Add(B+2);Indices.Add(B+1);
        Indices.Add(B+1);Indices.Add(B+2);Indices.Add(B+3);
        for(int32 V=0;V<4;++V)
        {
            Normals.Add(FVector(0,1,0));
            UVs.Add(FVector2D((V%2)?1.f:0.f,(V>=2)?1.f:0.f));
            Colors.Add(FLinearColor(.58f,.69f,.79f,Intensity*.35f));
            Tangents.Add(FProcMeshTangent(1.f,0.f,0.f));
        }
    }
    LocalRain->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,UVs,Colors,Tangents,false);
}
