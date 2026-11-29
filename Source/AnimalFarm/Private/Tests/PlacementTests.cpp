#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Placement/FarmPlacement.h"
#include "Placement/FarmPlacementStub.h"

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

#endif
