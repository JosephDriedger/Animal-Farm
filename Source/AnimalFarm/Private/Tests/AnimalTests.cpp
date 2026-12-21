#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Character/PlayerCharacter.h"
#include "Components/CurrencyComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ShopComponent.h"
#include "Components/NeedIndicatorComponent.h"
#include "Data/AnimalGrowthData.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UObject/Script.h"

// Animals (#14), crates into pens (#15), feeding (#16) and wandering (#17). Run in a bare game
// world that never begins play, so nothing moves by itself; the tests step it by hand.

namespace AnimalTests
{
	struct FWorldScope
	{
		UWorld* World;
		// The world never begins play, and actors ignore Blueprint-callable events (the
		// IFarmToolTarget calls) until it does, unless this is on.
		FEditorScriptExecutionGuard AllowEvents;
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

	UItemDataAsset* MakeItem(FName ID, EItemType Type)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.ItemType = Type;
		Item->ItemData.MaxStackSize = 10;
		return Item;
	}

	template <typename T>
	T* Spawn(UWorld* World, const FVector& Location)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<T>(T::StaticClass(), Location, FRotator::ZeroRotator, Params);
	}

	bool Inside(const FBox2D& Area, float Margin, const FVector2D& Point)
	{
		return Point.X >= Area.Min.X + Margin - KINDA_SMALL_NUMBER && Point.X <= Area.Max.X - Margin + KINDA_SMALL_NUMBER
			&& Point.Y >= Area.Min.Y + Margin - KINDA_SMALL_NUMBER && Point.Y <= Area.Max.Y - Margin + KINDA_SMALL_NUMBER;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAnimalWanderMathTest, "AnimalFarm.Animals.WanderMath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAnimalWanderMathTest::RunTest(const FString& Parameters)
{
	using namespace AnimalTests;
	const FBox2D Area(FVector2D(-300.0f, -200.0f), FVector2D(300.0f, 200.0f));
	FRandomStream Stream(1234);
	bool bAllInside = true;
	for (int32 Pick = 0; Pick < 500; ++Pick)
	{
		bAllInside &= Inside(Area, 50.0f, FarmAnimals::RandomPointInPen(Area, 50.0f, Stream));
	}
	TestTrue(TEXT("Every wander point keeps clear of the fence"), bAllInside);

	TestEqual(TEXT("A point outside is pulled back in"), FarmAnimals::ClampToPen(FVector(900.0f, -900.0f, 30.0f), Area, 50.0f),
		FVector(250.0f, -150.0f, 30.0f));
	TestEqual(TEXT("A point inside stays put"), FarmAnimals::ClampToPen(FVector(10.0f, 20.0f, 0.0f), Area, 50.0f),
		FVector(10.0f, 20.0f, 0.0f));

	const FBox2D Tiny(FVector2D(0.0f, 0.0f), FVector2D(40.0f, 40.0f));
	TestEqual(TEXT("A pen smaller than the margin keeps animals in its middle"),
		FarmAnimals::ClampToPen(FVector(-100.0f, 100.0f, 0.0f), Tiny, 50.0f), FVector(20.0f, 20.0f, 0.0f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAnimalGrowthTest, "AnimalFarm.Animals.Growth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAnimalGrowthTest::RunTest(const FString& Parameters)
{
	using namespace AnimalTests;
	FWorldScope Scope;
	AFarmAnimal* Sheep = Spawn<AFarmAnimal>(Scope.World, FVector::ZeroVector);
	if (!TestNotNull(TEXT("The animal spawns"), Sheep)) return false;
	UNeedIndicatorComponent* Needs = Sheep->FindComponentByClass<UNeedIndicatorComponent>();
	if (!TestNotNull(TEXT("It has a need indicator"), Needs)) return false;

	UItemDataAsset* Wheat = MakeItem(TEXT("Wheat"), EItemType::Crop);
	UItemDataAsset* Carrot = MakeItem(TEXT("Carrot"), EItemType::Crop);
	UItemDataAsset* Seeds = MakeItem(TEXT("WheatSeed"), EItemType::Seed);
	UItemDataAsset* Wool = MakeItem(TEXT("Wool"), EItemType::AnimalProduct);
	Sheep->DaysToGrow = 2;
	Sheep->ProductItem = Wool;

	// Baby and adult versions.
	Sheep->SetStage(EAnimalStage::Baby);
	TestEqual(TEXT("It starts as a baby"), Sheep->GetStage(), EAnimalStage::Baby);
	TestEqual(TEXT("A baby is smaller"), (float)Sheep->GetActorScale3D().X, Sheep->BabyScale);
	TestTrue(TEXT("The indicator tracks food only"), Needs->bTracksFood && !Needs->bTracksWater);
	TestTrue(TEXT("A new animal is hungry"), Needs->NeedsFood());

	// Food.
	TestTrue(TEXT("With no food list it eats any crop"), Sheep->CanEat(Carrot));
	TestFalse(TEXT("It does not eat seeds"), Sheep->CanEat(Seeds));
	Sheep->AcceptedFood.Add(Wheat);
	TestFalse(TEXT("With a food list it eats only that"), Sheep->CanEat(Carrot));
	TestTrue(TEXT("Food matches by item ID too"), Sheep->CanEat(MakeItem(TEXT("Wheat"), EItemType::Crop)));

	// Feeding (#16).
	TestFalse(TEXT("The wrong food is refused"), Sheep->Feed(Carrot));
	TestTrue(TEXT("The right food is eaten"), Sheep->Feed(Wheat));
	TestFalse(TEXT("The indicator shows it fed"), Needs->NeedsFood());
	TestFalse(TEXT("It eats once a day"), Sheep->Feed(Wheat));

	// Growth.
	Sheep->AdvanceDay();
	TestEqual(TEXT("A fed day counts"), Sheep->GetDaysFed(), 1);
	TestTrue(TEXT("It is hungry again the next day"), Needs->NeedsFood());
	Sheep->AdvanceDay();
	TestEqual(TEXT("A hungry day does not count"), Sheep->GetDaysFed(), 1);
	TestEqual(TEXT("It is still a baby"), Sheep->GetStage(), EAnimalStage::Baby);
	Sheep->Feed(Wheat);
	Sheep->AdvanceDay();
	TestEqual(TEXT("Enough fed days grow it up"), Sheep->GetStage(), EAnimalStage::Adult);
	TestEqual(TEXT("An adult is full size"), (float)Sheep->GetActorScale3D().X, 1.0f);
	TestFalse(TEXT("Growing up gives no product that day"), Sheep->HasProductReady());

	// Adult product, collected through the player's empty hand (Harvest).
	APlayerCharacter* Player = Spawn<APlayerCharacter>(Scope.World, FVector(0.0f, 500.0f, 0.0f));
	if (!TestNotNull(TEXT("The player spawns"), Player)) return false;
	TestFalse(TEXT("Nothing to collect yet"), Player->ApplyTool(EFarmToolAction::Harvest, nullptr, Sheep));
	Sheep->Feed(Wheat);
	Sheep->AdvanceDay();
	TestTrue(TEXT("A fed adult has its product the next day"), Sheep->HasProductReady());
	TestTrue(TEXT("Harvest collects it"), Player->ApplyTool(EFarmToolAction::Harvest, nullptr, Sheep));
	TestEqual(TEXT("It lands in the inventory"), Player->InventoryComponent->GetQuantity(Wool), 1);
	TestFalse(TEXT("And only once"), Sheep->HasProductReady());

	// Feeding through the player uses up the food.
	Player->InventoryComponent->AddItems(Wheat, 2);
	Player->InventoryComponent->SelectSlot(1); // The wool is in slot 0.
	TestTrue(TEXT("The player feeds it"), Player->ApplyTool(EFarmToolAction::Feed, Wheat, Sheep));
	TestEqual(TEXT("One wheat is used"), Player->InventoryComponent->GetQuantity(Wheat), 1);
	TestFalse(TEXT("A fed animal turns more away"), Player->ApplyTool(EFarmToolAction::Feed, Wheat, Sheep));
	TestEqual(TEXT("And the food is kept"), Player->InventoryComponent->GetQuantity(Wheat), 1);

	// The day command reaches every animal.
	AFarmAnimal::AdvanceDayForAll(Scope.World);
	TestFalse(TEXT("Farm.NextDay starts a new day"), Sheep->IsFedToday());

	Player->Destroy();
	Sheep->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAnimalStartPenTest, "AnimalFarm.Animals.StartInPen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAnimalStartPenTest::RunTest(const FString& Parameters)
{
	using namespace AnimalTests;
	FWorldScope Scope;
	AAnimalPen* Pen = Spawn<AAnimalPen>(Scope.World, FVector(1000.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The pen spawns"), Pen)) return false;
	AFarmAnimal* Inside = Spawn<AFarmAnimal>(Scope.World, FVector(1100.0f, 50.0f, 0.0f));
	AFarmAnimal* Outside = Spawn<AFarmAnimal>(Scope.World, FVector(-2000.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The animals spawn"), Inside) || !TestNotNull(TEXT("The animals spawn"), Outside)) return false;
	Inside->DispatchBeginPlay();
	Outside->DispatchBeginPlay();
	TestEqual(TEXT("An animal placed in a pen joins it"), Inside->GetPen(), Pen);
	TestTrue(TEXT("The pen lists it"), Pen->GetAnimals().Contains(Inside));
	TestNull(TEXT("An animal outside every pen has none"), Outside->GetPen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAnimalPenTest, "AnimalFarm.Animals.Pen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAnimalPenTest::RunTest(const FString& Parameters)
{
	using namespace AnimalTests;
	FWorldScope Scope;
	AAnimalPen* Pen = Spawn<AAnimalPen>(Scope.World, FVector(1000.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The pen spawns"), Pen)) return false;
	Pen->SetHalfSize(FVector2D(300.0f, 200.0f));
	Pen->Capacity = 2;
	TestTrue(TEXT("The pen contains its middle"), Pen->ContainsPoint(FVector(1000.0f, 0.0f, 0.0f)));
	TestFalse(TEXT("And not past its fence"), Pen->ContainsPoint(FVector(1350.0f, 0.0f, 0.0f)));
	TestEqual(TEXT("It is found by position"), AAnimalPen::FindPenAt(Scope.World, FVector(1100.0f, 50.0f, 0.0f)), Pen);

	UItemDataAsset* Crate = MakeItem(TEXT("SheepCrate"), EItemType::AnimalCrate);
	UItemDataAsset* Seeds = MakeItem(TEXT("WheatSeed"), EItemType::Seed);
	TestFalse(TEXT("Only crates go in a pen"), Pen->CanTakeCrate(Seeds));

	// A crate used away from any pen does nothing and is kept (#15).
	APlayerCharacter* Player = Spawn<APlayerCharacter>(Scope.World, FVector(-2000.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The player spawns"), Player)) return false;
	Player->InventoryComponent->AddItems(Crate, 3);
	Player->InventoryComponent->SelectSlot(0);
	TestFalse(TEXT("A crate outside a pen fails"), Player->UseTool());
	TestEqual(TEXT("The crate is kept"), Player->InventoryComponent->GetQuantity(Crate), 3);

	// Facing into the pen, the crate becomes a baby animal inside it.
	Player->SetActorLocation(FVector(650.0f, 0.0f, 0.0f));
	TestTrue(TEXT("A crate used facing the pen places an animal"), Player->UseTool());
	TestEqual(TEXT("The crate is used up"), Player->InventoryComponent->GetQuantity(Crate), 2);
	TArray<AFarmAnimal*> Animals = Pen->GetAnimals();
	if (!TestEqual(TEXT("The pen has one animal"), Animals.Num(), 1)) return false;
	AFarmAnimal* Sheep = Animals[0];
	TestEqual(TEXT("It arrives as a baby"), Sheep->GetStage(), EAnimalStage::Baby);
	TestEqual(TEXT("It knows its pen"), Sheep->GetPen(), Pen);
	TestTrue(TEXT("It is inside the fence"), Pen->ContainsPoint(Sheep->GetActorLocation()));

	// Standing in the pen works too; then it is full.
	Player->SetActorLocation(FVector(1000.0f, 0.0f, 0.0f));
	TestTrue(TEXT("A crate used inside the pen places an animal"), Player->UseTool());
	TestTrue(TEXT("Two animals fill it"), Pen->IsFull());
	TestFalse(TEXT("A full pen takes no more"), Player->UseTool());
	TestEqual(TEXT("And keeps the crate"), Player->InventoryComponent->GetQuantity(Crate), 1);

	// Wandering stays inside the fence (#17).
	Sheep->WanderSeed = 7;
	bool bGoalsInside = true;
	for (int32 Step = 0; Step < 200; ++Step)
	{
		Sheep->TickWander(0.5f);
		if (Sheep->HasWanderGoal()) bGoalsInside &= Pen->ContainsPoint(Sheep->GetWanderGoal());
	}
	TestTrue(TEXT("Every wander goal is in the pen"), bGoalsInside);
	Sheep->SetActorLocation(FVector(3000.0f, 3000.0f, Sheep->GetActorLocation().Z));
	Sheep->TickWander(0.1f);
	TestTrue(TEXT("An animal pushed out is pulled back in"), Pen->ContainsPoint(Sheep->GetActorLocation()));

	// Shrinking the pen pulls its animals in with it.
	Pen->SetHalfSize(FVector2D(100.0f, 100.0f));
	bool bAllInside = true;
	for (AFarmAnimal* Animal : Pen->GetAnimals()) bAllInside &= Pen->ContainsPoint(Animal->GetActorLocation());
	TestTrue(TEXT("After resizing every animal is inside"), bAllInside);

	// Feeding the pen feeds a hungry animal.
	UItemDataAsset* Wheat = MakeItem(TEXT("Wheat"), EItemType::Crop);
	TestTrue(TEXT("Feeding the pen feeds one animal"), IFarmToolTarget::Execute_ApplyFarmTool(Pen, EFarmToolAction::Feed, Player, Wheat));
	TestTrue(TEXT("And again for the other"), IFarmToolTarget::Execute_ApplyFarmTool(Pen, EFarmToolAction::Feed, Player, Wheat));
	TestFalse(TEXT("Then everyone has eaten"), IFarmToolTarget::Execute_ApplyFarmTool(Pen, EFarmToolAction::Feed, Player, Wheat));

	for (AFarmAnimal* Animal : Pen->GetAnimals()) Animal->Destroy();
	Player->Destroy();
	Pen->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAnimalGrowthTableTest, "AnimalFarm.Animals.GrowthTable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAnimalGrowthTableTest::RunTest(const FString& Parameters)
{
	using namespace AnimalTests;
	FWorldScope Scope;
	AFarmAnimal* Lamb = Spawn<AFarmAnimal>(Scope.World, FVector::ZeroVector);
	if (!TestNotNull(TEXT("The animal spawns"), Lamb)) return false;

	UDataTable* Table = NewObject<UDataTable>();
	Table->RowStruct = FAnimalGrowthRow::StaticStruct();
	FAnimalGrowthRow Row;
	Row.MealsToGrow = 2;
	Row.BabyScale = 0.5f;
	Row.MealsPerProduct = 2;
	Table->AddRow(TEXT("Lamb"), Row);

	TestEqual(TEXT("With no row set, the row is the class name"), Lamb->GetGrowthRowName(), FName(TEXT("FarmAnimal")));
	Lamb->GrowthTable = Table;
	Lamb->DaysToGrow = 9;
	TestEqual(TEXT("Without a row the old rule applies"), Lamb->GetMealsToGrow(), 9);
	Lamb->GrowthRow = TEXT("Lamb");
	TestEqual(TEXT("The table row decides"), Lamb->GetMealsToGrow(), 2);

	UItemDataAsset* Wheat = MakeItem(TEXT("Wheat"), EItemType::Crop);
	Lamb->ProductItem = MakeItem(TEXT("Wool"), EItemType::AnimalProduct);
	Lamb->SetStage(EAnimalStage::Baby);
	TestEqual(TEXT("A newborn has the row's size"), (float)Lamb->GetActorScale3D().X, 0.5f);

	// Growth only moves on fed days.
	Lamb->AdvanceDay();
	TestEqual(TEXT("A hungry day doesn't grow it"), Lamb->GetGrowthProgress(), 0.0f);
	Lamb->Feed(Wheat);
	Lamb->AdvanceDay();
	TestEqual(TEXT("A meal is half way"), Lamb->GetGrowthProgress(), 0.5f);
	TestEqual(TEXT("It grew a little"), (float)Lamb->GetActorScale3D().X, 0.75f);
	Lamb->Feed(Wheat);
	Lamb->AdvanceDay();
	TestEqual(TEXT("Two meals grow it up"), Lamb->GetStage(), EAnimalStage::Adult);

	// Products every second meal, and an uncollected one doesn't stack.
	Lamb->Feed(Wheat);
	Lamb->AdvanceDay();
	TestFalse(TEXT("One meal isn't enough for a product"), Lamb->HasProductReady());
	TestEqual(TEXT("It counts towards one"), Lamb->GetMealsTowardProduct(), 1);
	Lamb->Feed(Wheat);
	Lamb->AdvanceDay();
	TestTrue(TEXT("The second meal gives a product"), Lamb->HasProductReady());
	Lamb->Feed(Wheat);
	Lamb->AdvanceDay();
	TestEqual(TEXT("Meals wait while the product isn't collected"), Lamb->GetMealsTowardProduct(), 0);

	// A save brings the count back.
	Lamb->RestoreState(EAnimalStage::Adult, 4, false, false, 1);
	TestEqual(TEXT("Restored count"), Lamb->GetMealsTowardProduct(), 1);
	Lamb->RestoreState(EAnimalStage::Baby, 1, false, false, 1);
	TestEqual(TEXT("A baby has no product count"), Lamb->GetMealsTowardProduct(), 0);
	TestEqual(TEXT("A restored baby is sized by its growth"), (float)Lamb->GetActorScale3D().X, 0.75f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnimalPenFenceTest, "AnimalFarm.Animals.PenFence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAnimalPenFenceTest::RunTest(const FString& Parameters)
{
	using namespace AnimalTests;
	FWorldScope Scope;
	AAnimalPen* Pen = Spawn<AAnimalPen>(Scope.World, FVector(1000.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The pen spawns"), Pen)) return false;
	Pen->SetHalfSize(FVector2D(300.0f, 300.0f));

	TestEqual(TEXT("The gate is in the middle of the -X side"), Pen->GetGateLocation(), FVector(700.0f, 0.0f, 0.0f));
	TestTrue(TEXT("The fence stands along a side"), Pen->IsFenceAt(FVector(1000.0f, -300.0f, 50.0f)));
	TestTrue(TEXT("The fence stands beside the gate"), Pen->IsFenceAt(FVector(700.0f, -150.0f, 50.0f)));
	TestFalse(TEXT("The gate is open"), Pen->IsFenceAt(FVector(700.0f, 0.0f, 50.0f)));
	TestFalse(TEXT("The pen's floor is clear"), Pen->IsFenceAt(FVector(1000.0f, 0.0f, 50.0f)));

	// A character-sized capsule, swept the way character movement sweeps.
	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(40.0f, 90.0f);
	auto Blocked = [&](const FVector& From, const FVector& To)
	{
		FHitResult Hit;
		return Scope.World->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Pawn, Capsule) && Hit.GetActor() == Pen;
	};
	TestTrue(TEXT("A character can't walk in through a side"), Blocked(FVector(1000.0f, -600.0f, 100.0f), FVector(1000.0f, 0.0f, 100.0f)));
	TestTrue(TEXT("A character can't walk out through the back"), Blocked(FVector(1000.0f, 0.0f, 100.0f), FVector(1600.0f, 0.0f, 100.0f)));
	TestTrue(TEXT("A character can't squeeze past the gate post"), Blocked(FVector(400.0f, -150.0f, 100.0f), FVector(1000.0f, -150.0f, 100.0f)));
	TestFalse(TEXT("A character walks in through the gate"), Blocked(FVector(400.0f, 0.0f, 100.0f), FVector(1000.0f, 0.0f, 100.0f)));

	// Only pawns are stopped: the cursor, the camera and interaction see through.
	FHitResult Hit;
	TestFalse(TEXT("Visibility traces pass the fence"), Scope.World->LineTraceSingleByChannel(Hit, FVector(1000.0f, -600.0f, 50.0f), FVector(1000.0f, 0.0f, 50.0f), ECC_Visibility));
	TestFalse(TEXT("Camera traces pass the fence"), Scope.World->LineTraceSingleByChannel(Hit, FVector(1000.0f, -600.0f, 50.0f), FVector(1000.0f, 0.0f, 50.0f), ECC_Camera));

	// Farmhands go in and out by the gate.
	const FVector Outside(590.0f, 0.0f, 0.0f);
	const FVector InsideGate(810.0f, 0.0f, 0.0f);
	const FVector Sheep(1200.0f, 100.0f, 0.0f);
	TestEqual(TEXT("From behind the pen, head for the outside of the gate"), Pen->GetRouteWaypoint(FVector(1600.0f, 0.0f, 0.0f), Sheep), Outside);
	TestEqual(TEXT("At the gate, walk through it"), Pen->GetRouteWaypoint(FVector(600.0f, 0.0f, 0.0f), Sheep), InsideGate);
	TestEqual(TEXT("Inside, go straight for the goal"), Pen->GetRouteWaypoint(InsideGate, Sheep), Sheep);
	TestEqual(TEXT("Leaving, head for the inside of the gate"), Pen->GetRouteWaypoint(Sheep, FVector(1600.0f, 0.0f, 0.0f)), InsideGate);
	TestEqual(TEXT("At the gate on the way out, walk through it"), Pen->GetRouteWaypoint(InsideGate, FVector(1600.0f, 0.0f, 0.0f)), Outside);
	TestEqual(TEXT("Outside, go straight for the goal"), Pen->GetRouteWaypoint(Outside, FVector(1600.0f, 0.0f, 0.0f)), FVector(1600.0f, 0.0f, 0.0f));

	// Animals keep off the walls, and the walls follow the pen when it grows.
	TestTrue(TEXT("Animals stay clear of the fence"), Pen->FenceMargin >= 40.0f + 10.0f);
	Pen->SetHalfSize(FVector2D(600.0f, 300.0f));
	TestTrue(TEXT("A wider pen's fence moves out"), Pen->IsFenceAt(FVector(1600.0f, 0.0f, 50.0f)));
	TestFalse(TEXT("The old fence line is gone"), Pen->IsFenceAt(FVector(1300.0f, 0.0f, 50.0f)));
	TestEqual(TEXT("The gate moves with the side"), Pen->GetGateLocation(), FVector(400.0f, 0.0f, 0.0f));

	// Placement turns the gate to face the farm.
	Pen->FaceGateToward(FVector(1000.0f, 5000.0f, 0.0f));
	TestEqual(TEXT("The gate turns to the +Y side"), Pen->GetGateLocation(), FVector(1000.0f, 300.0f, 0.0f));
	TestFalse(TEXT("The +Y side opens"), Pen->IsFenceAt(FVector(1000.0f, 300.0f, 50.0f)));
	TestTrue(TEXT("The old gate closes"), Pen->IsFenceAt(FVector(400.0f, 0.0f, 50.0f)));
	TestEqual(TEXT("Farmhands go round to the new gate"), Pen->GetRouteWaypoint(FVector(1000.0f, -900.0f, 0.0f), FVector(1000.0f, 0.0f, 0.0f)), FVector(1000.0f, 410.0f, 0.0f));
	Pen->FaceGateToward(FVector(9000.0f, 0.0f, 0.0f));
	TestEqual(TEXT("The gate turns to the +X side"), Pen->GetGateLocation(), FVector(1600.0f, 0.0f, 0.0f));
	TestTrue(TEXT("The +Y side closes again"), Pen->IsFenceAt(FVector(1000.0f, 300.0f, 50.0f)));

	Pen->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCowTest, "AnimalFarm.Animals.Cow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCowTest::RunTest(const FString& Parameters)
{
	using namespace AnimalTests;
	UItemCatalog* Catalog = LoadObject<UItemCatalog>(nullptr, TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	UClass* PenClass = LoadClass<AAnimalPen>(nullptr, TEXT("/Game/_Main/Blueprints/Animals/BP_AnimalPen.BP_AnimalPen_C"));
	UClass* CowClass = LoadClass<AFarmAnimal>(nullptr, TEXT("/Game/_Main/Blueprints/Animals/BP_Cow.BP_Cow_C"));
	if (!TestNotNull(TEXT("The item catalog loads"), Catalog) || !TestNotNull(TEXT("BP_AnimalPen loads"), PenClass)
		|| !TestNotNull(TEXT("BP_Cow loads"), CowClass)) return false;

	UItemDataAsset* Crate = Catalog->FindItem(TEXT("CowCrate"));
	UItemDataAsset* Milk = Catalog->FindItem(TEXT("Milk"));
	UItemDataAsset* Wool = Catalog->FindItem(TEXT("Wool"));
	UItemDataAsset* Wheat = Catalog->FindItem(TEXT("Wheat"));
	UItemDataAsset* GrownCow = Catalog->FindItem(TEXT("Cow"));
	if (!TestNotNull(TEXT("The cow crate is an item"), Crate) || !TestNotNull(TEXT("Milk is an item"), Milk)
		|| !TestNotNull(TEXT("A grown cow is an item"), GrownCow) || !Wool || !Wheat) return false;
	TestEqual(TEXT("The crate is an animal crate"), Crate->GetItemData().ItemType, EItemType::AnimalCrate);
	TestEqual(TEXT("Milk is an animal product"), Milk->GetItemData().ItemType, EItemType::AnimalProduct);
	TestEqual(TEXT("A grown cow is a grown animal"), GrownCow->GetItemData().ItemType, EItemType::GrownAnimal);
	TestTrue(TEXT("Milk is worth more than wool"), Milk->GetItemData().SellPrice > Wool->GetItemData().SellPrice);
	for (UItemDataAsset* Item : { Crate, Milk, GrownCow })
	{
		TestNotNull(*FString::Printf(TEXT("%s has an icon"), *Item->GetItemData().ItemID.ToString()), Item->GetItemData().Icon.LoadSynchronous());
	}

	// The shipped pen turns a cow crate into a calf.
	FWorldScope Scope;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AAnimalPen* Pen = Scope.World->SpawnActor<AAnimalPen>(PenClass, FVector(1000.0f, 0.0f, 0.0f), FRotator::ZeroRotator, Params);
	if (!TestNotNull(TEXT("The pen spawns"), Pen)) return false;
	TestTrue(TEXT("The pen takes a cow crate"), Pen->CanTakeCrate(Crate));
	AFarmAnimal* Cow = Pen->PlaceAnimalFromCrate(Crate);
	if (!TestNotNull(TEXT("A calf appears"), Cow)) return false;
	TestTrue(TEXT("It is a cow"), Cow->IsA(CowClass));
	TestEqual(TEXT("It starts as a baby"), Cow->GetStage(), EAnimalStage::Baby);
	TestEqual(TEXT("It uses the cow growth row"), Cow->GetGrowthRowName(), FName(TEXT("Cow")));
	const USkeletalMeshComponent* Body = Cow->FindComponentByClass<USkeletalMeshComponent>();
	TestTrue(TEXT("It wears the cow model"), Body && Body->GetSkeletalMeshAsset() && Body->GetSkeletalMeshAsset()->GetName() == TEXT("Cow"));
	TestEqual(TEXT("It gives milk"), Cow->ProductItem.Get(), Milk);

	// Four fed days grow it, and then each fed day gives milk.
	TestFalse(TEXT("A cow doesn't eat wool"), Cow->Feed(Wool));
	for (int32 Day = 0; Day < 4; ++Day)
	{
		TestEqual(TEXT("Still a calf before its fourth meal"), Cow->GetStage(), EAnimalStage::Baby);
		TestTrue(TEXT("A calf eats wheat"), Cow->Feed(Wheat));
		Cow->AdvanceDay();
	}
	TestEqual(TEXT("Four meals grow a cow"), Cow->GetStage(), EAnimalStage::Adult);
	TestTrue(TEXT("A cow eats wheat"), Cow->Feed(Wheat));
	Cow->AdvanceDay();
	TestTrue(TEXT("A fed cow has milk ready"), Cow->HasProductReady());

	Cow->Destroy();
	Pen->Destroy();
	return true;
}

// A grown animal can be taken out of its pen as an item, sold at the shop, or put back in a pen.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTakeGrownAnimalTest, "AnimalFarm.Animals.TakeGrown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTakeGrownAnimalTest::RunTest(const FString& Parameters)
{
	using namespace AnimalTests;
	UItemCatalog* Catalog = LoadObject<UItemCatalog>(nullptr, TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	UClass* PenClass = LoadClass<AAnimalPen>(nullptr, TEXT("/Game/_Main/Blueprints/Animals/BP_AnimalPen.BP_AnimalPen_C"));
	UClass* SheepClass = LoadClass<AFarmAnimal>(nullptr, TEXT("/Game/_Main/Blueprints/Animals/BP_Sheep.BP_Sheep_C"));
	UClass* CowClass = LoadClass<AFarmAnimal>(nullptr, TEXT("/Game/_Main/Blueprints/Animals/BP_Cow.BP_Cow_C"));
	if (!TestNotNull(TEXT("The item catalog loads"), Catalog) || !TestNotNull(TEXT("BP_AnimalPen loads"), PenClass)
		|| !TestNotNull(TEXT("BP_Sheep loads"), SheepClass) || !TestNotNull(TEXT("BP_Cow loads"), CowClass)) return false;
	UItemDataAsset* SheepCrate = Catalog->FindItem(TEXT("SheepCrate"));
	UItemDataAsset* GrownSheep = Catalog->FindItem(TEXT("Sheep"));
	UItemDataAsset* GrownCow = Catalog->FindItem(TEXT("Cow"));
	UItemDataAsset* Wool = Catalog->FindItem(TEXT("Wool"));
	if (!TestNotNull(TEXT("The sheep crate is an item"), SheepCrate) || !TestNotNull(TEXT("A grown sheep is an item"), GrownSheep)
		|| !TestNotNull(TEXT("A grown cow is an item"), GrownCow) || !TestNotNull(TEXT("Wool is an item"), Wool)) return false;

	// Each shipped animal knows the item it becomes.
	TestEqual(TEXT("A sheep becomes a grown sheep"), SheepClass->GetDefaultObject<AFarmAnimal>()->GetGrownItem(), GrownSheep);
	TestEqual(TEXT("A cow becomes a grown cow"), CowClass->GetDefaultObject<AFarmAnimal>()->GetGrownItem(), GrownCow);
	TestNull(TEXT("An animal with no grown item in the catalog has none"), GetDefault<AFarmAnimal>()->GetGrownItem());

	FWorldScope Scope;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AAnimalPen* Pen = Scope.World->SpawnActor<AAnimalPen>(PenClass, FVector(1000.0f, 0.0f, 0.0f), FRotator::ZeroRotator, Params);
	APlayerCharacter* Player = Spawn<APlayerCharacter>(Scope.World, FVector(1000.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The pen spawns"), Pen) || !TestNotNull(TEXT("The player spawns"), Player)) return false;
	UInventoryComponent* Bag = Player->InventoryComponent;
	TestEqual(TEXT("The pen turns a grown sheep into a sheep"), Pen->AnimalClassForGrownItem(GrownSheep).Get(), SheepClass);
	TestEqual(TEXT("And a grown cow into a cow"), Pen->AnimalClassForGrownItem(GrownCow).Get(), CowClass);
	TestNull(TEXT("A crate is not a grown animal"), Pen->AnimalClassForGrownItem(SheepCrate).Get());

	// A lamb isn't ready to sell.
	AFarmAnimal* Sheep = Pen->PlaceAnimalFromCrate(SheepCrate);
	if (!TestNotNull(TEXT("A lamb appears"), Sheep)) return false;
	TestFalse(TEXT("A lamb can't be taken"), Sheep->CanBeTaken());
	Player->OfferToTakeAnimal(Sheep);
	TestTrue(TEXT("Offering to take a lamb leaves it in the pen"), Pen->GetAnimals().Contains(Sheep));

	// A grown sheep with wool waiting gives the wool first, so taking it never loses any.
	Sheep->RestoreState(EAnimalStage::Adult, 3, false, true);
	TestFalse(TEXT("A sheep with wool waiting can't be taken"), Sheep->CanBeTaken());
	TestFalse(TEXT("TakeInto refuses it too"), Sheep->TakeInto(Bag));

	// Facing the sheep, E collects the wool, and E again takes the sheep. A real game asks first;
	// this world has no local player to ask, so it takes it straight away.
	Sheep->SetActorLocation(FVector(1000.0f, 0.0f, Sheep->GetActorLocation().Z));
	Player->SetActorLocationAndRotation(FVector(900.0f, 0.0f, Sheep->GetActorLocation().Z), FRotator::ZeroRotator);
	Player->RefreshInteractTarget();
	if (!TestEqual(TEXT("The player faces the sheep"), Player->GetInteractTarget(), static_cast<AActor*>(Sheep))) return false;
	Player->Interact();
	TestEqual(TEXT("The first E collects the wool"), Bag->GetQuantity(Wool), 1);
	TestTrue(TEXT("And leaves the sheep in its pen"), IsValid(Sheep) && Pen->GetAnimals().Contains(Sheep));
	TestTrue(TEXT("Now it can be taken"), Sheep->CanBeTaken());
	Player->Interact();
	TestEqual(TEXT("The next E puts a grown sheep in the bag"), Bag->GetQuantity(GrownSheep), 1);
	TestTrue(TEXT("The sheep has left the pen"), Pen->GetAnimals().IsEmpty());
	TestFalse(TEXT("And the farm"), IsValid(Sheep));

	// Back into a pen it goes as an adult, hungry for the day.
	int32 SheepSlot = INDEX_NONE;
	for (int32 Index = 0; Index < Bag->GetCapacity(); ++Index)
	{
		if (Bag->GetSlot(Index).Item == GrownSheep) SheepSlot = Index;
	}
	if (!TestTrue(TEXT("The grown sheep has a slot"), SheepSlot != INDEX_NONE) || !TestTrue(TEXT("It can be held"), Bag->SelectSlot(SheepSlot))) return false;
	TestTrue(TEXT("The pen has room for it"), Pen->CanTakeGrownAnimal(GrownSheep));
	TestTrue(TEXT("Using it in the pen puts it back"), Player->UseTool());
	TestEqual(TEXT("The grown sheep is used up"), Bag->GetQuantity(GrownSheep), 0);
	TArray<AFarmAnimal*> Animals = Pen->GetAnimals();
	if (!TestEqual(TEXT("The pen has a sheep again"), Animals.Num(), 1)) return false;
	AFarmAnimal* Returned = Animals[0];
	TestTrue(TEXT("It is a sheep"), Returned->IsA(SheepClass));
	TestEqual(TEXT("It comes back an adult"), Returned->GetStage(), EAnimalStage::Adult);
	TestEqual(TEXT("Grown up"), Returned->GetDaysFed(), Returned->GetMealsToGrow());
	TestFalse(TEXT("Hungry for the day"), Returned->IsFedToday());
	TestFalse(TEXT("With no wool yet"), Returned->HasProductReady());

	// A full pen or a full bag refuses, and nothing changes.
	Pen->Capacity = 1;
	TestFalse(TEXT("A full pen takes no grown animal"), Pen->CanTakeGrownAnimal(GrownSheep));
	TestNull(TEXT("And places none"), Pen->PlaceGrownAnimal(GrownSheep));
	UInventoryComponent* FullBag = NewObject<UInventoryComponent>();
	FullBag->SetCapacity(1);
	FullBag->AddItem(Wool);
	TestFalse(TEXT("A full bag can't take a sheep"), Returned->TakeInto(FullBag));
	TestTrue(TEXT("So it stays in its pen"), IsValid(Returned) && Pen->GetAnimals().Contains(Returned));

	// Taken again, the shop buys it at the grown sheep's price.
	TestTrue(TEXT("The player can take it again"), Player->TakeAnimal(Returned));
	UShopComponent* Shop = NewObject<UShopComponent>();
	UCurrencyComponent* Wallet = NewObject<UCurrencyComponent>();
	TestEqual(TEXT("The shop buys a grown sheep"), Shop->Sell(Bag, Wallet, GrownSheep, 1), EShopResult::Success);
	TestEqual(TEXT("For its price"), Wallet->GetMoney(), GrownSheep->GetItemData().SellPrice);
	TestEqual(TEXT("And it leaves the bag"), Bag->GetQuantity(GrownSheep), 0);

	Player->Destroy();
	Pen->Destroy();
	return true;
}

#endif
