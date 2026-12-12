#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FarmDayCycleSubsystem.generated.h"

class ADirectionalLight;
class ASkyLight;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFarmNewDay, int32, Day);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFarmAutosaved, int32, SlotIndex);

// The day/night cycle (#37). Keeps the day number and the time of day, moves the level's sun
// across the sky and dims the sky light at night, and starts each new day at midnight.
//
// A new day (#36, #41): every animal moves on a day (fed days count towards growing up), then
// OnNewDay fires for anything else that works per day, then the farm autosaves.
//
// The time only moves while the game runs: the menus pause it along with everything else.
UCLASS()
class ANIMALFARM_API UFarmDayCycleSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// The sun rises at 6 AM and sets at 6 PM.
	static constexpr float SunriseHour = 6.0f;

	// The hour a new game starts at, and the hour Farm.NextDay skips to: an hour after
	// sunrise, so the day starts in full light.
	static constexpr float MorningHour = 7.0f;

	static UFarmDayCycleSubsystem* Get(const UObject* WorldContext);

	// Real seconds one whole day (24 hours) takes: the Farm.DayLength console variable.
	static float GetDayLengthSeconds();

	// Fired at the start of every new day, after the animals have moved on a day and before
	// the autosave.
	UPROPERTY(BlueprintAssignable, Category = "Time")
	FOnFarmNewDay OnNewDay;

	// Fired after the end-of-day autosave wrote a slot.
	UPROPERTY(BlueprintAssignable, Category = "Time")
	FOnFarmAutosaved OnAutosaved;

	UFUNCTION(BlueprintPure, Category = "Time")
	int32 GetDay() const { return Day; }

	// Hours since midnight, 0 to 24.
	UFUNCTION(BlueprintPure, Category = "Time")
	float GetTimeOfDay() const { return Hours; }

	// How light it is outside: 1 in full day, 0 at night, in between at dawn and dusk.
	UFUNCTION(BlueprintPure, Category = "Time")
	float GetDaylight() const;

	UFUNCTION(BlueprintPure, Category = "Time")
	bool IsNight() const { return GetDaylight() < 0.5f; }

	// "7:40 AM", to the nearest ten minutes so the clock does not flicker.
	UFUNCTION(BlueprintPure, Category = "Time")
	FText GetClockText() const;

	// Moves the clock on by RealSeconds of play, starting a new day when it passes midnight.
	// Tick calls this; tests call it directly.
	void Advance(float RealSeconds);

	// Skips to the morning of the next day, starting it the same as midnight would.
	UFUNCTION(BlueprintCallable, Category = "Time")
	void SkipToNextMorning();

	// Puts the clock back where a save left it, without starting a day or autosaving.
	void RestoreTime(int32 InDay, float InHours);

	// Off: a new day does not autosave. Tests turn it off; Farm.Autosave 0 does the same.
	bool bAutosave = true;

	// The slot the last autosave wrote, or INDEX_NONE.
	int32 GetLastAutosaveSlot() const { return LastAutosaveSlot; }

	// Sun angle above the horizon in degrees for a time of day: up from 6 AM to 6 PM, highest
	// at noon, below the horizon at night. Exposed for tests.
	static float SunElevation(float InHours);

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	int32 Day = 1;
	float Hours = MorningHour;
	int32 LastAutosaveSlot = INDEX_NONE;

	TWeakObjectPtr<ADirectionalLight> Sun;
	TWeakObjectPtr<ASkyLight> Sky;
	float SunBaseIntensity = 0.0f;
	float SunBaseYaw = 0.0f;
	float SkyBaseIntensity = 0.0f;

	void StartNewDay();
	void Autosave();
	void FindLights();
	void ApplyLighting();
};
