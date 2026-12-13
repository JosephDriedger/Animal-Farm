#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Tilemap/TileGrid.h"
#include "Tilemap/TileWildernessComponent.h"

// The wild plants on overgrown tiles: they grow only where the land is wild, the same way each
// time, and go when a tile is cleared.

namespace WildernessTests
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

	// A 4 x 1 strip: three overgrown cells and one cleared, with plants grown on it.
	ATileGrid* MakeGrid(UWorld* World)
	{
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATileGrid* Grid = World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
		if (!Grid) return nullptr;
		for (int32 X = 0; X < 3; ++X) Grid->PlaceTile(FIntPoint(X, 0), OvergrownTile);
		Grid->PlaceTile(FIntPoint(3, 0), PlaceholderTile);
		Grid->Wilderness->BorderDepth = 0.0f;
		Grid->Wilderness->Populate(FIntPoint(0, 0), FIntPoint(3, 0), Grid->CellSize, 50.0f, [Grid](FIntPoint Cell)
		{
			const FTileData* Tile = Grid->GetTile(Cell);
			return Tile && Tile->Type == OvergrownTile;
		});
		return Grid;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildernessGrowsOnWildTest, "AnimalFarm.Wilderness.GrowsOnWildLand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWildernessGrowsOnWildTest::RunTest(const FString& Parameters)
{
	using namespace WildernessTests;
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	UTileWildernessComponent* Wild = Grid->Wilderness;
	if (!TestNotNull(TEXT("The grid has a wilderness"), Wild)) return false;

	TestTrue(TEXT("The plant meshes load"), Wild->Plants.Num() >= 10);
	TestTrue(TEXT("The wilderness is grown"), Wild->IsPopulated());
	for (int32 X = 0; X < 3; ++X)
	{
		// About ten grass clumps alone go on every wild tile.
		TestTrue(FString::Printf(TEXT("Wild tile %d has plants"), X), Wild->GetShownCount(FIntPoint(X, 0)) >= 10);
	}
	TestEqual(TEXT("A cleared tile has none"), Wild->GetShownCount(FIntPoint(3, 0)), 0);
	TestTrue(TEXT("The meshes hold the plants"), Wild->GetInstanceCount() >= Wild->GetShownCount(FIntPoint(0, 0)) * 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildernessClearsTest, "AnimalFarm.Wilderness.ClearingRemovesPlants",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWildernessClearsTest::RunTest(const FString& Parameters)
{
	using namespace WildernessTests;
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	UTileWildernessComponent* Wild = Grid->Wilderness;
	const FIntPoint Cell(1, 0);
	const int32 Before = Wild->GetShownCount(Cell);
	const int32 Instances = Wild->GetInstanceCount();

	Grid->PlaceTile(Cell, PlaceholderTile);
	TestEqual(TEXT("Clearing a tile clears its plants"), Wild->GetShownCount(Cell), 0);
	TestEqual(TEXT("Other tiles keep theirs"), Wild->GetShownCount(FIntPoint(0, 0)) > 0, true);
	TestEqual(TEXT("Hidden plants keep their slots"), Wild->GetInstanceCount(), Instances);

	Grid->PlaceTile(Cell, OvergrownTile);
	TestEqual(TEXT("Wild again, the same plants come back"), Wild->GetShownCount(Cell), Before);

	// A cleared tile that goes wild later grows plants of its own.
	Grid->PlaceTile(FIntPoint(3, 0), OvergrownTile);
	TestTrue(TEXT("Newly wild land grows plants"), Wild->GetShownCount(FIntPoint(3, 0)) >= 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildernessSameEachTimeTest, "AnimalFarm.Wilderness.SameEachTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWildernessSameEachTimeTest::RunTest(const FString& Parameters)
{
	using namespace WildernessTests;
	FWorldScope Scope;
	ATileGrid* First = MakeGrid(Scope.World);
	ATileGrid* Second = MakeGrid(Scope.World);
	if (!TestNotNull(TEXT("The grids spawn"), First) || !TestNotNull(TEXT("The grids spawn"), Second)) return false;
	for (int32 X = 0; X < 3; ++X)
	{
		TestEqual(FString::Printf(TEXT("Tile %d grows the same plants each time"), X),
			First->Wilderness->GetShownCount(FIntPoint(X, 0)), Second->Wilderness->GetShownCount(FIntPoint(X, 0)));
	}

	First->Wilderness->Reset();
	TestFalse(TEXT("Reset pulls the plants up"), First->Wilderness->IsPopulated());
	TestEqual(TEXT("Nothing is left after a reset"), First->Wilderness->GetInstanceCount(), 0);
	return true;
}

#endif
