#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Buildings/Warehouse.h"
#include "Components/BuildModeComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Placement/GridPlacement.h"
#include "Tilemap/TileGrid.h"

// Buildings that let the farm grow past its first barn: the warehouse, shipping cart and mill.

namespace ExpansionBuildingTests
{
	struct FFarmWorld
	{
		UWorld* World = nullptr;
		ATileGrid* Grid = nullptr;
		AGridPlacement* Placement = nullptr;

		// A cleared Size.X by Size.Y patch with placement on it.
		explicit FFarmWorld(FIntPoint Size)
		{
			UWorld::InitializationValues Values;
			Values.AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			FActorSpawnParameters Spawn;
			Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Grid = World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
			Placement = World->SpawnActor<AGridPlacement>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
			if (!Grid || !Placement) return;
			Placement->Grid = Grid;
			for (int32 X = 0; X < Size.X; ++X)
			{
				for (int32 Y = 0; Y < Size.Y; ++Y) Grid->PlaceTile(FIntPoint(X, Y), PlaceholderTile);
			}
		}

		~FFarmWorld()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	};

	// The build option as build mode offers it once the blueprint is held.
	FBuildOption OfferedBuilding(FName ID)
	{
		UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
		FBuildOption Option = Build->FindOption(ID);
		Option.Size = Build->BuildingFootprints.FindRef(ID);
		return Option;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarehouseTest, "AnimalFarm.Buildings.Warehouse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWarehouseTest::RunTest(const FString& Parameters)
{
	using namespace ExpansionBuildingTests;
	const FBuildOption Warehouse = OfferedBuilding(TEXT("WarehouseBlueprint"));
	TestEqual(TEXT("A 5 x 4 footprint"), Warehouse.Size, FIntPoint(5, 4));
	TestFalse(TEXT("It's a building, not a plot"), Warehouse.bIsPlot);
	TestEqual(TEXT("Named from its blueprint"), Warehouse.DisplayName.ToString(), FString(TEXT("Warehouse")));

	// Sold in the shop, later and dearer than the barn.
	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	UItemDataAsset* Blueprint = Build->ItemCatalog ? Build->ItemCatalog->FindItem(TEXT("WarehouseBlueprint")) : nullptr;
	UItemDataAsset* BarnBlueprint = Build->ItemCatalog ? Build->ItemCatalog->FindItem(TEXT("BarnBlueprint")) : nullptr;
	if (!TestNotNull(TEXT("In the item catalog"), Blueprint) || !TestNotNull(TEXT("Barn in the catalog"), BarnBlueprint)) return false;
	const FItemData Data = Blueprint->GetItemData();
	TestEqual(TEXT("A building blueprint"), Data.ItemType, EItemType::BuildingBlueprint);
	TestNotNull(TEXT("Has an icon"), Data.Icon.LoadSynchronous());
	TestTrue(TEXT("Costs more than the barn"), Data.BuyPrice > BarnBlueprint->GetItemData().BuyPrice);
	TestTrue(TEXT("Unlocks after the barn"), Data.UnlockMoneyEarned > BarnBlueprint->GetItemData().UnlockMoneyEarned);
	const FBuildCost Cost = Build->GetCostFor(TEXT("WarehouseBlueprint"), Warehouse.Size);
	TestTrue(TEXT("Costs more materials than the barn"), Cost.Wood + Cost.Stone > Build->GetCostFor(TEXT("BarnBlueprint"), FIntPoint(4, 3)).Wood
		+ Build->GetCostFor(TEXT("BarnBlueprint"), FIntPoint(4, 3)).Stone);

	// Placed, it's a warehouse with twice a barn's storage, and crates on its deck.
	FFarmWorld Farm(FIntPoint(8, 8));
	if (!TestNotNull(TEXT("The farm spawns"), Farm.Placement)) return false;
	FText Reason;
	TestTrue(TEXT("Fits on cleared land"), Farm.Placement->CanPlace(Warehouse, FIntPoint(1, 1), Warehouse.Size, Reason));
	AWarehouse* Placed = Cast<AWarehouse>(Farm.Placement->Place(Warehouse, FIntPoint(1, 1), Warehouse.Size));
	if (!TestNotNull(TEXT("A warehouse spawns"), Placed)) return false;
	TestEqual(TEXT("Twice a barn's storage"), Placed->Storage->GetCapacity(), 60);
	TestEqual(TEXT("Its storage is named"), Placed->Storage->StorageName.ToString(), FString(TEXT("Warehouse")));
	TestTrue(TEXT("Crates are stacked on it"), Placed->GetCrateCount() > 6);
	TestEqual(TEXT("It takes all its tiles"), Farm.Placement->GetOccupant(FIntPoint(5, 4)), (AActor*)Placed);
	TestFalse(TEXT("Nothing else fits on it"), Farm.Placement->CanPlace(Warehouse, FIntPoint(2, 2), Warehouse.Size, Reason));
	const FBox Bounds = Placed->GetComponentsBoundingBox(true);
	const float Cell = Farm.Placement->GetCellSize();
	TestTrue(TEXT("It stays inside its footprint"), Bounds.GetSize().X <= 5 * Cell + 1.0f && Bounds.GetSize().Y <= 4 * Cell + 1.0f);
	return true;
}

#endif
