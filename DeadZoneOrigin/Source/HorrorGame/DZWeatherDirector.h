#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DZWeatherDirector.generated.h"
class ADirectionalLight;
class AExponentialHeightFog;
class ADZTornado;
class APointLight;
class UProceduralMeshComponent;

UENUM(BlueprintType)
enum class EDZWeatherType : uint8 { Clear, Fog, Rain, Thunderstorm, Eclipse };

/** Runtime weather controller, day/night, forest wind, local rain and dangerous tornadoes. */
UCLASS()
class HORRORGAME_API ADZWeatherDirector : public AActor
{
    GENERATED_BODY()
public:
    ADZWeatherDirector();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather") bool bDynamicWeather=true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather") bool bEnableTornadoes=true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather") float FullDayDurationSeconds=1500.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather") float WeatherPeriodSeconds=190.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weather") float TimeOfDayHours=20.0f;
    UFUNCTION(BlueprintPure, Category="Weather") EDZWeatherType GetWeather() const { return CurrentWeather; }
    UFUNCTION(BlueprintPure, Category="Weather") FString GetWeatherName() const;
    UFUNCTION(BlueprintPure, Category="Weather") float GetWindStrength() const { return WindStrength; }
    UFUNCTION(BlueprintPure, Category="Weather") FString GetWeatherStatus() const;
    UFUNCTION(BlueprintCallable, Category="Weather") bool CalmStormByMagic();
    UFUNCTION(BlueprintCallable, Category="Weather|Testing") void DebugNextWeather();
    UFUNCTION(BlueprintCallable, Category="Weather|Testing") void DebugSummonTornado();
private:
    void SetWeather(EDZWeatherType NewWeather);
    void UpdateRain(const FVector& Center, float Intensity);
    void UpdateTownLamps(float Daylight);
    UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> LocalRain;
    UPROPERTY() TObjectPtr<ADirectionalLight> Moon;
    UPROPERTY() TObjectPtr<AExponentialHeightFog> Fog;
    UPROPERTY() TObjectPtr<ADZTornado> ActiveTornado;
    TArray<TWeakObjectPtr<APointLight>> TownLamps;
    EDZWeatherType CurrentWeather=EDZWeatherType::Fog;
    float Elapsed=0.f;
    float CalmedSeconds=0.f;
    float WindStrength=.6f;
    float WindPhase=0.f;
    float LightningRemaining=0.f;
    float LightningCountdown=10.f;
    float RainVisualClock=0.f;
    int32 WeatherIndex=0;
};
