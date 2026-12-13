#include "Environment/FarmWeatherSubsystem.h"

#include "Engine/World.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "Environment/FarmPrecipitation.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

namespace FarmWeather
{
	TAutoConsoleVariable<int32> CVarSeasonLength(
		TEXT("Farm.SeasonLength"),
		7,
		TEXT("Days in each season (spring, summer, autumn, winter). Default 7: a 28-day year."));

	const TCHAR* CollectionPath = TEXT("/Game/_Main/Environment/Weather/MPC_FarmWeather.MPC_FarmWeather");

	// Chances out of 100 for sunny, cloudy, rain, storm and snow.
	struct FChances { int32 Sunny, Cloudy, Rain, Storm, Snow; };

	FChances ChancesFor(EFarmSeason Season)
	{
		switch (Season)
		{
		case EFarmSeason::Summer: return { 65, 15, 12, 8, 0 };
		case EFarmSeason::Autumn: return { 35, 30, 28, 7, 0 };
		case EFarmSeason::Winter: return { 30, 30, 0, 0, 40 };
		default:                  return { 45, 25, 25, 5, 0 };
		}
	}

	// Grass and leaf colour, next to their own.
	FLinearColor TintFor(EFarmSeason Season)
	{
		switch (Season)
		{
		case EFarmSeason::Summer: return FLinearColor(1.06f, 1.0f, 0.78f);
		case EFarmSeason::Autumn: return FLinearColor(1.2f, 0.9f, 0.6f);
		case EFarmSeason::Winter: return FLinearColor(0.82f, 0.74f, 0.62f);
		default:                  return FLinearColor(1.0f, 1.04f, 0.95f);
		}
	}

	float OvercastFor(EFarmWeather Weather)
	{
		switch (Weather)
		{
		case EFarmWeather::Cloudy: return 0.45f;
		case EFarmWeather::Rain:   return 0.7f;
		case EFarmWeather::Storm:  return 0.85f;
		case EFarmWeather::Snow:   return 0.55f;
		default:                   return 0.0f;
		}
	}

	bool ParseWeather(const FString& Name, EFarmWeather& Out)
	{
		const UEnum* Enum = StaticEnum<EFarmWeather>();
		const int64 Value = Enum ? Enum->GetValueByNameString(Name) : INDEX_NONE;
		if (Value == INDEX_NONE) return false;
		Out = static_cast<EFarmWeather>(Value);
		return true;
	}

	FAutoConsoleCommandWithWorldAndArgs GSetWeatherCommand(
		TEXT("Farm.SetWeather"),
		TEXT("Farm.SetWeather <Sunny|Cloudy|Rain|Storm|Snow>: changes today's weather."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(World);
			EFarmWeather Wanted;
			if (Weather && Args.Num() > 0 && ParseWeather(Args[0], Wanted)) Weather->SetWeather(Wanted);
		}));

	FAutoConsoleCommandWithWorldAndArgs GSetDayCommand(
		TEXT("Farm.SetDay"),
		TEXT("Farm.SetDay <day>: jumps to a day (and so a season) without starting it, rolling its weather."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(World);
			if (!Cycle || Args.IsEmpty()) return;
			Cycle->RestoreTime(FCString::Atoi(*Args[0]), Cycle->GetTimeOfDay());
			if (UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(World))
			{
				Weather->StartDay(Cycle->GetDay());
				Weather->SnapVisuals();
			}
		}));
}

UFarmWeatherSubsystem* UFarmWeatherSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UFarmWeatherSubsystem>() : nullptr;
}

bool UFarmWeatherSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UFarmWeatherSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UFarmWeatherSubsystem, STATGROUP_Tickables);
}

int32 UFarmWeatherSubsystem::GetSeasonLength()
{
	return FMath::Max(FarmWeather::CVarSeasonLength.GetValueOnGameThread(), 1);
}

EFarmSeason UFarmWeatherSubsystem::SeasonOfDay(int32 Day)
{
	const int32 Index = (FMath::Max(Day, 1) - 1) / GetSeasonLength();
	return static_cast<EFarmSeason>(Index % 4);
}

int32 UFarmWeatherSubsystem::DayOfSeason(int32 Day)
{
	return (FMath::Max(Day, 1) - 1) % GetSeasonLength() + 1;
}

int32 UFarmWeatherSubsystem::YearOfDay(int32 Day)
{
	return (FMath::Max(Day, 1) - 1) / (GetSeasonLength() * 4) + 1;
}

float UFarmWeatherSubsystem::SeasonGrowth(EFarmSeason Season)
{
	switch (Season)
	{
	case EFarmSeason::Summer: return 1.25f;
	case EFarmSeason::Autumn: return 0.75f;
	case EFarmSeason::Winter: return 0.0f;
	default:                  return 1.0f;
	}
}

EFarmWeather UFarmWeatherSubsystem::RollWeather(int32 Day, EFarmSeason Season, int32 InSeed)
{
	// The first morning is always clear, so a new farm starts in sunshine.
	if (Day <= 1) return EFarmWeather::Sunny;
	FRandomStream Stream(static_cast<int32>(HashCombine(GetTypeHash(Day * 7919), GetTypeHash(InSeed))));
	const FarmWeather::FChances Chances = FarmWeather::ChancesFor(Season);
	int32 Roll = Stream.RandRange(0, 99);
	if ((Roll -= Chances.Sunny) < 0) return EFarmWeather::Sunny;
	if ((Roll -= Chances.Cloudy) < 0) return EFarmWeather::Cloudy;
	if ((Roll -= Chances.Rain) < 0) return EFarmWeather::Rain;
	if ((Roll -= Chances.Storm) < 0) return EFarmWeather::Storm;
	return Chances.Snow > 0 ? EFarmWeather::Snow : EFarmWeather::Sunny;
}

FText UFarmWeatherSubsystem::SeasonName(EFarmSeason Season)
{
	switch (Season)
	{
	case EFarmSeason::Summer: return NSLOCTEXT("Weather", "Summer", "Summer");
	case EFarmSeason::Autumn: return NSLOCTEXT("Weather", "Autumn", "Autumn");
	case EFarmSeason::Winter: return NSLOCTEXT("Weather", "Winter", "Winter");
	default:                  return NSLOCTEXT("Weather", "Spring", "Spring");
	}
}

FText UFarmWeatherSubsystem::WeatherName(EFarmWeather InWeather)
{
	switch (InWeather)
	{
	case EFarmWeather::Cloudy: return NSLOCTEXT("Weather", "Cloudy", "Cloudy");
	case EFarmWeather::Rain:   return NSLOCTEXT("Weather", "Rain", "Rain");
	case EFarmWeather::Storm:  return NSLOCTEXT("Weather", "Storm", "Storm");
	case EFarmWeather::Snow:   return NSLOCTEXT("Weather", "Snow", "Snow");
	default:                   return NSLOCTEXT("Weather", "Sunny", "Sunny");
	}
}

FText UFarmWeatherSubsystem::DescribeDay(EFarmSeason Season, EFarmWeather InWeather, bool bNewSeason)
{
	if (bNewSeason)
	{
		switch (Season)
		{
		case EFarmSeason::Summer: return NSLOCTEXT("Weather", "SummerStarts", "Summer is here: crops grow faster");
		case EFarmSeason::Autumn: return NSLOCTEXT("Weather", "AutumnStarts", "Autumn is here: crops slow down before winter");
		case EFarmSeason::Winter: return NSLOCTEXT("Weather", "WinterStarts", "Winter is here: too cold for crops to grow until spring");
		default:                  return NSLOCTEXT("Weather", "SpringStarts", "Spring is here: crops grow again");
		}
	}
	switch (InWeather)
	{
	case EFarmWeather::Rain:  return NSLOCTEXT("Weather", "RainDay", "Rain today: the crops water themselves");
	case EFarmWeather::Storm: return NSLOCTEXT("Weather", "StormDay", "A storm today: the crops water themselves");
	case EFarmWeather::Snow:  return NSLOCTEXT("Weather", "SnowDay", "Snow today");
	case EFarmWeather::Cloudy: return NSLOCTEXT("Weather", "CloudyDay", "A cloudy day on the farm");
	default:                  return NSLOCTEXT("Weather", "SunnyDay", "A sunny day on the farm");
	}
}

EFarmSeason UFarmWeatherSubsystem::GetSeason() const
{
	const UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this);
	return SeasonOfDay(Cycle ? Cycle->GetDay() : 1);
}

float UFarmWeatherSubsystem::GetSunScale() const
{
	return FMath::Lerp(1.0f, 0.15f, Overcast);
}

float UFarmWeatherSubsystem::GetSkyScale() const
{
	return FMath::Lerp(1.0f, 0.6f, Overcast) + Flash * 3.0f;
}

void UFarmWeatherSubsystem::StartDay(int32 Day)
{
	SetWeather(RollWeather(Day, SeasonOfDay(Day), Seed));
}

void UFarmWeatherSubsystem::SetWeather(EFarmWeather NewWeather)
{
	Weather = NewWeather;
	UpdatePrecipitation();
	OnWeatherChanged.Broadcast(Weather, GetSeason());
}

void UFarmWeatherSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!bVisuals) return;
	Collection = LoadObject<UMaterialParameterCollection>(nullptr, FarmWeather::CollectionPath);
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Precipitation = InWorld.SpawnActor<AFarmPrecipitation>(AFarmPrecipitation::StaticClass(), FTransform::Identity, Spawn);
	UpdatePrecipitation();
	SnapVisuals();
}

void UFarmWeatherSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* World = GetWorld();
	if (!World || !World->HasBegunPlay() || World->IsPaused()) return;
	UpdateVisuals(DeltaTime, false);
}

void UFarmWeatherSubsystem::SnapVisuals()
{
	UpdateVisuals(0.0f, true);
}

void UFarmWeatherSubsystem::UpdatePrecipitation()
{
	AFarmPrecipitation* Drops = Precipitation.Get();
	if (!Drops) return;
	switch (Weather)
	{
	case EFarmWeather::Rain:  Drops->SetKind(EFarmPrecipitationKind::Rain); break;
	case EFarmWeather::Storm: Drops->SetKind(EFarmPrecipitationKind::Storm); break;
	case EFarmWeather::Snow:  Drops->SetKind(EFarmPrecipitationKind::Snow); break;
	default:                  Drops->SetKind(EFarmPrecipitationKind::None); break;
	}
}

void UFarmWeatherSubsystem::UpdateVisuals(float DeltaTime, bool bSnap)
{
	const EFarmSeason Season = GetSeason();
	const bool bWinter = Season == EFarmSeason::Winter;
	const FLinearColor TintTarget = FarmWeather::TintFor(Season);
	// Winter keeps some snow on the ground; a snowy day covers it.
	const float SnowTarget = Weather == EFarmWeather::Snow ? 1.0f : (bWinter ? 0.55f : 0.0f);
	const float LeafTarget = bWinter ? 1.0f : (Season == EFarmSeason::Autumn ? 0.3f : 0.0f);
	const float WetTarget = IsRaining() ? 1.0f : 0.0f;
	const float OvercastTarget = FarmWeather::OvercastFor(Weather);

	if (bSnap)
	{
		Tint = TintTarget;
		Snow = SnowTarget;
		LeafDrop = LeafTarget;
		Wetness = WetTarget;
		Overcast = OvercastTarget;
	}
	else
	{
		// The season eases in over a few seconds; ground soaks in about a minute and dries
		// over five, snow settles over half a minute.
		Tint = FMath::Lerp(Tint, TintTarget, FMath::Clamp(DeltaTime * 0.5f, 0.0f, 1.0f));
		LeafDrop = FMath::FInterpConstantTo(LeafDrop, LeafTarget, DeltaTime, 0.2f);
		Snow = FMath::FInterpConstantTo(Snow, SnowTarget, DeltaTime, 1.0f / 30.0f);
		Wetness = FMath::FInterpConstantTo(Wetness, WetTarget, DeltaTime, WetTarget > Wetness ? 1.0f / 60.0f : 1.0f / 300.0f);
		Overcast = FMath::FInterpConstantTo(Overcast, OvercastTarget, DeltaTime, 0.1f);
	}

	// Lightning: a flash now and then in a storm, fading in a moment.
	Flash = FMath::Max(Flash - DeltaTime * 6.0f, 0.0f);
	if (Weather == EFarmWeather::Storm && DeltaTime > 0.0f)
	{
		NextFlash -= DeltaTime;
		if (NextFlash <= 0.0f)
		{
			Flash = 1.0f;
			NextFlash = FMath::FRandRange(6.0f, 16.0f);
		}
	}

	if (!bVisuals) return;
	if (AFarmPrecipitation* Drops = Precipitation.Get()) Drops->SetOvercast(Overcast, Flash);
	UWorld* World = GetWorld();
	if (!World || !Collection) return;
	UKismetMaterialLibrary::SetVectorParameterValue(World, Collection, TEXT("SeasonTint"), Tint);
	UKismetMaterialLibrary::SetScalarParameterValue(World, Collection, TEXT("Snow"), Snow);
	UKismetMaterialLibrary::SetScalarParameterValue(World, Collection, TEXT("Wetness"), Wetness);
	UKismetMaterialLibrary::SetScalarParameterValue(World, Collection, TEXT("LeafDrop"), LeafDrop);
}
