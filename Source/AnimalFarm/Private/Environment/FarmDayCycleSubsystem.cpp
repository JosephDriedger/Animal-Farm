#include "Environment/FarmDayCycleSubsystem.h"

#include "Animals/FarmAnimal.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Core/FarmMenuSubsystem.h"
#include "Engine/DirectionalLight.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Environment/FarmWeatherSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<float> CVarFarmDayLength(
		TEXT("Farm.DayLength"),
		720.0f,
		TEXT("Real seconds one whole farm day (24 hours) takes. Default 720: twelve minutes."));

	TAutoConsoleVariable<int32> CVarFarmAutosave(
		TEXT("Farm.Autosave"),
		1,
		TEXT("1: save the farm at the start of every new day. 0: never autosave."));

	// How high the sun climbs at noon, in degrees.
	constexpr float NoonElevation = 70.0f;
	// The sky light at night, next to its level value, so the farm stays playable in the dark.
	constexpr float NightSkyScale = 0.3f;

	void NextDayCommand(UWorld* World)
	{
		if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(World))
		{
			Cycle->SkipToNextMorning();
		}
		else
		{
			// A world without the cycle (an editor world) still moves its animals on.
			AFarmAnimal::AdvanceDayForAll(World);
		}
	}

	FAutoConsoleCommandWithWorld GFarmNextDayCommand(
		TEXT("Farm.NextDay"),
		TEXT("Skips to the morning of the next day: animals move on a day, troughs refill bowls and the farm autosaves."),
		FConsoleCommandWithWorldDelegate::CreateStatic(&NextDayCommand));

	FAutoConsoleCommandWithWorldAndArgs GFarmSetTimeCommand(
		TEXT("Farm.SetTime"),
		TEXT("Farm.SetTime <hour>: sets the time of day (0-24) without starting a new day."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(World);
			if (!Cycle || Args.IsEmpty()) return;
			Cycle->RestoreTime(Cycle->GetDay(), FCString::Atof(*Args[0]));
		}));
}

UFarmDayCycleSubsystem* UFarmDayCycleSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UFarmDayCycleSubsystem>() : nullptr;
}

float UFarmDayCycleSubsystem::GetDayLengthSeconds()
{
	return FMath::Max(CVarFarmDayLength.GetValueOnGameThread(), 10.0f);
}

bool UFarmDayCycleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UFarmDayCycleSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UFarmDayCycleSubsystem, STATGROUP_Tickables);
}

void UFarmDayCycleSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	FindLights();
	ApplyLighting();
}

void UFarmDayCycleSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* World = GetWorld();
	if (!World || !World->HasBegunPlay()) return;
	Advance(DeltaTime);
}

float UFarmDayCycleSubsystem::SunElevation(float InHours)
{
	// A sine over the whole day: zero at 6 AM and 6 PM, highest at noon, lowest at midnight.
	return NoonElevation * FMath::Sin(2.0f * PI * (InHours - SunriseHour) / 24.0f);
}

float UFarmDayCycleSubsystem::GetDaylight() const
{
	// Fades over dawn and dusk, from the sun a few degrees under the horizon to just over it.
	return FMath::SmoothStep(-6.0f, 8.0f, SunElevation(Hours));
}

FText UFarmDayCycleSubsystem::GetClockText() const
{
	const int32 Minutes = FMath::FloorToInt(Hours * 6.0f) * 10;
	const int32 Hour24 = (Minutes / 60) % 24;
	const int32 Minute = Minutes % 60;
	const int32 Hour12 = Hour24 % 12 == 0 ? 12 : Hour24 % 12;
	return FText::Format(NSLOCTEXT("FarmTime", "Clock", "{0}:{1} {2}"),
		FText::AsNumber(Hour12),
		FText::FromString(FString::Printf(TEXT("%02d"), Minute)),
		Hour24 < 12 ? NSLOCTEXT("FarmTime", "AM", "AM") : NSLOCTEXT("FarmTime", "PM", "PM"));
}

void UFarmDayCycleSubsystem::Advance(float RealSeconds)
{
	if (RealSeconds <= 0.0f) return;
	Hours += RealSeconds * 24.0f / GetDayLengthSeconds();
	// A long hitch could cross more than one midnight; each one is its own day.
	while (Hours >= 24.0f)
	{
		Hours -= 24.0f;
		StartNewDay();
	}
	ApplyLighting();
}

void UFarmDayCycleSubsystem::SkipToNextMorning()
{
	StartNewDay();
	Hours = MorningHour;
	ApplyLighting();
}

void UFarmDayCycleSubsystem::RestoreTime(int32 InDay, float InHours)
{
	Day = FMath::Max(InDay, 1);
	Hours = FMath::Fmod(FMath::Max(InHours, 0.0f), 24.0f);
	ApplyLighting();
}

void UFarmDayCycleSubsystem::StartNewDay()
{
	++Day;
	UWorld* World = GetWorld();
	// The day's weather first, so everything that hears of the new day sees it.
	if (UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(World)) Weather->StartDay(Day);
	AFarmAnimal::AdvanceDayForAll(World);
	OnNewDay.Broadcast(Day);
	Autosave();
}

void UFarmDayCycleSubsystem::Autosave()
{
	if (!bAutosave || CVarFarmAutosave.GetValueOnGameThread() == 0) return;
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	ULocalPlayer* Local = PC ? PC->GetLocalPlayer() : nullptr;
	UFarmMenuSubsystem* Menus = Local ? Local->GetSubsystem<UFarmMenuSubsystem>() : nullptr;
	if (!Menus) return;
	const int32 Slot = Menus->Autosave();
	if (Slot == INDEX_NONE) return;
	LastAutosaveSlot = Slot;
	OnAutosaved.Broadcast(Slot);
}

void UFarmDayCycleSubsystem::FindLights()
{
	UWorld* World = GetWorld();
	if (!World) return;

	// The light the sky atmosphere treats as its sun, or else the first directional light.
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		const UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
		if (!Light) continue;
		if (!Sun.IsValid() || Light->IsUsedAsAtmosphereSunLight()) Sun = *It;
		if (Light->IsUsedAsAtmosphereSunLight()) break;
	}
	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		Sky = *It;
		break;
	}

	if (ADirectionalLight* SunActor = Sun.Get())
	{
		ULightComponent* Light = SunActor->GetLightComponent();
		// The level's light is placed for a fixed sun; it has to move now.
		Light->SetMobility(EComponentMobility::Movable);
		SunBaseIntensity = Light->Intensity;
		SunBaseYaw = SunActor->GetActorRotation().Yaw;
	}
	if (ASkyLight* SkyActor = Sky.Get())
	{
		USkyLightComponent* Light = SkyActor->GetLightComponent();
		if (Light->Mobility == EComponentMobility::Static) Light->SetMobility(EComponentMobility::Stationary);
		SkyBaseIntensity = Light->Intensity;
	}
}

void UFarmDayCycleSubsystem::ApplyLighting()
{
	const float Daylight = GetDaylight();
	// Cloud, rain and snow dim the sun and sky; a storm's lightning lights the sky up.
	const UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(this);
	const float SunWeather = Weather ? Weather->GetSunScale() : 1.0f;
	const float SkyWeather = Weather ? Weather->GetSkyScale() : 1.0f;
	if (ADirectionalLight* SunActor = Sun.Get())
	{
		// East to west over the day, the same way round at night so nothing jumps at midnight.
		const float Yaw = SunBaseYaw - 90.0f + 180.0f * (Hours - SunriseHour) / 12.0f;
		SunActor->GetLightComponent()->SetWorldRotation(FRotator(-SunElevation(Hours), Yaw, 0.0f));
		SunActor->GetLightComponent()->SetIntensity(SunBaseIntensity * Daylight * SunWeather);
	}
	if (ASkyLight* SkyActor = Sky.Get())
	{
		SkyActor->GetLightComponent()->SetIntensity(SkyBaseIntensity * FMath::Lerp(NightSkyScale, 1.0f, Daylight) * SkyWeather);
	}
}
