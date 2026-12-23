#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Placement/FarmPlacement.h"
#include "Placement/FarmPlacementStub.h"
#include "Placement/GridPlacement.h"
#include "Components/BuildModeComponent.h"
#include "Tilemap/TileGrid.h"

// The placement contract (#4), exercised through the stub implementation.

namespace PlacementTests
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

	FBuildOption Option(FName ID)
	{
		FBuildOption Result;
		Result.ID = ID;
		Result.bIsPlot = true;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlacementContractTest, "AnimalFarm.Placement.Contract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlacementContractTest::RunTest(const FString& Parameters)
{
	using namespace PlacementTests;
	FWorldScope Scope;
	TestNull(TEXT("An empty world has no placement system"), FarmPlacement::Find(Scope.World));

	AFarmPlacementStub* Stub = Scope.World->SpawnActor<AFarmPlacementStub>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("The stub spawns"), Stub)) return false;
	Stub->HalfExtent = 10;
	Stub->Overgrown.Add(FIntPoint(5, 5));
	IFarmPlacement* Placement = FarmPlacement::Find(Scope.World);
	TestTrue(TEXT("Find returns the stub"), Placement == static_cast<IFarmPlacement*>(Stub));

	// Cells and world positions.
	TestEqual(TEXT("World to cell"), Placement->WorldToCell(FVector(250.0f, -50.0f, 0.0f)), FIntPoint(2, -1));
	TestEqual(TEXT("Cell to world is the tile centre"), Placement->CellToWorld(FIntPoint(2, -1)), FVector(250.0f, -50.0f, 0.0f));
	TestEqual(TEXT("A footprint's origin round-trips through its centre"),
		FarmPlacement::OriginFor(*Placement, FarmPlacement::FootprintCentre(*Placement, FIntPoint(1, 2), FIntPoint(4, 3)), FIntPoint(4, 3)),
		FIntPoint(1, 2));

	// Tile states and clearing.
	TestEqual(TEXT("Outside the farm"), Placement->GetTileState(FIntPoint(50, 0)), EFarmTileState::None);
	TestEqual(TEXT("Overgrown"), Placement->GetTileState(FIntPoint(5, 5)), EFarmTileState::Overgrown);
	FText Reason;
	TestFalse(TEXT("Can't build on overgrown tiles"), Placement->CanPlace(Option(TEXT("AnimalPen")), FIntPoint(4, 4), FIntPoint(2, 2), Reason));
	TestFalse(TEXT("And the player is told why"), Reason.IsEmpty());
	TestTrue(TEXT("Clearing an overgrown tile"), Placement->ClearTile(FIntPoint(5, 5), nullptr));
	TestFalse(TEXT("Clearing it twice does nothing"), Placement->ClearTile(FIntPoint(5, 5), nullptr));
	TestFalse(TEXT("Can't build past the edge"), Placement->CanPlace(Option(TEXT("AnimalPen")), FIntPoint(9, 0), FIntPoint(4, 4), Reason));

	// Placing a pen sizes it to the footprint and occupies its tiles.
	AActor* Placed = Placement->Place(Option(TEXT("AnimalPen")), FIntPoint(4, 4), FIntPoint(4, 2));
	AAnimalPen* Pen = Cast<AAnimalPen>(Placed);
	if (!TestNotNull(TEXT("Placing a pen spawns one"), Pen)) return false;
	TestEqual(TEXT("The pen covers the footprint"), Pen->HalfSize, FVector2D(200.0, 100.0));
	TestTrue(TEXT("Sits at the footprint's centre"), Pen->GetActorLocation().Equals(FVector(600.0f, 500.0f, 0.0f), 1.0f));
	TestTrue(TEXT("Its tiles are occupied"), Placement->GetOccupant(FIntPoint(7, 5)) == Pen);
	TestNull(TEXT("Its neighbours are not"), Placement->GetOccupant(FIntPoint(8, 5)));
	TestFalse(TEXT("Can't build on top of it"), Placement->CanPlace(Option(TEXT("Farmland")), FIntPoint(7, 5), FIntPoint(2, 2), Reason));
	TestNull(TEXT("An option with nothing to spawn places nothing"), Placement->Place(Option(TEXT("Nothing")), FIntPoint(-5, -5), FIntPoint(1, 1)));

	// Removing frees the tiles.
	TestTrue(TEXT("Removing the pen"), Placement->Remove(Pen));
	TestNull(TEXT("Frees its tiles"), Placement->GetOccupant(FIntPoint(7, 5)));
	TestFalse(TEXT("Removing it again does nothing"), Placement->Remove(Pen));

	Stub->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridPlacementTest, "AnimalFarm.Placement.TileGrid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridPlacementTest::RunTest(const FString& Parameters)
{
	using namespace PlacementTests;
	FWorldScope Scope;
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATileGrid* Grid = Scope.World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	AGridPlacement* Placement = Scope.World->SpawnActor<AGridPlacement>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The grid spawns"), Grid) || !TestNotNull(TEXT("The placement spawns"), Placement)) return false;
	Placement->Grid = Grid;
	for (int32 X = 0; X < 4; ++X)
	{
		for (int32 Y = 0; Y < 4; ++Y) Grid->PlaceTile(FIntPoint(X, Y), PlaceholderTile);
	}
	Grid->PlaceTile(FIntPoint(4, 0), OvergrownTile);

	FBuildOption Farmland;
	Farmland.ID = TEXT("Farmland");
	Farmland.bIsPlot = true;
	FText Reason;
	TestTrue(TEXT("Cleared tiles take a plot"), Placement->CanPlace(Farmland, FIntPoint(0, 0), FIntPoint(2, 2), Reason));
	TestFalse(TEXT("Overgrown tiles don't"), Placement->CanPlace(Farmland, FIntPoint(3, 0), FIntPoint(2, 1), Reason));
	TestFalse(TEXT("Nor tiles off the farm"), Placement->CanPlace(Farmland, FIntPoint(3, 3), FIntPoint(2, 2), Reason));
	TestEqual(TEXT("Overgrown reads as overgrown"), (uint8)Placement->GetTileState(FIntPoint(4, 0)), (uint8)EFarmTileState::Overgrown);

	TestNotNull(TEXT("Farmland is placed"), Placement->Place(Farmland, FIntPoint(0, 0), FIntPoint(2, 2)));
	TestEqual(TEXT("Its tiles become field"), (uint8)Grid->GetTile(FIntPoint(1, 1))->Type, (uint8)FieldTile);
	TestFalse(TEXT("Nothing else fits on it"), Placement->CanPlace(Farmland, FIntPoint(1, 1), FIntPoint(1, 1), Reason));

	FBuildOption Pen;
	Pen.ID = TEXT("AnimalPen");
	Pen.bIsPlot = true;
	AAnimalPen* Placed = Cast<AAnimalPen>(Placement->Place(Pen, FIntPoint(2, 0), FIntPoint(2, 2)));
	TestNotNull(TEXT("A pen spawns on cleared tiles"), Placed);
	TestEqual(TEXT("Its tiles become pasture"), (uint8)Grid->GetTile(FIntPoint(3, 1))->Type, (uint8)PastureTile);
	TestEqual(TEXT("The pen occupies them"), Placement->GetOccupant(FIntPoint(3, 1)), (AActor*)Placed);

	FBuildOption Unknown;
	Unknown.ID = TEXT("WindmillBlueprint");
	TestFalse(TEXT("Buildings with no model yet are refused"), Placement->CanPlace(Unknown, FIntPoint(0, 2), FIntPoint(1, 1), Reason));

	FBuildOption Trough;
	Trough.ID = TEXT("FeedTroughBlueprint");
	TestTrue(TEXT("A feed trough can be placed"), Placement->CanPlace(Trough, FIntPoint(0, 2), FIntPoint(2, 1), Reason));
	FBuildOption Sprinkler;
	Sprinkler.ID = TEXT("SprinklerBlueprint");
	TestTrue(TEXT("A sprinkler can be placed"), Placement->CanPlace(Sprinkler, FIntPoint(0, 2), FIntPoint(1, 1), Reason));
	TestTrue(TEXT("Removing frees the tiles"), Placement->Remove(Placed));
	TestEqual(TEXT("Back to cleared"), (uint8)Grid->GetTile(FIntPoint(3, 1))->Type, (uint8)PlaceholderTile);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlotBordersTest, "AnimalFarm.Placement.PlotBorders",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlotBordersTest::RunTest(const FString& Parameters)
{
	using namespace PlacementTests;
	FWorldScope Scope;
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATileGrid* Grid = Scope.World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	for (int32 X = 0; X < 8; ++X)
	{
		for (int32 Y = 0; Y < 8; ++Y) Grid->PlaceTile(FIntPoint(X, Y), PlaceholderTile);
	}

	TestNotNull(TEXT("A field"), Grid->CreatePlot(FIntPoint(0, 0), FIntPoint(1, 2), Field));
	TestEqual(TEXT("A field gets four edges"), Grid->GetPlotBorderCount(Field), 4);
	TestNotNull(TEXT("A foundation"), Grid->CreatePlot(FIntPoint(4, 0), FIntPoint(5, 1), Building));
	TestEqual(TEXT("So does a foundation"), Grid->GetPlotBorderCount(Building), 4);
	TestNotNull(TEXT("A pasture"), Grid->CreatePlot(FIntPoint(0, 5), FIntPoint(2, 7), Pasture));
	TestEqual(TEXT("A pasture has its pen's fence instead"), Grid->GetPlotBorderCount(Pasture), 0);
	TestNotNull(TEXT("A second field"), Grid->CreatePlot(FIntPoint(2, 0), FIntPoint(3, 1), Field));
	TestEqual(TEXT("Each field has its own edges"), Grid->GetPlotBorderCount(Field), 8);

	TestTrue(TEXT("Move a field"), Grid->MovePlot(FIntPoint(2, 0), FIntPoint(6, 4)));
	TestEqual(TEXT("Its edges move with it"), Grid->GetPlotBorderCount(Field), 8);
	Grid->RemovePlot(FIntPoint(6, 4));
	TestEqual(TEXT("Removing it takes them away"), Grid->GetPlotBorderCount(Field), 4);

	Grid->bShowPlotBorders = false;
	Grid->RefreshPlotBorders();
	TestEqual(TEXT("Borders can be turned off"), Grid->GetPlotBorderCount(Field) + Grid->GetPlotBorderCount(Building), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStartClearingTest, "AnimalFarm.Placement.StartClearing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FStartClearingTest::RunTest(const FString& Parameters)
{
	using namespace PlacementTests;
	FWorldScope Scope;
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATileGrid* Grid = Scope.World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	Grid->Width = 20;
	Grid->Length = 20;
	Grid->StartAreaMin = FIntPoint(-1, -1);
	Grid->StartAreaMax = FIntPoint(1, 1);
	Grid->StartAreaEdgeChance = 0.5f;
	Grid->Clear();

	TestEqual(TEXT("The clearing starts cleared"), (uint8)Grid->GetTile(FIntPoint(0, 0))->Type, (uint8)PlaceholderTile);
	TestEqual(TEXT("All of it"), (uint8)Grid->GetTile(FIntPoint(1, -1))->Type, (uint8)PlaceholderTile);
	TestEqual(TEXT("Far out is overgrown"), (uint8)Grid->GetTile(FIntPoint(6, 6))->Type, (uint8)OvergrownTile);
	TestFalse(TEXT("Corners just outside stay overgrown"), Grid->StartsCleared(FIntPoint(2, 2)));
	TestFalse(TEXT("Two out is never cleared"), Grid->StartsCleared(FIntPoint(3, 0)));

	// The ragged edge is the same every time, and some of it is cleared.
	int32 EdgeCleared = 0;
	for (int32 I = -1; I <= 1; ++I)
	{
		for (const FIntPoint Cell : { FIntPoint(I, -2), FIntPoint(I, 2), FIntPoint(-2, I), FIntPoint(2, I) })
		{
			const bool bCleared = Grid->StartsCleared(Cell);
			TestEqual(TEXT("The edge matches the grid"), Grid->GetTile(Cell)->Type == PlaceholderTile, bCleared);
			EdgeCleared += bCleared ? 1 : 0;
		}
	}
	TestTrue(TEXT("A ragged edge, not a square or nothing"), EdgeCleared > 0 && EdgeCleared < 12);

	Grid->StartAreaMax = FIntPoint(-5, -5);
	TestFalse(TEXT("No clearing when Max is below Min"), Grid->StartsCleared(FIntPoint(0, 0)));

	// A pen the level put down can't be built over.
	Grid->StartAreaMin = FIntPoint(-5, -5);
	Grid->StartAreaMax = FIntPoint(5, 5);
	Grid->Clear();
	AGridPlacement* Placement = Scope.World->SpawnActor<AGridPlacement>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	AAnimalPen* LevelPen = Scope.World->SpawnActor<AAnimalPen>(Grid->GridToWorldPosition(FIntPoint(3, 3)), FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The placement spawns"), Placement) || !TestNotNull(TEXT("The pen spawns"), LevelPen)) return false;
	Placement->Grid = Grid;
	LevelPen->SetHalfSize(FVector2D(Grid->CellSize * 0.5f, Grid->CellSize * 0.5f));
	FText Reason;
	TestFalse(TEXT("Not on the level's pen"), Placement->CanPlace(Option(TEXT("Farmland")), FIntPoint(2, 2), FIntPoint(2, 2), Reason));
	TestTrue(TEXT("But right beside it is fine"), Placement->CanPlace(Option(TEXT("Farmland")), FIntPoint(0, 0), FIntPoint(2, 2), Reason));
	return true;
}

// Loading clears the grid first. That must not remake 10,000 meshes, and must leave nothing behind.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridClearKeepsMeshesTest, "AnimalFarm.Placement.ClearKeepsMeshes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridClearKeepsMeshesTest::RunTest(const FString& Parameters)
{
	using namespace PlacementTests;
	FWorldScope Scope;
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATileGrid* Grid = Scope.World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	Grid->Width = 10;
	Grid->Length = 10;
	Grid->StartAreaMin = FIntPoint(-2, -2);
	Grid->StartAreaMax = FIntPoint(2, 2);
	Grid->StartAreaEdgeChance = 0.0f;
	Grid->Clear();

	// Every tile's mesh and look, by where it lies.
	struct FLook { UStaticMeshComponent* Component; UStaticMesh* Mesh; UMaterialInterface* Material; };
	auto Looks = [Grid]()
	{
		TMap<FIntPoint, FLook> Result;
		TArray<UStaticMeshComponent*> All;
		Grid->GetComponents(All);
		for (UStaticMeshComponent* Each : All)
		{
			if (Each->IsA<UInstancedStaticMeshComponent>()) continue;
			const FVector At = Each->GetRelativeLocation() / Grid->CellSize;
			Result.Add(FIntPoint(FMath::FloorToInt(At.X), FMath::FloorToInt(At.Y)), { Each, Each->GetStaticMesh(), Each->GetMaterial(0) });
		}
		return Result;
	};
	const TMap<FIntPoint, FLook> Fresh = Looks();
	TestEqual(TEXT("One mesh a tile"), Fresh.Num(), 100);

	// A farm in use: a planted field, a building, a cleared tile, a missing one and one off the grid.
	TestNotNull(TEXT("A field"), Grid->CreatePlot(FIntPoint(-2, -2), FIntPoint(-1, -1), Field));
	TestNotNull(TEXT("A foundation"), Grid->CreatePlot(FIntPoint(1, 1), FIntPoint(2, 2), Building));
	TestTrue(TEXT("Something planted"), Grid->PlantAt(FIntPoint(-2, -2), Wheat));
	Grid->PlaceTile(FIntPoint(4, 4), PlaceholderTile);
	Grid->RemoveTile(FIntPoint(-5, -5));
	Grid->PlaceTile(FIntPoint(20, 20), PlaceholderTile);

	Grid->Clear();
	const TMap<FIntPoint, FLook> After = Looks();
	TestEqual(TEXT("One mesh a tile again: no crop or far tile left over"), After.Num(), 100);
	TestNull(TEXT("The tile off the grid is gone"), Grid->GetTile(FIntPoint(20, 20)));
	TestNull(TEXT("The field is gone"), Grid->GetPlot(FIntPoint(-2, -2)));
	int32 Kept = 0;
	int32 Same = 0;
	for (const TPair<FIntPoint, FLook>& Pair : Fresh)
	{
		const FLook* Now = After.Find(Pair.Key);
		if (!Now) continue;
		Kept += Now->Component == Pair.Value.Component ? 1 : 0;
		Same += Now->Mesh == Pair.Value.Mesh && Now->Material == Pair.Value.Material ? 1 : 0;
	}
	TestEqual(TEXT("Every mesh but the removed tile's is kept"), Kept, 99);
	TestEqual(TEXT("Every tile looks new"), Same, 100);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMoveRemoveTest, "AnimalFarm.Placement.MoveAndRemove",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridMoveRemoveTest::RunTest(const FString& Parameters)
{
	using namespace PlacementTests;
	FWorldScope Scope;
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATileGrid* Grid = Scope.World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	AGridPlacement* Placement = Scope.World->SpawnActor<AGridPlacement>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The grid spawns"), Grid) || !TestNotNull(TEXT("The placement spawns"), Placement)) return false;
	Placement->Grid = Grid;
	for (int32 X = 0; X < 8; ++X)
	{
		for (int32 Y = 0; Y < 4; ++Y) Grid->PlaceTile(FIntPoint(X, Y), PlaceholderTile);
	}
	Grid->PlaceTile(FIntPoint(0, 4), OvergrownTile);

	// Farmland with a crop: it moves with its crop, but can't be removed until harvested.
	TestNotNull(TEXT("Farmland is placed"), Placement->Place(Option(TEXT("Farmland")), FIntPoint(0, 0), FIntPoint(2, 2)));
	Grid->GetTile(FIntPoint(1, 1))->PlantType = Wheat;
	Grid->GetTile(FIntPoint(1, 1))->Growth = 0.5f;
	FName ID;
	FIntPoint Origin, Size;
	TestTrue(TEXT("Farmland is found from any of its tiles"), Placement->FindPlaced(FIntPoint(1, 0), ID, Origin, Size));
	TestEqual(TEXT("As farmland"), ID, FName(TEXT("Farmland")));
	TestEqual(TEXT("With its corner"), Origin, FIntPoint(0, 0));
	TestEqual(TEXT("And size"), Size, FIntPoint(2, 2));
	FText Reason;
	TestFalse(TEXT("Crops block removal"), Placement->CanRemoveAt(FIntPoint(0, 0), Reason));
	TestFalse(TEXT("So RemoveAt refuses"), Placement->RemoveAt(FIntPoint(0, 0)));
	TestFalse(TEXT("It can't move onto overgrown tiles"), Placement->CanMove(FIntPoint(0, 0), FIntPoint(0, 3), Reason));
	TestFalse(TEXT("Nor stay where it is"), Placement->CanMove(FIntPoint(0, 0), FIntPoint(0, 0), Reason));
	TestTrue(TEXT("It may overlap its own tiles"), Placement->CanMove(FIntPoint(0, 0), FIntPoint(1, 0), Reason));
	TestTrue(TEXT("Move the farmland"), Placement->Move(FIntPoint(0, 0), FIntPoint(1, 1)));
	TestEqual(TEXT("The crop came along"), (uint8)Grid->GetTile(FIntPoint(2, 2))->PlantType, (uint8)Wheat);
	TestEqual(TEXT("With its growth"), Grid->GetTile(FIntPoint(2, 2))->Growth, 0.5f);
	TestEqual(TEXT("The old corner is cleared"), (uint8)Grid->GetTile(FIntPoint(0, 0))->Type, (uint8)PlaceholderTile);
	TestEqual(TEXT("The new tiles are field"), (uint8)Grid->GetTile(FIntPoint(1, 1))->Type, (uint8)FieldTile);
	Grid->GetTile(FIntPoint(2, 2))->PlantType = NoPlant;
	TestTrue(TEXT("Harvested farmland can be removed"), Placement->RemoveAt(FIntPoint(2, 2)));
	TestFalse(TEXT("And is gone"), Placement->FindPlaced(FIntPoint(2, 2), ID, Origin, Size));

	// A pen moves with its fence; an empty one can be removed.
	AAnimalPen* Pen = Cast<AAnimalPen>(Placement->Place(Option(TEXT("AnimalPen")), FIntPoint(0, 0), FIntPoint(2, 2)));
	if (!TestNotNull(TEXT("A pen spawns"), Pen)) return false;
	const FVector Before = Pen->GetActorLocation();
	TestNotNull(TEXT("A small field beside it"), Placement->Place(Option(TEXT("Farmland")), FIntPoint(3, 0), FIntPoint(1, 1)));
	TestFalse(TEXT("The pen can't move onto another plot"), Placement->CanMove(FIntPoint(0, 0), FIntPoint(2, 0), Reason));
	TestTrue(TEXT("Move the pen"), Placement->Move(FIntPoint(1, 1), FIntPoint(5, 2)));
	TestEqual(TEXT("The pen moved by the offset"), static_cast<double>(Pen->GetActorLocation().X - Before.X), static_cast<double>(Placement->GetCellSize() * 5.0f));
	TestEqual(TEXT("It occupies its new tiles"), Placement->GetOccupant(FIntPoint(6, 3)), (AActor*)Pen);
	TestNull(TEXT("And not its old ones"), Placement->GetOccupant(FIntPoint(0, 0)));
	TestEqual(TEXT("The saved record moved too"), Placement->GetPlacedBuildings()[0].Origin, FIntPoint(5, 2));
	TestTrue(TEXT("An empty pen can be removed"), Placement->RemoveAt(FIntPoint(6, 3)));
	TestEqual(TEXT("Its tiles are free"), (uint8)Grid->GetTile(FIntPoint(6, 3))->Type, (uint8)PlaceholderTile);
	TestFalse(TEXT("Nothing left to remove there"), Placement->CanRemoveAt(FIntPoint(6, 3), Reason));
	return true;
}

#endif
