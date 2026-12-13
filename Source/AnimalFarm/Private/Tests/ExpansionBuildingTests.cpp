#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Buildings/CheesePress.h"
#include "Buildings/Loom.h"
#include "Buildings/Mill.h"
#include "Buildings/ShippingCart.h"
#include "Buildings/Warehouse.h"
#include "Components/CurrencyComponent.h"
#include "Components/ShopComponent.h"
#include "Components/BuildModeComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Placement/GridPlacement.h"
#include "Tilemap/TileGrid.h"

// Buildings that let the farm grow past its first barn: the warehouse, shipping cart, mill, cheese press and loom.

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


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShippingCartTest, "AnimalFarm.Buildings.ShippingCart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FShippingCartTest::RunTest(const FString& Parameters)
{
	using namespace ExpansionBuildingTests;
	const FBuildOption Cart = OfferedBuilding(TEXT("ShippingCartBlueprint"));
	TestEqual(TEXT("A 2 x 1 footprint"), Cart.Size, FIntPoint(2, 1));
	TestEqual(TEXT("Named from its blueprint"), Cart.DisplayName.ToString(), FString(TEXT("Shipping Cart")));

	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	UItemDataAsset* Blueprint = Build->ItemCatalog ? Build->ItemCatalog->FindItem(TEXT("ShippingCartBlueprint")) : nullptr;
	UItemDataAsset* Wheat = Build->ItemCatalog ? Build->ItemCatalog->FindItem(TEXT("Wheat")) : nullptr;
	UItemDataAsset* Wool = Build->ItemCatalog ? Build->ItemCatalog->FindItem(TEXT("Wool")) : nullptr;
	UItemDataAsset* Seed = Build->ItemCatalog ? Build->ItemCatalog->FindItem(TEXT("WheatSeed")) : nullptr;
	if (!TestNotNull(TEXT("Blueprint in the catalog"), Blueprint) || !TestNotNull(TEXT("Wheat"), Wheat) || !TestNotNull(TEXT("Wool"), Wool)
		|| !TestNotNull(TEXT("Seeds"), Seed)) return false;
	TestEqual(TEXT("A building blueprint"), Blueprint->GetItemData().ItemType, EItemType::BuildingBlueprint);
	TestNotNull(TEXT("Has an icon"), Blueprint->GetItemData().Icon.LoadSynchronous());
	TestFalse(TEXT("Has a material price"), Build->GetCostFor(TEXT("ShippingCartBlueprint"), Cart.Size).IsFree());
	TestTrue(TEXT("Ships crops"), AShippingCart::CanShip(Wheat));
	TestTrue(TEXT("Ships animal products"), AShippingCart::CanShip(Wool));
	TestFalse(TEXT("Doesn't ship seeds"), AShippingCart::CanShip(Seed));

	FFarmWorld Farm(FIntPoint(4, 4));
	if (!TestNotNull(TEXT("The farm spawns"), Farm.Placement)) return false;
	AShippingCart* Placed = Cast<AShippingCart>(Farm.Placement->Place(Cart, FIntPoint(1, 1), Cart.Size));
	if (!TestNotNull(TEXT("A shipping cart spawns"), Placed)) return false;
	TestEqual(TEXT("Its storage is named"), Placed->Storage->StorageName.ToString(), FString(TEXT("Shipping Cart")));

	// Overnight it sells what the shop buys, pays the seller, and keeps the rest.
	Placed->Storage->AddItems(Wheat, 5);
	Placed->Storage->AddItems(Wool, 2);
	Placed->Storage->AddItems(Seed, 3);
	const int64 Expected = UShopComponent::GetSellTotal(Wheat, 5) + UShopComponent::GetSellTotal(Wool, 2);
	TestEqual(TEXT("Shows what it will pay"), Placed->GetPendingShipment().Money, Expected);
	TestEqual(TEXT("Nothing sells without a wallet"), Placed->Ship(nullptr).Items, 0);

	AActor* Seller = Farm.World->SpawnActor<AActor>();
	UCurrencyComponent* Wallet = NewObject<UCurrencyComponent>(Seller);
	Seller->AddInstanceComponent(Wallet);
	Wallet->RegisterComponent();
	const int64 Before = static_cast<int64>(Wallet->GetMoney());
	int32 Heard = 0;
	const FDelegateHandle Listener = AShippingCart::OnShipped.AddLambda([&Heard](AShippingCart*, const FShipment& Shipment) { Heard += Shipment.Items; });
	const FShipment Sold = Placed->Ship(Seller);
	AShippingCart::OnShipped.Remove(Listener);
	TestEqual(TEXT("Sold the wheat and wool"), Sold.Items, 7);
	TestEqual(TEXT("At the shop's prices"), Sold.Money, Expected);
	TestEqual(TEXT("Paid into the wallet"), static_cast<int64>(Wallet->GetMoney()), Before + Expected);
	TestEqual(TEXT("Told the HUD"), Heard, 7);
	TestEqual(TEXT("The wheat is gone"), Placed->Storage->GetQuantity(Wheat), 0);
	TestEqual(TEXT("The seeds stay"), Placed->Storage->GetQuantity(Seed), 3);
	TestTrue(TEXT("Nothing left to ship"), Placed->Ship(Seller).IsEmpty());
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMillTest, "AnimalFarm.Buildings.Mill",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMillTest::RunTest(const FString& Parameters)
{
	using namespace ExpansionBuildingTests;
	const FBuildOption Mill = OfferedBuilding(TEXT("MillBlueprint"));
	TestEqual(TEXT("A 2 x 2 footprint"), Mill.Size, FIntPoint(2, 2));
	TestEqual(TEXT("Named from its blueprint"), Mill.DisplayName.ToString(), FString(TEXT("Mill")));

	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	UItemCatalog* Catalog = Build->ItemCatalog;
	UItemDataAsset* Blueprint = Catalog ? Catalog->FindItem(TEXT("MillBlueprint")) : nullptr;
	UItemDataAsset* Wheat = Catalog ? Catalog->FindItem(TEXT("Wheat")) : nullptr;
	UItemDataAsset* Flour = Catalog ? Catalog->FindItem(TEXT("Flour")) : nullptr;
	if (!TestNotNull(TEXT("Blueprint in the catalog"), Blueprint) || !TestNotNull(TEXT("Wheat"), Wheat) || !TestNotNull(TEXT("Flour"), Flour)) return false;
	TestNotNull(TEXT("The blueprint has an icon"), Blueprint->GetItemData().Icon.LoadSynchronous());
	TestNotNull(TEXT("Flour has an icon"), Flour->GetItemData().Icon.LoadSynchronous());
	TestEqual(TEXT("Flour is goods"), Flour->GetItemData().ItemType, EItemType::Goods);
	TestTrue(TEXT("Flour sells for more than the two wheat it takes"), Flour->GetItemData().SellPrice > 2 * Wheat->GetItemData().SellPrice);
	TestTrue(TEXT("The shop buys flour"), NewObject<UShopComponent>()->WillBuy(Flour));
	TestTrue(TEXT("The shipping cart ships it"), AShippingCart::CanShip(Flour));
	TestFalse(TEXT("Has a material price"), Build->GetCostFor(TEXT("MillBlueprint"), Mill.Size).IsFree());

	FFarmWorld Farm(FIntPoint(4, 4));
	if (!TestNotNull(TEXT("The farm spawns"), Farm.Placement)) return false;
	AMill* Placed = Cast<AMill>(Farm.Placement->Place(Mill, FIntPoint(1, 1), Mill.Size));
	if (!TestNotNull(TEXT("A mill spawns"), Placed)) return false;
	TestFalse(TEXT("Nothing to grind when empty"), Placed->HasWork());
	TestEqual(TEXT("An empty mill makes nothing"), Placed->Process(), 0);

	// Two wheat make one flour; an odd one waits for tomorrow.
	Placed->Storage->AddItems(Wheat, 7);
	TestTrue(TEXT("Wheat to grind"), Placed->HasWork());
	TestEqual(TEXT("Seven wheat make three flour"), Placed->Process(), 3);
	TestEqual(TEXT("Flour in the mill"), Placed->Storage->GetQuantity(Flour), 3);
	TestEqual(TEXT("One wheat left over"), Placed->Storage->GetQuantity(Wheat), 1);
	TestFalse(TEXT("One wheat isn't enough"), Placed->HasWork());

	// Only a day's work at a time.
	Placed->MaxOutputPerDay = 2;
	Placed->Storage->AddItems(Wheat, 9);
	TestEqual(TEXT("Stops at the day's limit"), Placed->Process(), 2);
	TestEqual(TEXT("Wheat waits for tomorrow"), Placed->Storage->GetQuantity(Wheat), 6);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCheesePressTest, "AnimalFarm.Buildings.CheesePress",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCheesePressTest::RunTest(const FString& Parameters)
{
	using namespace ExpansionBuildingTests;
	const FBuildOption Press = OfferedBuilding(TEXT("CheesePressBlueprint"));
	TestEqual(TEXT("A single tile"), Press.Size, FIntPoint(1, 1));
	TestEqual(TEXT("Named from its blueprint"), Press.DisplayName.ToString(), FString(TEXT("Cheese Press")));

	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	UItemCatalog* Catalog = Build->ItemCatalog;
	UItemDataAsset* Blueprint = Catalog ? Catalog->FindItem(TEXT("CheesePressBlueprint")) : nullptr;
	UItemDataAsset* CowCrate = Catalog ? Catalog->FindItem(TEXT("CowCrate")) : nullptr;
	UItemDataAsset* Milk = Catalog ? Catalog->FindItem(TEXT("Milk")) : nullptr;
	UItemDataAsset* Cheese = Catalog ? Catalog->FindItem(TEXT("Cheese")) : nullptr;
	if (!TestNotNull(TEXT("Blueprint in the catalog"), Blueprint) || !TestNotNull(TEXT("Cow crate"), CowCrate)
		|| !TestNotNull(TEXT("Milk"), Milk) || !TestNotNull(TEXT("Cheese"), Cheese)) return false;
	TestNotNull(TEXT("The blueprint has an icon"), Blueprint->GetItemData().Icon.LoadSynchronous());
	TestNotNull(TEXT("Cheese has an icon"), Cheese->GetItemData().Icon.LoadSynchronous());
	TestEqual(TEXT("Cheese is goods"), Cheese->GetItemData().ItemType, EItemType::Goods);
	TestTrue(TEXT("Cheese sells for more than the three milk it takes"), Cheese->GetItemData().SellPrice > 3 * Milk->GetItemData().SellPrice);
	TestTrue(TEXT("The press unlocks after cows do"), Blueprint->GetItemData().UnlockMoneyEarned > CowCrate->GetItemData().UnlockMoneyEarned);
	TestTrue(TEXT("The shop buys cheese"), NewObject<UShopComponent>()->WillBuy(Cheese));
	TestTrue(TEXT("The shipping cart ships it"), AShippingCart::CanShip(Cheese));
	TestFalse(TEXT("Has a material price"), Build->GetCostFor(TEXT("CheesePressBlueprint"), Press.Size).IsFree());

	FFarmWorld Farm(FIntPoint(3, 3));
	if (!TestNotNull(TEXT("The farm spawns"), Farm.Placement)) return false;
	ACheesePress* Placed = Cast<ACheesePress>(Farm.Placement->Place(Press, FIntPoint(1, 1), Press.Size));
	if (!TestNotNull(TEXT("A cheese press spawns"), Placed)) return false;
	TestFalse(TEXT("Nothing to press when empty"), Placed->HasWork());
	TestEqual(TEXT("An empty press makes nothing"), Placed->Process(), 0);
	Placed->Tick(0.5f);
	TestEqual(TEXT("The weight rests while there's no milk"), Placed->GetWeightLift(), 0.0f);

	// Three milk make one cheese; what's left over waits for tomorrow.
	Placed->Storage->AddItems(Milk, 8);
	TestTrue(TEXT("Milk to press"), Placed->HasWork());
	Placed->Tick(0.5f);
	TestTrue(TEXT("The weight works while there's milk"), Placed->GetWeightLift() > 1.0f);
	TestEqual(TEXT("Eight milk make two cheese"), Placed->Process(), 2);
	TestEqual(TEXT("Cheese in the press"), Placed->Storage->GetQuantity(Cheese), 2);
	TestEqual(TEXT("Two milk left over"), Placed->Storage->GetQuantity(Milk), 2);
	TestFalse(TEXT("Two milk isn't enough"), Placed->HasWork());
	Placed->Tick(0.1f);
	TestEqual(TEXT("The weight settles when the milk runs out"), Placed->GetWeightLift(), 0.0f);

	// Only a day's work at a time.
	Placed->Storage->AddItems(Milk, 19);
	TestEqual(TEXT("Stops at the day's limit"), Placed->Process(), Placed->MaxOutputPerDay);
	TestEqual(TEXT("Milk waits for tomorrow"), Placed->Storage->GetQuantity(Milk), 21 - 3 * Placed->MaxOutputPerDay);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoomTest, "AnimalFarm.Buildings.Loom",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLoomTest::RunTest(const FString& Parameters)
{
	using namespace ExpansionBuildingTests;
	const FBuildOption Loom = OfferedBuilding(TEXT("LoomBlueprint"));
	TestEqual(TEXT("A 2 x 1 footprint"), Loom.Size, FIntPoint(2, 1));
	TestEqual(TEXT("Named from its blueprint"), Loom.DisplayName.ToString(), FString(TEXT("Loom")));

	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	UItemCatalog* Catalog = Build->ItemCatalog;
	UItemDataAsset* Blueprint = Catalog ? Catalog->FindItem(TEXT("LoomBlueprint")) : nullptr;
	UItemDataAsset* Wool = Catalog ? Catalog->FindItem(TEXT("Wool")) : nullptr;
	UItemDataAsset* Cloth = Catalog ? Catalog->FindItem(TEXT("Cloth")) : nullptr;
	if (!TestNotNull(TEXT("Blueprint in the catalog"), Blueprint) || !TestNotNull(TEXT("Wool"), Wool) || !TestNotNull(TEXT("Cloth"), Cloth)) return false;
	TestNotNull(TEXT("The blueprint has an icon"), Blueprint->GetItemData().Icon.LoadSynchronous());
	TestNotNull(TEXT("Cloth has an icon"), Cloth->GetItemData().Icon.LoadSynchronous());
	TestEqual(TEXT("Cloth is goods"), Cloth->GetItemData().ItemType, EItemType::Goods);
	TestTrue(TEXT("Cloth sells for more than the two wool it takes"), Cloth->GetItemData().SellPrice > 2 * Wool->GetItemData().SellPrice);
	TestTrue(TEXT("The shop buys cloth"), NewObject<UShopComponent>()->WillBuy(Cloth));
	TestTrue(TEXT("The shipping cart ships it"), AShippingCart::CanShip(Cloth));
	TestFalse(TEXT("Has a material price"), Build->GetCostFor(TEXT("LoomBlueprint"), Loom.Size).IsFree());

	FFarmWorld Farm(FIntPoint(4, 3));
	if (!TestNotNull(TEXT("The farm spawns"), Farm.Placement)) return false;
	ALoom* Placed = Cast<ALoom>(Farm.Placement->Place(Loom, FIntPoint(1, 1), Loom.Size));
	if (!TestNotNull(TEXT("A loom spawns"), Placed)) return false;
	TestFalse(TEXT("Nothing to weave when empty"), Placed->HasWork());
	TestEqual(TEXT("An empty loom makes nothing"), Placed->Process(), 0);
	Placed->Tick(0.5f);
	TestEqual(TEXT("The shuttle rests while there's no wool"), Placed->GetShuttleOffset(), 0.0f);

	// Two wool make one cloth; an odd one waits for tomorrow.
	Placed->Storage->AddItems(Wool, 7);
	TestTrue(TEXT("Wool to weave"), Placed->HasWork());
	Placed->Tick(0.5f);
	TestTrue(TEXT("The shuttle runs while there's wool"), FMath::Abs(Placed->GetShuttleOffset()) > 1.0f);
	TestEqual(TEXT("Seven wool make three cloth"), Placed->Process(), 3);
	TestEqual(TEXT("Cloth in the loom"), Placed->Storage->GetQuantity(Cloth), 3);
	TestEqual(TEXT("One wool left over"), Placed->Storage->GetQuantity(Wool), 1);
	TestFalse(TEXT("One wool isn't enough"), Placed->HasWork());
	Placed->Tick(0.1f);
	TestEqual(TEXT("The shuttle goes back to the middle"), Placed->GetShuttleOffset(), 0.0f);

	// Only a day's work at a time.
	Placed->Storage->AddItems(Wool, 19);
	TestEqual(TEXT("Stops at the day's limit"), Placed->Process(), Placed->MaxOutputPerDay);
	TestEqual(TEXT("Wool waits for tomorrow"), Placed->Storage->GetQuantity(Wool), 20 - 2 * Placed->MaxOutputPerDay);
	return true;
}

#endif
