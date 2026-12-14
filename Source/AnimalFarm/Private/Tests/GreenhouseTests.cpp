#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Buildings/FarmGreenhouse.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/BuildModeComponent.h"
#include "Data/CropGrowthData.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "Environment/FarmWeatherSubsystem.h"
#include "Placement/GridPlacement.h"
#include "Tilemap/TileGrid.h"

// Hardy crops through winter and the greenhouse. A bare game world that never begins play.

namespace GreenhouseTests
{
	struct FWorldScope
	{
		UWorld* World;
		FWorldScope()
		{
			UWorld::InitializationValues Values;
			Values.AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		}
		~FWorldScope()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	};

	// Wheat rests in winter; carrots keep growing at 0.3. Both one 10-second stage.
	UDataTable* MakeTable()
	{
		UDataTable* Table = NewObject<UDataTable>();
		Table->RowStruct = FCropGrowthRow::StaticStruct();
		FCropGrowthRow Row;
		Row.StageSeconds = { 10.0f };
		Row.WaterSeconds = 100.0f;
		Table->AddRow(TEXT("Wheat"), Row);
		Row.WinterGrowth = 0.3f;
		Table->AddRow(TEXT("Carrots"), Row);
		return Table;
	}

	ATileGrid* MakeGrid(UWorld* World, int32 Width)
	{
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATileGrid* Grid = World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
		if (!Grid) return nullptr;
		Grid->CropGrowthTable = MakeTable();
		for (int32 X = 0; X < Width; ++X)
		{
			for (int32 Y = 0; Y < 4; ++Y) Grid->PlaceTile(FIntPoint(X, Y), PlaceholderTile);
		}
		return Grid;
	}

	// Puts the farm on a day of the given season, sunny.
	void GoToSeason(UWorld* World, EFarmSeason Season)
	{
		const int32 Day = static_cast<int32>(Season) * UFarmWeatherSubsystem::GetSeasonLength() + 2;
		UFarmDayCycleSubsystem::Get(World)->RestoreTime(Day, 9.0f);
		UFarmWeatherSubsystem::Get(World)->SetWeather(EFarmWeather::Sunny);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmHardyCropsTest, "AnimalFarm.Greenhouse.HardyCrops",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmHardyCropsTest::RunTest(const FString& Parameters)
{
	using namespace GreenhouseTests;
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World, 2);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	Grid->CreatePlot(FIntPoint(0, 0), FIntPoint(1, 0), Field);
	const FIntPoint WheatCell(0, 0), CarrotCell(1, 0);
	Grid->PlantAt(WheatCell, Wheat);
	Grid->PlantAt(CarrotCell, Carrots);
	Grid->WaterAt(WheatCell);
	Grid->WaterAt(CarrotCell);

	GoToSeason(Scope.World, EFarmSeason::Winter);
	Grid->UpdateTiles(5.0f);
	TestEqual(TEXT("Wheat rests outdoors in winter"), Grid->GetTile(WheatCell)->Growth, 0.0f);
	TestEqual(TEXT("and keeps its water"), Grid->GetTile(WheatCell)->WaterRemaining, 100.0f);
	TestEqual(TEXT("Carrots are hardy: they grow at their winter speed"), Grid->GetTile(CarrotCell)->Growth, 0.15f, 0.001f);
	TestEqual(TEXT("using water as usual"), Grid->GetTile(CarrotCell)->WaterRemaining, 95.0f, 0.001f);
	TestEqual(TEXT("The grid reports each crop's speed"), Grid->GetCropGrowthSpeed(CarrotCell), 0.3f, 0.001f);

	// Their winter speed only matters in winter.
	GoToSeason(Scope.World, EFarmSeason::Summer);
	Grid->UpdateTiles(1.0f);
	TestEqual(TEXT("In summer both grow at summer's speed"), Grid->GetCropGrowthSpeed(WheatCell), 1.25f);
	TestEqual(TEXT("carrots too"), Grid->GetCropGrowthSpeed(CarrotCell), 1.25f);

	// The shipped table: carrots and potatoes are hardy, wheat isn't.
	ATileGrid* Shipped = Scope.World->SpawnActor<ATileGrid>();
	if (TestNotNull(TEXT("A grid with the shipped table"), Shipped) && TestNotNull(TEXT("has a growth table"), Shipped->CropGrowthTable.Get()))
	{
		const FCropGrowthRow* ShippedWheat = Shipped->FindCropGrowth(Wheat);
		const FCropGrowthRow* ShippedCarrots = Shipped->FindCropGrowth(Carrots);
		const FCropGrowthRow* ShippedPotatoes = Shipped->FindCropGrowth(Potatoes);
		if (ShippedWheat && ShippedCarrots && ShippedPotatoes)
		{
			TestEqual(TEXT("Wheat rests in winter"), ShippedWheat->WinterGrowth, 0.0f);
			TestTrue(TEXT("Carrots grow slowly in winter"), ShippedCarrots->WinterGrowth > 0.0f && ShippedCarrots->WinterGrowth < 0.5f);
			TestTrue(TEXT("Potatoes grow slowly in winter"), ShippedPotatoes->WinterGrowth > 0.0f && ShippedPotatoes->WinterGrowth < 0.5f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmGreenhouseGrowthTest, "AnimalFarm.Greenhouse.Growth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmGreenhouseGrowthTest::RunTest(const FString& Parameters)
{
	using namespace GreenhouseTests;
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World, 2);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	// One field under glass, one outdoors beside it.
	FPlotData* Glass = Grid->CreatePlot(FIntPoint(0, 0), FIntPoint(0, 0), Field);
	Grid->CreatePlot(FIntPoint(1, 0), FIntPoint(1, 0), Field);
	if (!TestNotNull(TEXT("The plot is made"), Glass)) return false;
	Grid->SetUnderGlass(FIntPoint(0, 0), true);
	const FIntPoint Inside(0, 0), Outside(1, 0);
	TestTrue(TEXT("The greenhouse plot is under glass"), Grid->IsUnderGlass(Inside));
	TestFalse(TEXT("its neighbour isn't"), Grid->IsUnderGlass(Outside));
	Grid->PlantAt(Inside, Wheat);
	Grid->PlantAt(Outside, Wheat);

	// Rain waters the field outside but not the one under glass.
	GoToSeason(Scope.World, EFarmSeason::Spring);
	UFarmWeatherSubsystem::Get(Scope.World)->SetWeather(EFarmWeather::Rain);
	Grid->UpdateTiles(1.0f);
	TestTrue(TEXT("Rain waters the crop outside"), Grid->GetTile(Outside)->bWatered);
	TestFalse(TEXT("but not under glass"), Grid->GetTile(Inside)->bWatered);
	TestEqual(TEXT("which stays dry and waits"), Grid->GetTile(Inside)->Growth, 0.0f);

	// Winter: the greenhouse crop grows at spring's pace, the outdoor wheat rests.
	Grid->WaterAt(Inside);
	GoToSeason(Scope.World, EFarmSeason::Winter);
	const float OutsideBefore = Grid->GetTile(Outside)->Growth;
	Grid->UpdateTiles(2.0f);
	TestEqual(TEXT("Under glass, wheat grows all winter"), Grid->GetTile(Inside)->Growth, 0.2f, 0.001f);
	TestEqual(TEXT("Outside it rests"), Grid->GetTile(Outside)->Growth, OutsideBefore);
	TestEqual(TEXT("A greenhouse is spring all winter"), Grid->GetCropGrowthSpeed(Inside), 1.0f);

	// Summer is still summer under glass.
	GoToSeason(Scope.World, EFarmSeason::Summer);
	Grid->UpdateTiles(1.0f);
	TestEqual(TEXT("and summer still grows faster"), Grid->GetCropGrowthSpeed(Inside), 1.25f);

	// The glass is kept with the plot when it's saved and loaded.
	const FTileGridSaveData Saved = Grid->SaveTileGrid();
	ATileGrid* Loaded = MakeGrid(Scope.World, 2);
	Loaded->LoadTileGrid(Saved);
	TestTrue(TEXT("A loaded greenhouse plot is still under glass"), Loaded->IsUnderGlass(Inside));
	TestFalse(TEXT("and the field beside it isn't"), Loaded->IsUnderGlass(Outside));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmGreenhousePlacementTest, "AnimalFarm.Greenhouse.Placement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmGreenhousePlacementTest::RunTest(const FString& Parameters)
{
	using namespace GreenhouseTests;
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World, 10);
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGridPlacement* Placement = Scope.World->SpawnActor<AGridPlacement>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The grid spawns"), Grid) || !TestNotNull(TEXT("The placement spawns"), Placement)) return false;
	Placement->Grid = Grid;

	UBuildModeComponent* BuildMode = NewObject<UBuildModeComponent>();
	TestEqual(TEXT("A greenhouse is 4 by 3 tiles"), BuildMode->BuildingFootprints.FindRef(TEXT("GreenhouseBlueprint")), FIntPoint(4, 3));

	FBuildOption Option;
	Option.ID = TEXT("GreenhouseBlueprint");
	FText Reason;
	TestTrue(TEXT("A greenhouse fits on cleared ground"), Placement->CanPlace(Option, FIntPoint(0, 0), FIntPoint(4, 3), Reason));
	AFarmGreenhouse* House = Cast<AFarmGreenhouse>(Placement->Place(Option, FIntPoint(0, 0), FIntPoint(4, 3)));
	if (!TestNotNull(TEXT("Placing one spawns a greenhouse"), House)) return false;
	TestTrue(TEXT("with its glass"), House->GetPaneCount() > 0);
	TArray<UInstancedStaticMeshComponent*> Parts;
	House->GetComponents<UInstancedStaticMeshComponent>(Parts);
	for (const UInstancedStaticMeshComponent* Part : Parts)
	{
		TestEqual(TEXT("Its walls stop the player and farmhands"), Part->GetCollisionResponseToChannel(ECC_Pawn), ECR_Block);
		TestEqual(TEXT("but not the camera"), Part->GetCollisionResponseToChannel(ECC_Camera), ECR_Ignore);
		TestTrue(TEXT("and the navmesh goes round them, in by the door"), Part->CanEverAffectNavigation());
	}
	const FBox Shelter = House->GetShelter();
	TestTrue(TEXT("Its roof shelters the middle of the floor"), Shelter.IsInsideOrOn(Placement->CellToWorld(FIntPoint(2, 1)) + FVector(0.0f, 0.0f, 50.0f)));
	TestFalse(TEXT("but not the ground beside it"), Shelter.IsInsideOrOn(Placement->CellToWorld(FIntPoint(6, 1)) + FVector(0.0f, 0.0f, 50.0f)));
	TestEqual(TEXT("Its floor is farmland"), (uint8)Grid->GetTile(FIntPoint(2, 1))->Type, (uint8)FieldTile);
	TestTrue(TEXT("under glass"), Grid->IsUnderGlass(FIntPoint(3, 2)));
	TestFalse(TEXT("but not past its walls"), Grid->IsUnderGlass(FIntPoint(4, 2)));
	TestTrue(TEXT("Seeds go in"), Grid->PlantAt(FIntPoint(1, 1), Carrots));

	TestFalse(TEXT("It can't be taken down with crops inside"), Placement->CanRemoveAt(FIntPoint(1, 1), Reason));
	TestTrue(TEXT("but it can be moved"), Placement->Move(FIntPoint(1, 1), FIntPoint(5, 0)));
	TestTrue(TEXT("The crop comes along"), Grid->GetTile(FIntPoint(6, 1))->PlantType == Carrots);
	TestTrue(TEXT("still under glass"), Grid->IsUnderGlass(FIntPoint(6, 1)));
	TestFalse(TEXT("and the old spot isn't"), Grid->IsUnderGlass(FIntPoint(1, 1)));
	TestEqual(TEXT("The house moves with it"), Placement->GetOccupant(FIntPoint(6, 1)), (AActor*)House);

	Grid->GetTile(FIntPoint(6, 1))->Growth = 1.0f;
	Grid->HarvestAt(FIntPoint(6, 1));
	TestTrue(TEXT("Once harvested it can be taken down"), Placement->RemoveAt(FIntPoint(6, 1)));
	TestFalse(TEXT("leaving no glass behind"), Grid->IsUnderGlass(FIntPoint(6, 1)));
	TestEqual(TEXT("and cleared ground"), (uint8)Grid->GetTile(FIntPoint(6, 1))->Type, (uint8)PlaceholderTile);
	return true;
}

#endif
