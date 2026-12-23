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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildernessKeepsToTileTest, "AnimalFarm.Wilderness.KeepsToItsTile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWildernessKeepsToTileTest::RunTest(const FString& Parameters)
{
	using namespace WildernessTests;
	FWorldScope Scope;
	ATileGrid* Grid = MakeGrid(Scope.World);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	// The size of the main level's tiles, and enough of them to grow the rare big plants too.
	const float Size = 320.0f;
	const int32 Across = 40;
	UTileWildernessComponent* Wild = Grid->Wilderness;
	Wild->Populate(FIntPoint(0, 0), FIntPoint(Across - 1, Across - 1), Size, 0.0f, [](FIntPoint) { return true; });

	int32 Checked = 0;
	int32 Strays = 0;
	double Furthest = 0.0;
	for (int32 X = 0; X < Across; ++X)
	{
		for (int32 Y = 0; Y < Across; ++Y)
		{
			const FVector2D Low(X * Size, Y * Size);
			const FVector2D High = Low + FVector2D(Size, Size);
			for (const FBox2D& Plant : Wild->GetFootprints(FIntPoint(X, Y)))
			{
				++Checked;
				const double Over = FMath::Max(FMath::Max(Low.X - Plant.Min.X, Low.Y - Plant.Min.Y),
					FMath::Max(Plant.Max.X - High.X, Plant.Max.Y - High.Y));
				Furthest = FMath::Max(Furthest, Over);
				// Only a mesh longer than a tile may poke out, and then evenly on both sides.
				const FVector2D Extent = Plant.GetExtent();
				if (Over > 1.0 && FMath::Max(Extent.X, Extent.Y) * 2.0 <= Size) ++Strays;
			}
		}
	}
	TestTrue(TEXT("There are plants to check"), Checked > Across * Across * 10);
	TestEqual(TEXT("Every plant that fits its tile stays on it"), Strays, 0);
	TestTrue(FString::Printf(TEXT("The longest logs and rocks poke out by little (%.0f cm)"), Furthest), Furthest < 60.0);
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
