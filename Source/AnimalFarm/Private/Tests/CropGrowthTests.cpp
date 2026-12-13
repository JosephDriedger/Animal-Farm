#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Data/CropGrowthData.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Tilemap/TileGrid.h"

// Crop growth (#35) driven by the growth table (#6). The grid lives in a bare game world that
// never begins play, so it holds only the tiles each test places.

namespace CropGrowthTests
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

	// Wheat in two 10-second stages, and a watering that lasts 15 seconds.
	UDataTable* MakeTable()
	{
		UDataTable* Table = NewObject<UDataTable>();
		Table->RowStruct = FCropGrowthRow::StaticStruct();
		FCropGrowthRow Row;
		Row.StageSeconds = { 10.0f, 10.0f };
		Row.WaterSeconds = 15.0f;
		Table->AddRow(TEXT("Wheat"), Row);
		return Table;
	}

	ATileGrid* MakeGrid(UWorld* World, UDataTable* Table)
	{
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATileGrid* Grid = World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
		if (!Grid) return nullptr;
		Grid->CropGrowthTable = Table;
		Grid->PlaceTile(FIntPoint(0, 0), PlaceholderTile);
		Grid->CreatePlot(FIntPoint(0, 0), FIntPoint(0, 0), Field);
		return Grid;
	}

	int32 CountMeshes(const AActor* Actor)
	{
		TArray<UStaticMeshComponent*> Meshes;
		Actor->GetComponents<UStaticMeshComponent>(Meshes);
		return Meshes.Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCropGrowthStagesTest, "AnimalFarm.Crops.Growth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCropGrowthStagesTest::RunTest(const FString& Parameters)
{
	using namespace CropGrowthTests;
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World, MakeTable());
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	const FIntPoint Cell(0, 0);

	TestEqual(TEXT("Nothing planted reads as no stage"), Grid->GetCropStage(Cell), -1);
	const int32 MeshesBefore = CountMeshes(Grid);
	TestTrue(TEXT("Wheat plants in the field"), Grid->PlantAt(Cell, Wheat));
	TestEqual(TEXT("A new crop is at stage 0"), Grid->GetCropStage(Cell), 0);
	TestEqual(TEXT("Planting shows a crop mesh"), CountMeshes(Grid), MeshesBefore + 1);

	// Dry crops wait.
	Grid->UpdateTiles(5.0f);
	TestEqual(TEXT("Without water nothing grows"), Grid->GetTile(Cell)->Growth, 0.0f);

	TestTrue(TEXT("Watering works"), Grid->WaterAt(Cell));
	TestEqual(TEXT("The water lasts the row's time"), Grid->GetTile(Cell)->WaterRemaining, 15.0f);
	TestEqual(TEXT("The water is recorded"), Grid->GetTile(Cell)->WaterReceived, 15.0f);

	Grid->UpdateTiles(5.0f);
	TestEqual(TEXT("Watered growth advances"), Grid->GetTile(Cell)->Growth, 0.25f);
	TestEqual(TEXT("Still the first stage"), Grid->GetCropStage(Cell), 0);
	Grid->UpdateTiles(6.0f);
	TestEqual(TEXT("Past the first stage's time"), Grid->GetCropStage(Cell), 1);

	// Only the water left counts, then growth pauses without killing the crop.
	Grid->UpdateTiles(10.0f);
	TestEqual(TEXT("Growth stops when the water runs out"), Grid->GetTile(Cell)->Growth, 0.75f);
	TestFalse(TEXT("The crop is dry"), Grid->GetTile(Cell)->bWatered);
	Grid->UpdateTiles(100.0f);
	TestEqual(TEXT("A dry crop waits"), Grid->GetTile(Cell)->Growth, 0.75f);
	TestTrue(TEXT("A dry crop is still there"), Grid->GetTile(Cell)->PlantType == Wheat);
	TestFalse(TEXT("It cannot be picked yet"), Grid->IsCropRipe(Cell));
	TestEqual(TEXT("Nothing is harvested from an unripe crop"), static_cast<int32>(Grid->HarvestAt(Cell)), static_cast<int32>(NoPlant));

	// Top-ups replace the water left rather than adding to it.
	TestTrue(TEXT("Watering again works"), Grid->WaterAt(Cell));
	Grid->UpdateTiles(3.0f);
	TestTrue(TEXT("Topping up works"), Grid->WaterAt(Cell));
	TestEqual(TEXT("A top-up refills to the row's time"), Grid->GetTile(Cell)->WaterRemaining, 15.0f);
	TestEqual(TEXT("Only the water added is recorded"), Grid->GetTile(Cell)->WaterReceived, 33.0f);

	Grid->UpdateTiles(5.0f);
	TestTrue(TEXT("The crop ripens"), Grid->IsCropRipe(Cell));
	TestEqual(TEXT("A ripe crop is past the last stage"), Grid->GetCropStage(Cell), 2);
	TestFalse(TEXT("A ripe crop takes no water"), Grid->WaterAt(Cell));

	TestEqual(TEXT("A ripe crop harvests"), static_cast<int32>(Grid->HarvestAt(Cell)), static_cast<int32>(Wheat));
	TestEqual(TEXT("The tile is empty again"), Grid->GetCropStage(Cell), -1);
	TestEqual(TEXT("The crop mesh is gone"), CountMeshes(Grid), MeshesBefore);

	Grid->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCropGrowthSpeedAndSaveTest, "AnimalFarm.Crops.SpeedAndSave",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCropGrowthSpeedAndSaveTest::RunTest(const FString& Parameters)
{
	using namespace CropGrowthTests;
	FWorldScope Scope;
	UDataTable* Table = MakeTable();
	ATileGrid* Grid = MakeGrid(Scope.World, Table);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	const FIntPoint Cell(0, 0);

	Grid->PlantAt(Cell, Wheat);
	Grid->WaterAt(Cell);
	Grid->GrowthSpeed = 2.0f;
	Grid->UpdateTiles(2.5f);
	TestEqual(TEXT("Double speed grows twice as fast"), Grid->GetTile(Cell)->Growth, 0.25f);
	TestEqual(TEXT("And uses water twice as fast"), Grid->GetTile(Cell)->WaterRemaining, 10.0f);
	Grid->GrowthSpeed = 0.0f;
	Grid->UpdateTiles(10.0f);
	TestEqual(TEXT("Zero speed stops growth"), Grid->GetTile(Cell)->Growth, 0.25f);

	// Growth and water survive a save.
	const FTileGridSaveData Saved = Grid->SaveTileGrid();
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATileGrid* Loaded = Scope.World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("A second grid spawns"), Loaded)) return false;
	Loaded->CropGrowthTable = Table;
	Loaded->LoadTileGrid(Saved);
	const FTileData* Tile = Loaded->GetTile(Cell);
	if (TestNotNull(TEXT("The crop tile loads"), Tile))
	{
		TestTrue(TEXT("The crop loads"), Tile->PlantType == Wheat);
		TestEqual(TEXT("Its growth loads"), Tile->Growth, 0.25f);
		TestEqual(TEXT("Its water loads"), Tile->WaterRemaining, 10.0f);
	}
	TestEqual(TEXT("The loaded crop keeps its stage"), Loaded->GetCropStage(Cell), 0);

	// A crop with no growth row waits instead of failing.
	Grid->GrowthSpeed = 1.0f;
	Grid->CropGrowthTable = nullptr;
	Grid->UpdateTiles(100.0f);
	TestEqual(TEXT("Without growth data the crop waits"), Grid->GetTile(Cell)->Growth, 0.25f);

	Grid->Destroy();
	Loaded->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCropDemoGrowthTest, "AnimalFarm.Crops.DemoGrowth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCropDemoGrowthTest::RunTest(const FString& Parameters)
{
	using namespace CropGrowthTests;
	IConsoleVariable* Demo = IConsoleManager::Get().FindConsoleVariable(TEXT("Farm.DemoGrowth"));
	if (!TestNotNull(TEXT("The demo switch exists"), Demo)) return false;
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World, MakeTable());
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	const FIntPoint Cell(0, 0);
	Grid->PlantAt(Cell, Wheat);
	Grid->WaterAt(Cell);

	// Ten times faster: the 20 watered seconds pass in 2, on one 15-second watering.
	Demo->Set(10.0f, ECVF_SetByCode);
	Grid->UpdateTiles(2.0f);
	Demo->Set(1.0f, ECVF_SetByCode);
	TestTrue(TEXT("One watering ripens the crop"), Grid->IsCropRipe(Cell));
	TestEqual(TEXT("Only real time's water is used"), Grid->GetTile(Cell)->WaterRemaining, 13.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCropGrowthDataTest, "AnimalFarm.Crops.Data",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCropGrowthDataTest::RunTest(const FString& Parameters)
{
	using namespace CropGrowthTests;
	const UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/_Main/Data/DT_CropGrowth.DT_CropGrowth"));
	if (!TestNotNull(TEXT("DT_CropGrowth exists"), Table)) return false;
	TestTrue(TEXT("It holds growth rows"), Table->GetRowStruct() == FCropGrowthRow::StaticStruct());

	for (const TCHAR* Name : { TEXT("Wheat"), TEXT("Carrots"), TEXT("Potatoes") })
	{
		const FCropGrowthRow* Row = Table->FindRow<FCropGrowthRow>(Name, TEXT("CropGrowthTests"), false);
		if (!TestNotNull(FString::Printf(TEXT("%s has a row"), Name), Row)) continue;
		TestTrue(FString::Printf(TEXT("%s has stages"), Name), Row->StageSeconds.Num() > 0);
		TestTrue(FString::Printf(TEXT("%s takes time to grow"), Name), Row->TotalSeconds() > 0.0f);
		TestTrue(FString::Printf(TEXT("%s's water lasts"), Name), Row->WaterSeconds > 0.0f);
		TestTrue(FString::Printf(TEXT("%s ripens on one watering"), Name), Row->WaterSeconds >= Row->TotalSeconds());
	}

	const ATileGrid* Defaults = GetDefault<ATileGrid>();
	TestTrue(TEXT("The grid uses DT_CropGrowth by default"), Defaults->CropGrowthTable == Table);
	TestNotNull(TEXT("The grid has a placeholder crop mesh"), Defaults->CropPlaceholderMesh.Get());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAllCropsTest, "AnimalFarm.Crops.AllCrops",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAllCropsTest::RunTest(const FString& Parameters)
{
	using namespace CropGrowthTests;
	UItemCatalog* Catalog = LoadObject<UItemCatalog>(nullptr, TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	UDataTable* Growth = LoadObject<UDataTable>(nullptr, TEXT("/Game/_Main/Data/DT_CropGrowth.DT_CropGrowth"));
	if (!TestNotNull(TEXT("The item catalog loads"), Catalog) || !TestNotNull(TEXT("The growth table loads"), Growth)) return false;

	struct FCrop { const TCHAR* Seed; EPlantType Plant; const TCHAR* Crop; };
	const FCrop Crops[] = { { TEXT("WheatSeed"), Wheat, TEXT("Wheat") }, { TEXT("CarrotSeed"), Carrots, TEXT("Carrot") },
		{ TEXT("PotatoSeed"), Potatoes, TEXT("Potato") } };
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World, Growth);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	const FIntPoint Cell(0, 0);

	for (const FCrop& Crop : Crops)
	{
		const FString Name = Crop.Crop;
		UItemDataAsset* Seed = Catalog->FindItem(Crop.Seed);
		UItemDataAsset* Harvest = Catalog->FindItem(Crop.Crop);
		if (!TestNotNull(*(Name + TEXT(" seeds are an item")), Seed) || !TestNotNull(*(Name + TEXT(" is an item")), Harvest)) continue;
		TestEqual(*(Name + TEXT(" seeds are seeds")), Seed->GetItemData().ItemType, EItemType::Seed);
		TestEqual(*(Name + TEXT(" is a crop")), Harvest->GetItemData().ItemType, EItemType::Crop);
		TestNotNull(*(Name + TEXT(" seeds have an icon")), Seed->GetItemData().Icon.LoadSynchronous());
		TestNotNull(*(Name + TEXT(" has an icon")), Harvest->GetItemData().Icon.LoadSynchronous());
		TestTrue(*(Name + TEXT(" sells for more than its seeds cost")), Harvest->GetItemData().SellPrice > Seed->GetItemData().BuyPrice);
		TestEqual(*(Name + TEXT(" seeds plant it")), static_cast<int32>(ATileGrid::PlantForSeed(Crop.Seed)), static_cast<int32>(Crop.Plant));
		TestEqual(*(Name + TEXT(" harvests into its item")), ATileGrid::CropItemFor(Crop.Plant), FName(Crop.Crop));

		// Planted, watered and grown with the shipped table, it ripens and harvests.
		if (!TestTrue(*(Name + TEXT(" plants")), Grid->PlantAt(Cell, Crop.Plant))) continue;
		for (int32 Step = 0; Step < 600 && !Grid->IsCropRipe(Cell); ++Step)
		{
			Grid->WaterAt(Cell);
			Grid->UpdateTiles(1.0f);
		}
		TestTrue(*(Name + TEXT(" ripens")), Grid->IsCropRipe(Cell));
		TestEqual(*(Name + TEXT(" harvests")), static_cast<int32>(Grid->HarvestAt(Cell)), static_cast<int32>(Crop.Plant));
	}
	TestEqual(TEXT("Unknown seeds plant nothing"), static_cast<int32>(ATileGrid::PlantForSeed(TEXT("Hoe"))), static_cast<int32>(NoPlant));
	Grid->Destroy();
	return true;
}

#endif
