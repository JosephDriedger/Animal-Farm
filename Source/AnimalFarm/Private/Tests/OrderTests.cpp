#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmOrdersComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Interactable/OrderBoard.h"
#include "UI/OrderBoardWidget.h"

// The order board (#roadmap): what the townsfolk ask for, delivering it, and orders running out.

namespace OrderTests
{
	// A farmer with a wallet, bags, progress and the order board, in a world of their own.
	struct FFarmer
	{
		UWorld* World = nullptr;
		AActor* Actor = nullptr;
		UFarmOrdersComponent* Orders = nullptr;
		UFarmProgressComponent* Progress = nullptr;
		UCurrencyComponent* Wallet = nullptr;
		UInventoryComponent* Bags = nullptr;

		FFarmer()
		{
			UWorld::InitializationValues Values;
			Values.AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			Actor = World->SpawnActor<AActor>();
			if (!Actor) return;
			Progress = NewObject<UFarmProgressComponent>(Actor);
			Wallet = NewObject<UCurrencyComponent>(Actor);
			Bags = NewObject<UInventoryComponent>(Actor);
			Orders = NewObject<UFarmOrdersComponent>(Actor);
			Orders->Seed = 1234;
		}

		~FFarmer()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	};

	TSet<FName> IDs(const TArray<UItemDataAsset*>& Items)
	{
		TSet<FName> Result;
		for (const UItemDataAsset* Item : Items) Result.Add(Item->GetItemData().ItemID);
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOrderBoardTest, "AnimalFarm.Orders.Board",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOrderBoardTest::RunTest(const FString& Parameters)
{
	using namespace OrderTests;
	FFarmer Farmer;
	if (!TestNotNull(TEXT("The farmer spawns"), Farmer.Orders)) return false;
	UFarmOrdersComponent* Orders = Farmer.Orders;
	if (!TestNotNull(TEXT("The orders find the catalog"), Orders->ItemCatalog.Get())) return false;

	// A new farm is only asked for what it can make on day one: wheat, and wool from a sheep.
	const TSet<FName> Start = IDs(Orders->GetOrderableItems());
	TestTrue(TEXT("A new farm can be asked for wheat and wool, and nothing else"), Start.Num() == 2 && Start.Contains(TEXT("Wheat")) && Start.Contains(TEXT("Wool")));

	TestEqual(TEXT("The first morning posts one order for each thing the farm can make"), Orders->PostOrders(1), 2);
	TestEqual(TEXT("A day posts only once"), Orders->PostOrders(1), 0);
	TestEqual(TEXT("Two on the board"), Orders->GetOrders().Num(), 2);
	for (const FFarmOrder& Order : Orders->GetOrders())
	{
		const UItemDataAsset* Item = Orders->FindItem(Order.ItemID);
		if (!TestNotNull(TEXT("Asks for a real item"), Item)) return false;
		TestTrue(TEXT("Asks for at least one"), Order.Quantity >= 1);
		TestTrue(TEXT("Pays more than the shop would"), Order.Reward > Item->GetItemData().SellPrice * Order.Quantity);
		TestTrue(TEXT("Gives at least until tomorrow"), Order.DueDay >= 2 && Order.DueDay <= 4);
		TestFalse(TEXT("Someone asked"), Order.Customer.IsEmpty());
	}
	TestNotEqual(TEXT("Two different things asked for"), Orders->GetOrders()[0].ItemID, Orders->GetOrders()[1].ItemID);
	TestNotEqual(TEXT("Two different customers"), Orders->GetOrders()[0].Customer, Orders->GetOrders()[1].Customer);

	// The same seed and day post the same orders, so a loaded farm's board is the one it left.
	{
		FFarmer Twin;
		Twin.Orders->PostOrders(1);
		bool bSame = Twin.Orders->GetOrders().Num() == Orders->GetOrders().Num();
		for (int32 Index = 0; bSame && Index < Orders->GetOrders().Num(); ++Index)
		{
			const FFarmOrder& A = Orders->GetOrders()[Index];
			const FFarmOrder& B = Twin.Orders->GetOrders()[Index];
			bSame = A.ItemID == B.ItemID && A.Quantity == B.Quantity && A.Reward == B.Reward && A.DueDay == B.DueDay && A.Customer == B.Customer;
		}
		TestTrue(TEXT("Same seed, same orders"), bSame);
	}

	// Handing over: a few at a time, then the rest, which pays.
	const FFarmOrder First = Orders->GetOrders()[0];
	UItemDataAsset* Wanted = Orders->FindItem(First.ItemID);
	TestEqual(TEXT("Nothing to give with empty bags"), Orders->Deliver(0, Farmer.Bags, Farmer.Wallet), EOrderDeliveryResult::NothingToGive);
	TestEqual(TEXT("No such order"), Orders->Deliver(7, Farmer.Bags, Farmer.Wallet), EOrderDeliveryResult::NoOrder);
	if (First.Quantity > 1)
	{
		Farmer.Bags->AddItems(Wanted, 1);
		TestEqual(TEXT("One handed over"), Orders->Deliver(0, Farmer.Bags, Farmer.Wallet), EOrderDeliveryResult::Delivered);
		TestEqual(TEXT("Counted on the order"), Orders->GetOrders()[0].Delivered, 1);
		TestEqual(TEXT("Taken from the bags"), Farmer.Bags->GetQuantity(Wanted), 0);
		TestEqual(TEXT("Not paid yet"), Farmer.Wallet->GetMoney(), 0);
	}
	Farmer.Bags->AddItems(Wanted, First.Quantity + 2);
	TestEqual(TEXT("Only what's still wanted can be given"), Orders->GetDeliverableCount(0, Farmer.Bags), First.GetRemaining() - (First.Quantity > 1 ? 1 : 0));
	TestEqual(TEXT("Filling it completes it"), Orders->Deliver(0, Farmer.Bags, Farmer.Wallet), EOrderDeliveryResult::Completed);
	TestEqual(TEXT("The reward is paid"), Farmer.Wallet->GetMoney(), First.Reward);
	TestEqual(TEXT("It counts as money earned"), Farmer.Progress->GetMoneyEarned(), First.Reward);
	TestEqual(TEXT("The extra stays in the bags"), Farmer.Bags->GetQuantity(Wanted), First.Quantity > 1 ? 3 : 2);
	TestEqual(TEXT("A filled order leaves the board"), Orders->GetOrders().Num(), 1);
	TestEqual(TEXT("Counted as filled"), Orders->GetCompletedOrders(), 1);

	// Orders past their day leave in the morning; what was handed over is paid at the shop price.
	FFarmOrder& Partial = const_cast<FFarmOrder&>(Orders->GetOrders()[0]);
	Partial.DueDay = 2;
	Partial.Delivered = 1;
	const int32 PartPay = Orders->FindItem(Partial.ItemID)->GetItemData().SellPrice;
	const int32 Before = Farmer.Wallet->GetMoney();
	Orders->PostOrders(3);
	TestEqual(TEXT("One order ran out"), Orders->GetMissedOrders(), 1);
	TestEqual(TEXT("Part of it paid at the shop price"), Farmer.Wallet->GetMoney(), Before + PartPay);
	const int32 Kinds = FMath::Min(Orders->MaxOrders, Orders->GetOrderableItems().Num());
	TestEqual(TEXT("The board fills up again, one order per thing the farm can make"), Orders->GetOrders().Num(), Kinds);
	TestEqual(TEXT("The banner's count"), Orders->GetLastPosted(), Kinds);

	// A grown farm is asked for more, and for more kinds of thing.
	Farmer.Progress->SetProgress(100, 20000);
	const TSet<FName> Grown = IDs(Orders->GetOrderableItems());
	for (const TCHAR* ID : { TEXT("Carrot"), TEXT("Potato"), TEXT("Milk"), TEXT("Flour"), TEXT("Cheese"), TEXT("Cloth") })
	{
		TestTrue(*FString::Printf(TEXT("A grown farm can be asked for %s"), ID), Grown.Contains(FName(ID)));
	}
	int64 SmallValue = 0;
	for (const FFarmOrder& Order : Orders->GetOrders()) SmallValue += Order.Reward;
	Orders->RestoreState({}, 0, 0, 1234, 0);
	Orders->PostOrders(10);
	TestEqual(TEXT("A grown farm gets a full board"), Orders->GetOrders().Num(), Orders->MaxOrders);
	int64 BigValue = 0;
	for (const FFarmOrder& Order : Orders->GetOrders()) BigValue += Order.Reward;
	TestTrue(TEXT("Bigger orders for a bigger farm"), BigValue > SmallValue * 3);

	// Saving and loading keeps the board as it was.
	TArray<FFarmOrder> Saved;
	int32 Completed = 0, Missed = 0, Seed = 0, PostedDay = 0;
	Orders->GetSaveState(Saved, Completed, Missed, Seed, PostedDay);
	FFarmer Loaded;
	Loaded.Orders->RestoreState(Saved, Completed, Missed, Seed, PostedDay);
	TestEqual(TEXT("Loaded orders"), Loaded.Orders->GetOrders().Num(), Saved.Num());
	TestEqual(TEXT("Loaded seed"), Loaded.Orders->Seed, 1234);
	TestEqual(TEXT("A loaded day doesn't post again"), Loaded.Orders->PostOrders(10), 0);

	// The board in the world pins a note per open order.
	AOrderBoard* Board = Farmer.World->SpawnActor<AOrderBoard>();
	if (!TestNotNull(TEXT("A board spawns"), Board)) return false;
	Board->ShowNotes(2);
	TestEqual(TEXT("Two notes up"), Board->GetShownNotes(), 2);
	Board->ShowNotes(9);
	TestEqual(TEXT("No more notes than the board has"), Board->GetShownNotes(), 3);

	// The panel lists each order.
	UOrderBoardWidget* Panel = NewObject<UOrderBoardWidget>(GetTransientPackage());
	Panel->Initialize();
	Panel->SetOrders(Orders, Farmer.Bags, Farmer.Wallet);
	TestTrue(TEXT("The panel builds"), Panel->TakeWidget() != SNullWidget::NullWidget);
	TestEqual(TEXT("A row per order"), Panel->GetRowCount(), Orders->GetOrders().Num());
	Panel->ReleaseSlateResources(true);
	return true;
}

#endif
