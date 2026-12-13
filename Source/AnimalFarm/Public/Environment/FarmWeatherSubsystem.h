#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FarmWeatherSubsystem.generated.h"

class AFarmPrecipitation;
class UMaterialParameterCollection;

UENUM(BlueprintType)
enum class EFarmSeason : uint8
{
	Spring,
	Summer,
	Autumn,
	Winter
};

UENUM(BlueprintType)
enum class EFarmWeather : uint8
{
	Sunny,
	Cloudy,
	Rain,
	Storm,
	Snow
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFarmWeatherChanged, EFarmWeather, Weather, EFarmSeason, Season);

// Seasons and weather.
//
// The year has four seasons of Farm.SeasonLength days each (default 7), worked out from the day
// number, so day 1 is the first day of spring. Each morning rolls the day's weather from the
// season's chances: rain or storms water every crop, winter brings snow and stops crops growing,
// summer grows them faster and autumn slower.
//
// It also keeps the look in step: the season tints grass and leaves, trees drop their leaves in
// winter, snow settles on the ground, rain darkens it, the sun dims under cloud, and rain or snow
// falls around the camera.
UCLASS()
class ANIMALFARM_API UFarmWeatherSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UFarmWeatherSubsystem* Get(const UObject* WorldContext);

	// Days in each season: the Farm.SeasonLength console variable.
	static int32 GetSeasonLength();
	static EFarmSeason SeasonOfDay(int32 Day);
	// 1 on a season's first day.
	static int32 DayOfSeason(int32 Day);
	// Which year (from 1) a day falls in.
	static int32 YearOfDay(int32 Day);
	// How fast crops grow in a season: 0 in winter.
	static float SeasonGrowth(EFarmSeason Season);
	// The weather a day gets in a season. The same day always rolls the same weather.
	static EFarmWeather RollWeather(int32 Day, EFarmSeason Season, int32 Seed = 0);

	static FText SeasonName(EFarmSeason Season);
	static FText WeatherName(EFarmWeather Weather);
	// One line for the start of a day about what the season and weather mean for the farm.
	static FText DescribeDay(EFarmSeason Season, EFarmWeather Weather, bool bNewSeason);

	UPROPERTY(BlueprintAssignable, Category = "Weather")
	FOnFarmWeatherChanged OnWeatherChanged;

	UFUNCTION(BlueprintPure, Category = "Weather")
	EFarmSeason GetSeason() const;

	UFUNCTION(BlueprintPure, Category = "Weather")
	EFarmWeather GetWeather() const { return Weather; }

	// Rain and storms water the crops.
	UFUNCTION(BlueprintPure, Category = "Weather")
	bool IsRaining() const { return Weather == EFarmWeather::Rain || Weather == EFarmWeather::Storm; }

	// Growth speed for today's season.
	UFUNCTION(BlueprintPure, Category = "Weather")
	float GetGrowthMultiplier() const { return SeasonGrowth(GetSeason()); }

	// Sun and sky light next to a clear day, for the day cycle's lighting (a storm's lightning
	// flashes show up in the sky scale).
	float GetSunScale() const;
	float GetSkyScale() const;

	// Called by the day cycle at the start of each day, before anything else hears of it.
	void StartDay(int32 Day);
	// Sets today's weather (Farm.SetWeather, loading a save).
	UFUNCTION(BlueprintCallable, Category = "Weather")
	void SetWeather(EFarmWeather NewWeather);

	// Brings the look straight to the current season and weather instead of easing into it.
	void SnapVisuals();

	// Off: no rain or snow is drawn and no material values change. Tests leave it off.
	bool bVisuals = true;

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	EFarmWeather Weather = EFarmWeather::Sunny;
	int32 Seed = 0;

	// Eased look values, so a change of season or weather doesn't snap.
	FLinearColor Tint = FLinearColor::White;
	float Snow = 0.0f;
	float Wetness = 0.0f;
	float LeafDrop = 0.0f;
	float Overcast = 0.0f;
	// Lightning in a storm: seconds to the next flash, and how bright the current one still is.
	float NextFlash = 8.0f;
	float Flash = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollection> Collection;

	TWeakObjectPtr<AFarmPrecipitation> Precipitation;

	void UpdateVisuals(float DeltaTime, bool bSnap);
	void UpdatePrecipitation();
};
