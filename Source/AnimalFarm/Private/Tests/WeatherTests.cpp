#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Data/CropGrowthData.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "Environment/FarmWeatherSubsystem.h"
#include "Tilemap/TileGrid.h"

// Seasons and weather: the calendar, the daily roll, and what they do to crops. Run in a bare
// game world that never begins play, so nothing is drawn.

namespace WeatherTests
{
	struct FWorldScope
	{
		UWorld* World;
		FWorldScope()
		{
			UWorld::InitializationValues Values;
			Values.AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		}
		~FWorldScope()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	};

	// Wheat in one 10-second stage, watered for 15 seconds at a time.
	ATileGrid* MakeGrid(UWorld* World)
	{
		UDataTable* Table = NewObject<UDataTable>();
		Table->RowStruct = FCropGrowthRow::StaticStruct();
		FCropGrowthRow Row;
		Row.StageSeconds = { 10.0f };
		Row.WaterSeconds = 15.0f;
		Table->AddRow(TEXT("Wheat"), Row);

		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATileGrid* Grid = World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
		if (!Grid) return nullptr;
		Grid->CropGrowthTable = Table;
		Grid->PlaceTile(FIntPoint(0, 0), PlaceholderTile);
		Grid->CreatePlot(FIntPoint(0, 0), FIntPoint(0, 0), Field);
		Grid->PlantAt(FIntPoint(0, 0), Wheat);
		return Grid;
	}

	// Puts the day cycle on a day without starting it, and rolls that day's weather.
	void GoToDay(UWorld* World, int32 Day)
	{
		UFarmDayCycleSubsystem::Get(World)->RestoreTime(Day, 9.0f);
		UFarmWeatherSubsystem::Get(World)->StartDay(Day);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSeasonCalendarTest, "AnimalFarm.Weather.Calendar",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmSeasonCalendarTest::RunTest(const FString& Parameters)
{
	const int32 Length = UFarmWeatherSubsystem::GetSeasonLength();
	TestEqual(TEXT("Seasons are a week long by default"), Length, 7);
	TestEqual(TEXT("Day 1 is spring"), UFarmWeatherSubsystem::SeasonOfDay(1), EFarmSeason::Spring);
	TestEqual(TEXT("and the first day of it"), UFarmWeatherSubsystem::DayOfSeason(1), 1);
	TestEqual(TEXT("The last day of spring"), UFarmWeatherSubsystem::SeasonOfDay(Length), EFarmSeason::Spring);
	TestEqual(TEXT("is its seventh"), UFarmWeatherSubsystem::DayOfSeason(Length), Length);
	TestEqual(TEXT("Then summer"), UFarmWeatherSubsystem::SeasonOfDay(Length + 1), EFarmSeason::Summer);
	TestEqual(TEXT("starting again from 1"), UFarmWeatherSubsystem::DayOfSeason(Length + 1), 1);
	TestEqual(TEXT("Autumn"), UFarmWeatherSubsystem::SeasonOfDay(2 * Length + 1), EFarmSeason::Autumn);
	TestEqual(TEXT("Winter"), UFarmWeatherSubsystem::SeasonOfDay(3 * Length + 1), EFarmSeason::Winter);
	TestEqual(TEXT("and spring comes round again"), UFarmWeatherSubsystem::SeasonOfDay(4 * Length + 1), EFarmSeason::Spring);
	TestEqual(TEXT("in year 2"), UFarmWeatherSubsystem::YearOfDay(4 * Length + 1), 2);
	TestEqual(TEXT("Day 1 is year 1"), UFarmWeatherSubsystem::YearOfDay(1), 1);

	TestTrue(TEXT("Summer grows fastest"), UFarmWeatherSubsystem::SeasonGrowth(EFarmSeason::Summer) > UFarmWeatherSubsystem::SeasonGrowth(EFarmSeason::Spring));
	TestTrue(TEXT("Autumn slower than spring"), UFarmWeatherSubsystem::SeasonGrowth(EFarmSeason::Autumn) < UFarmWeatherSubsystem::SeasonGrowth(EFarmSeason::Spring));
	TestEqual(TEXT("Nothing grows in winter"), UFarmWeatherSubsystem::SeasonGrowth(EFarmSeason::Winter), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmWeatherRollTest, "AnimalFarm.Weather.Roll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmWeatherRollTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("A new farm starts in sunshine"), UFarmWeatherSubsystem::RollWeather(1, EFarmSeason::Spring), EFarmWeather::Sunny);
	TestEqual(TEXT("The same day always rolls the same weather"),
		UFarmWeatherSubsystem::RollWeather(12, EFarmSeason::Summer), UFarmWeatherSubsystem::RollWeather(12, EFarmSeason::Summer));

	TMap<EFarmWeather, int32> Spring, Winter, Summer;
	for (int32 Day = 2; Day < 2002; ++Day)
	{
		Spring.FindOrAdd(UFarmWeatherSubsystem::RollWeather(Day, EFarmSeason::Spring))++;
		Summer.FindOrAdd(UFarmWeatherSubsystem::RollWeather(Day, EFarmSeason::Summer))++;
		Winter.FindOrAdd(UFarmWeatherSubsystem::RollWeather(Day, EFarmSeason::Winter))++;
	}
	TestFalse(TEXT("It never rains in winter"), Winter.Contains(EFarmWeather::Rain) || Winter.Contains(EFarmWeather::Storm));
	TestTrue(TEXT("but it snows"), Winter.FindRef(EFarmWeather::Snow) > 500);
	TestFalse(TEXT("It never snows outside winter"), Spring.Contains(EFarmWeather::Snow) || Summer.Contains(EFarmWeather::Snow));
	// Spring: 25% rain and 5% storms, so about 600 wet days in 2000.
	const int32 WetSpring = Spring.FindRef(EFarmWeather::Rain) + Spring.FindRef(EFarmWeather::Storm);
	TestTrue(FString::Printf(TEXT("Spring has its share of rain (%d of 2000)"), WetSpring), WetSpring > 450 && WetSpring < 750);
	TestTrue(TEXT("Summer is mostly sunny"), Summer.FindRef(EFarmWeather::Sunny) > 1100);
	TestTrue(TEXT("Storms happen"), Spring.FindRef(EFarmWeather::Storm) > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmWeatherDayStartTest, "AnimalFarm.Weather.DayStart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmWeatherDayStartTest::RunTest(const FString& Parameters)
{
	using namespace WeatherTests;
	FWorldScope Scope;
	UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(Scope.World);
	UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(Scope.World);
	if (!TestNotNull(TEXT("Game worlds have weather"), Weather) || !Cycle) return false;
	Cycle->bAutosave = false;
	TestEqual(TEXT("The first day is sunny"), Weather->GetWeather(), EFarmWeather::Sunny);
	TestEqual(TEXT("in spring"), Weather->GetSeason(), EFarmSeason::Spring);


	// Each new morning rolls that day's weather.
	for (int32 Step = 0; Step < 30; ++Step)
	{
		Cycle->SkipToNextMorning();
		const int32 Day = Cycle->GetDay();
		const EFarmWeather Expected = UFarmWeatherSubsystem::RollWeather(Day, UFarmWeatherSubsystem::SeasonOfDay(Day));
		if (!TestEqual(FString::Printf(TEXT("Day %d has its rolled weather"), Day), Weather->GetWeather(), Expected)) break;
	}
	TestEqual(TEXT("Day 31 is spring again, in year 2"), Weather->GetSeason(), EFarmSeason::Spring);

	Weather->SetWeather(EFarmWeather::Storm);
	TestTrue(TEXT("Storms count as rain"), Weather->IsRaining());
	Weather->SnapVisuals();
	TestTrue(TEXT("Once the sky catches up, a storm darkens the sun"), Weather->GetSunScale() < 0.5f);
	Weather->SetWeather(EFarmWeather::Sunny);
	Weather->SnapVisuals();
	TestEqual(TEXT("and a clear day doesn't"), Weather->GetSunScale(), 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmWeatherCropsTest, "AnimalFarm.Weather.Crops",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmWeatherCropsTest::RunTest(const FString& Parameters)
{
	using namespace WeatherTests;
	FWorldScope Scope;
	UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(Scope.World);
	ATileGrid* Grid = MakeGrid(Scope.World);
	if (!Weather || !TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	UFarmDayCycleSubsystem::Get(Scope.World)->bAutosave = false;
	const FIntPoint Cell(0, 0);
	const int32 Length = UFarmWeatherSubsystem::GetSeasonLength();

	// Spring, sunny: a dry crop waits.
	Grid->UpdateTiles(2.0f);
	TestEqual(TEXT("A dry crop doesn't grow"), Grid->GetTile(Cell)->Growth, 0.0f);

	// Rain waters it, and it grows at spring's speed.
	Weather->SetWeather(EFarmWeather::Rain);
	Grid->UpdateTiles(2.0f);
	TestTrue(TEXT("Rain waters the crop"), Grid->GetTile(Cell)->bWatered);
	TestEqual(TEXT("and it grows at spring's pace"), Grid->GetTile(Cell)->Growth, 0.2f, 0.001f);
	TestEqual(TEXT("Rain keeps it topped up"), Grid->GetTile(Cell)->WaterRemaining, 13.0f, 0.001f);

	// Summer: faster.
	Weather->SetWeather(EFarmWeather::Sunny);
	GoToDay(Scope.World, Length + 2);
	Weather->SetWeather(EFarmWeather::Sunny);
	Grid->UpdateTiles(2.0f);
	TestEqual(TEXT("Summer grows a quarter faster"), Grid->GetTile(Cell)->Growth, 0.2f + 0.25f, 0.001f);
	TestEqual(TEXT("The grid reports the season's speed"), Grid->GetSeasonGrowth(), 1.25f);

	// Winter: the crop keeps its water and waits for spring.
	GoToDay(Scope.World, 3 * Length + 2);
	const float WaterBefore = Grid->GetTile(Cell)->WaterRemaining;
	const float GrowthBefore = Grid->GetTile(Cell)->Growth;
	Grid->UpdateTiles(5.0f);
	TestEqual(TEXT("Nothing grows in winter"), Grid->GetTile(Cell)->Growth, GrowthBefore);
	TestEqual(TEXT("and the crop keeps its water"), Grid->GetTile(Cell)->WaterRemaining, WaterBefore);
	TestTrue(TEXT("Watering still works in winter"), Grid->WaterAt(Cell));

	// Spring again.
	GoToDay(Scope.World, 4 * Length + 2);
	Weather->SetWeather(EFarmWeather::Sunny);
	Grid->UpdateTiles(1.0f);
	TestTrue(TEXT("Crops grow again in spring"), Grid->GetTile(Cell)->Growth > GrowthBefore);
	return true;
}

#endif
