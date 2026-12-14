#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Buildings/FarmDecoration.h"
#include "Buildings/FarmRoad.h"
#include "Buildings/Mill.h"
#include "Components/BuildModeComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Interactable/StorageContainer.h"
#include "Placement/GridPlacement.h"
#include "Tilemap/TileGrid.h"

// Finished building models, roads and decorations. A bare game world that never begins play.

namespace FarmBuildingsTests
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

	// A cleared grid 12 by 6 with placement over it.
	AGridPlacement* MakePlacement(UWorld* World, ATileGrid*& OutGrid)
	{
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		OutGrid = World->SpawnActor<ATileGrid>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
		AGridPlacement* Placement = World->SpawnActor<AGridPlacement>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
		if (!OutGrid || !Placement) return nullptr;
		for (int32 X = 0; X < 12; ++X)
		{
			for (int32 Y = 0; Y < 6; ++Y) OutGrid->PlaceTile(FIntPoint(X, Y), PlaceholderTile);
		}
		Placement->Grid = OutGrid;
		return Placement;
	}

	TArray<UStaticMeshComponent*> ModelParts(const AActor* Actor)
	{
		TArray<UStaticMeshComponent*> Parts;
		Actor->GetComponents<UStaticMeshComponent>(Parts);
		Parts.RemoveAll([](const UStaticMeshComponent* Part) { return !Part->GetName().StartsWith(TEXT("ModelPart")); });
		return Parts;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmBuildingModelsTest, "AnimalFarm.FarmBuildings.Models",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmBuildingModelsTest::RunTest(const FString& Parameters)
{
	using namespace FarmBuildingsTests;
	FWorldScope Scope;
	ATileGrid* Grid = nullptr;
	AGridPlacement* Placement = MakePlacement(Scope.World, Grid);
	if (!TestNotNull(TEXT("The grid and placement spawn"), Placement)) return false;
	for (const TCHAR* ID : { TEXT("BarnBlueprint"), TEXT("WarehouseBlueprint"), TEXT("MillBlueprint"), TEXT("ShippingCartBlueprint") })
	{
		TestTrue(*FString::Printf(TEXT("%s has a finished model"), ID), Placement->Models.Contains(ID) && Placement->Models[ID].IsValid());
	}

	FBuildOption Barn;
	Barn.ID = TEXT("BarnBlueprint");
	AActor* Placed = Placement->Place(Barn, FIntPoint(0, 0), FIntPoint(4, 3));
	if (!TestNotNull(TEXT("A barn is placed"), Cast<AStorageContainer>(Placed))) return false;
	const TArray<UStaticMeshComponent*> Parts = ModelParts(Placed);
	TestEqual(TEXT("in its model: the barn, two doors and two windows"), Parts.Num(), 5);
	TestFalse(TEXT("The crate it used to be is hidden"), Cast<AStorageContainer>(Placed)->Mesh->IsVisible());
	TestEqual(TEXT("and no longer collides"), Cast<AStorageContainer>(Placed)->Mesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	for (const UStaticMeshComponent* Part : Parts)
	{
		TestEqual(TEXT("The model stops the player"), Part->GetCollisionResponseToChannel(ECC_Pawn), ECR_Block);
		TestEqual(TEXT("but not the camera"), Part->GetCollisionResponseToChannel(ECC_Camera), ECR_Ignore);
		TestEqual(TEXT("and the interact check finds it"), Part->GetCollisionObjectType(), ECC_WorldStatic);
	}

	// It stands inside its footprint, on the ground.
	FBox Bounds(ForceInit);
	for (const UStaticMeshComponent* Part : Parts) Bounds += Part->Bounds.GetBox();
	const FVector Low = Placement->CellToWorld(FIntPoint(0, 0)) - FVector(Placement->GetCellSize() * 0.5f);
	const FVector High = Placement->CellToWorld(FIntPoint(3, 2)) + FVector(Placement->GetCellSize() * 0.5f);
	TestTrue(TEXT("The barn fits its 4 by 3 footprint"), Bounds.Min.X >= Low.X - 1.0f && Bounds.Min.Y >= Low.Y - 1.0f && Bounds.Max.X <= High.X + 1.0f && Bounds.Max.Y <= High.Y + 1.0f);
	TestTrue(TEXT("and fills most of it"), Bounds.GetSize().X > (High.X - Low.X) * 0.6f || Bounds.GetSize().Y > (High.Y - Low.Y) * 0.6f);
	TestTrue(TEXT("standing on the ground"), FMath::IsNearlyEqual(Bounds.Min.Z, Placed->GetActorLocation().Z, 2.0f));
	TestTrue(TEXT("Its plot has no foundation pad"), Grid->GetPlot(FIntPoint(1, 1)) && Grid->GetPlot(FIntPoint(1, 1))->bNoFoundation);

	// The windmill's blades turn in place of the mill's plank sails.
	FBuildOption MillOption;
	MillOption.ID = TEXT("MillBlueprint");
	AMill* Mill = Cast<AMill>(Placement->Place(MillOption, FIntPoint(6, 0), FIntPoint(2, 2)));
	if (!TestNotNull(TEXT("A mill is placed"), Mill)) return false;
	const TArray<UStaticMeshComponent*> MillParts = ModelParts(Mill);
	if (TestEqual(TEXT("as a windmill with its blades"), MillParts.Num(), 2))
	{
		TestTrue(TEXT("The blades hang from the turning hub"), MillParts[1]->GetAttachParent() != Mill->GetRootComponent());
		TestTrue(TEXT("and stay where the model put them"), MillParts[1]->Bounds.GetBox().Max.Z > MillParts[0]->Bounds.GetBox().GetCenter().Z);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmWorkshopModelsTest, "AnimalFarm.FarmBuildings.Workshops",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmWorkshopModelsTest::RunTest(const FString& Parameters)
{
	using namespace FarmBuildingsTests;
	FWorldScope Scope;
	ATileGrid* Grid = nullptr;
	AGridPlacement* Placement = MakePlacement(Scope.World, Grid);
	if (!TestNotNull(TEXT("The grid and placement spawn"), Placement)) return false;

	struct FCase { const TCHAR* ID; FIntPoint Cell; FIntPoint Size; int32 Parts; };
	const FCase Cases[] = {
		{ TEXT("CheesePressBlueprint"), FIntPoint(0, 0), FIntPoint(1, 1), 1 },
		{ TEXT("SprinklerBlueprint"), FIntPoint(0, 3), FIntPoint(1, 1), 1 },
		{ TEXT("LoomBlueprint"), FIntPoint(2, 0), FIntPoint(2, 1), 3 },
		{ TEXT("FeedTroughBlueprint"), FIntPoint(5, 0), FIntPoint(2, 1), 3 },
		{ TEXT("FarmhandWorkstationBlueprint"), FIntPoint(8, 0), FIntPoint(2, 1), 3 },
	};
	TMap<FName, TArray<UStaticMeshComponent*>> Made;
	for (const FCase& Case : Cases)
	{
		FBuildOption Option;
		Option.ID = Case.ID;
		AActor* Placed = Placement->Place(Option, Case.Cell, Case.Size);
		if (!TestNotNull(*FString::Printf(TEXT("%s is placed"), Case.ID), Placed)) continue;
		const TArray<UStaticMeshComponent*> Parts = ModelParts(Placed);
		TestEqual(*FString::Printf(TEXT("%s wears its model"), Case.ID), Parts.Num(), Case.Parts);
		Made.Add(Case.ID, Parts);

		FBox Bounds(ForceInit);
		for (const UStaticMeshComponent* Part : Parts) Bounds += Part->Bounds.GetBox();
		const FVector Low = Placement->CellToWorld(Case.Cell) - FVector(Placement->GetCellSize() * 0.5f);
		const FVector High = Placement->CellToWorld(Case.Cell + Case.Size - FIntPoint(1, 1)) + FVector(Placement->GetCellSize() * 0.5f);
		TestTrue(*FString::Printf(TEXT("%s fits its footprint"), Case.ID), Bounds.IsValid && Bounds.Min.X >= Low.X - 1.0f && Bounds.Min.Y >= Low.Y - 1.0f
			&& Bounds.Max.X <= High.X + 1.0f && Bounds.Max.Y <= High.Y + 1.0f);
		TestTrue(*FString::Printf(TEXT("%s stands on the ground"), Case.ID), FMath::IsNearlyEqual(Bounds.Min.Z, Placed->GetActorLocation().Z, 2.0f));
	}

	// Loose props sit where their offsets put them: the loom's yarn on its table, the trough's
	// crates side by side.
	if (const TArray<UStaticMeshComponent*>* Loom = Made.Find(TEXT("LoomBlueprint")); Loom && Loom->Num() == 3)
	{
		TestTrue(TEXT("The loom's yarn lies on the table top"), (*Loom)[1]->Bounds.GetBox().Min.Z > (*Loom)[0]->Bounds.GetBox().GetCenter().Z);
	}
	if (const TArray<UStaticMeshComponent*>* Trough = Made.Find(TEXT("FeedTroughBlueprint")); Trough && Trough->Num() == 3)
	{
		const FBox First = (*Trough)[0]->Bounds.GetBox();
		const FBox Last = (*Trough)[2]->Bounds.GetBox();
		TestTrue(TEXT("The trough's crates stand in a row"), !First.Intersect(Last) && FMath::Abs(First.GetCenter().X - Last.GetCenter().X) > 100.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmRoadsTest, "AnimalFarm.FarmBuildings.Roads",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmRoadsTest::RunTest(const FString& Parameters)
{
	using namespace FarmBuildingsTests;
	FWorldScope Scope;
	ATileGrid* Grid = nullptr;
	AGridPlacement* Placement = MakePlacement(Scope.World, Grid);
	if (!TestNotNull(TEXT("The grid and placement spawn"), Placement)) return false;

	UBuildModeComponent* BuildMode = NewObject<UBuildModeComponent>();
	const FBuildOption Road = BuildMode->FindOption(TEXT("CobblestoneRoad"));
	TestTrue(TEXT("A road is dragged out like a plot"), Road.bIsPlot);
	TestTrue(TEXT("and listed with the decorations"), Road.bDecoration);
	TestTrue(TEXT("So is a gravel path"), BuildMode->FindOption(TEXT("GravelPath")).bIsPlot);
	TestEqual(TEXT("Cobblestone costs a stone a tile"), BuildMode->GetCostFor(TEXT("CobblestoneRoad"), FIntPoint(1, 6)).Stone, 6);
	TestTrue(TEXT("and gravel less"), BuildMode->GetCostFor(TEXT("GravelPath"), FIntPoint(1, 6)).Stone < 6);

	AFarmRoad* Paved = Cast<AFarmRoad>(Placement->Place(Road, FIntPoint(0, 0), FIntPoint(1, 6)));
	if (!TestNotNull(TEXT("Placing a road paves it"), Paved)) return false;
	TestEqual(TEXT("a tile a cell"), Paved->GetTileCount(), 6);
	TArray<UPrimitiveComponent*> Pieces;
	Paved->GetComponents<UPrimitiveComponent>(Pieces);
	for (const UPrimitiveComponent* Piece : Pieces)
	{
		TestEqual(TEXT("It's walked over, not bumped into"), Piece->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
		TestFalse(TEXT("and leaves the navmesh alone"), Piece->CanEverAffectNavigation());
	}
	TestTrue(TEXT("Its plot shows plain earth, no pad or edging"), Grid->GetPlot(FIntPoint(0, 3))->bNoFoundation);

	FName ID;
	FIntPoint Origin, Size;
	TestTrue(TEXT("It's found as a road"), Placement->FindPlaced(FIntPoint(0, 4), ID, Origin, Size) && ID == TEXT("CobblestoneRoad") && Size == FIntPoint(1, 6));
	FText Reason;
	TestFalse(TEXT("Nothing else goes on it"), Placement->CanPlace(BuildMode->FindOption(TEXT("DecorLantern")), FIntPoint(0, 2), FIntPoint(1, 1), Reason));
	TestTrue(TEXT("It moves"), Placement->Move(FIntPoint(0, 0), FIntPoint(2, 0)));
	TestTrue(TEXT("still without a pad"), Grid->GetPlot(FIntPoint(2, 5)) && Grid->GetPlot(FIntPoint(2, 5))->bNoFoundation);
	TestTrue(TEXT("It comes up"), Placement->RemoveAt(FIntPoint(2, 1)));
	TestNull(TEXT("leaving cleared ground"), Grid->GetPlot(FIntPoint(2, 1)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmDecorationsTest, "AnimalFarm.FarmBuildings.Decorations",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmDecorationsTest::RunTest(const FString& Parameters)
{
	using namespace FarmBuildingsTests;
	FWorldScope Scope;
	ATileGrid* Grid = nullptr;
	AGridPlacement* Placement = MakePlacement(Scope.World, Grid);
	if (!TestNotNull(TEXT("The grid and placement spawn"), Placement)) return false;

	UBuildModeComponent* BuildMode = NewObject<UBuildModeComponent>();
	BuildMode->Inventory = NewObject<UInventoryComponent>();
	const TArray<FBuildOption> Options = BuildMode->GetAvailableOptions();
	TestTrue(TEXT("There are a dozen decorations"), BuildMode->DecorOptions.Num() >= 12);
	for (const FBuildOption& Decor : BuildMode->DecorOptions)
	{
		const FString Name = Decor.ID.ToString();
		TestTrue(*FString::Printf(TEXT("%s is on offer without a blueprint"), *Name), Options.ContainsByPredicate([&Decor](const FBuildOption& Option) { return Option.ID == Decor.ID; }));
		TestFalse(*FString::Printf(TEXT("%s costs something"), *Name), BuildMode->GetCostFor(Decor.ID, Decor.Size).IsFree());
		TestTrue(*FString::Printf(TEXT("%s can be placed"), *Name), Placement->PlacedClasses.Contains(Decor.ID));
		if (!Decor.bIsPlot) TestTrue(*FString::Printf(TEXT("%s has a model"), *Name), Placement->Models.Contains(Decor.ID) && Placement->Models[Decor.ID].IsValid());
	}

	FBuildOption Fountain = BuildMode->FindOption(TEXT("DecorFountain"));
	TestEqual(TEXT("A fountain is 2 by 2"), Fountain.Size, FIntPoint(2, 2));
	AFarmDecoration* Placed = Cast<AFarmDecoration>(Placement->Place(Fountain, FIntPoint(4, 2), Fountain.Size));
	if (!TestNotNull(TEXT("Placing a fountain puts one down"), Placed)) return false;
	TestEqual(TEXT("its basin, middle and water"), ModelParts(Placed).Num(), 3);
	FText Reason;
	TestTrue(TEXT("A decoration can always come down"), Placement->CanRemoveAt(FIntPoint(5, 3), Reason));
	TestTrue(TEXT("It moves"), Placement->Move(FIntPoint(4, 2), FIntPoint(8, 2)));
	TestTrue(TEXT("with its model"), FVector::Dist2D(Placed->GetActorLocation(), Placement->CellToWorld(FIntPoint(8, 2))) < Placement->GetCellSize() * 1.5f);
	TestTrue(TEXT("It comes down"), Placement->RemoveAt(FIntPoint(9, 3)));
	return true;
}

#endif
