#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CurrencyComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ShopComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemCatalog.h"
#include "UI/InventoryWidget.h"
#include "UI/StorageWidget.h"

namespace StorageShopTests
{
	UItemDataAsset* MakeItem(FName ID, int32 StackLimit, EItemType Type = EItemType::Seed, int32 Buy = 0, int32 Sell = 0)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.DisplayName = FText::FromName(ID);
		Item->ItemData.MaxStackSize = StackLimit;
		Item->ItemData.ItemType = Type;
		Item->ItemData.BuyPrice = Buy;
		Item->ItemData.SellPrice = Sell;
		return Item;
	}

	void Expect(FAutomationTestBase& Test, const TCHAR* What, EShopResult Actual, EShopResult Expected)
	{
		Test.TestEqual(What, UEnum::GetValueAsString(Actual), UEnum::GetValueAsString(Expected));
	}

	UInventorySlotButton* FindSlot(UInventoryWidget* Panel, int32 Wanted)
	{
		TArray<UWidget*> Widgets;
		Panel->WidgetTree->GetAllWidgets(Widgets);
		int32 Index = 0;
		for (UWidget* Child : Widgets)
		{
			if (UInventorySlotButton* Button = Cast<UInventorySlotButton>(Child))
			{
				if (Index++ == Wanted) return Button;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurrencyTest, "AnimalFarm.Economy.Currency",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCurrencyTest::RunTest(const FString& Parameters)
{
	UCurrencyComponent* Wallet = NewObject<UCurrencyComponent>();
	TestEqual(TEXT("Starts empty before BeginPlay"), Wallet->GetMoney(), 0);
	TestFalse(TEXT("Zero add rejected"), Wallet->AddMoney(0));
	TestFalse(TEXT("Negative add rejected"), Wallet->AddMoney(-5));
	TestTrue(TEXT("Add money"), Wallet->AddMoney(50));
	TestFalse(TEXT("Overspend rejected"), Wallet->TrySpend(51));
	TestEqual(TEXT("Failed spend leaves total"), Wallet->GetMoney(), 50);
	TestTrue(TEXT("Exact spend allowed"), Wallet->TrySpend(50));
	TestEqual(TEXT("Spent to zero"), Wallet->GetMoney(), 0);
	TestTrue(TEXT("Fill to max"), Wallet->AddMoney(MAX_int32));
	TestFalse(TEXT("Overflow rejected"), Wallet->AddMoney(1));
	TestEqual(TEXT("Overflow leaves total"), Wallet->GetMoney(), MAX_int32);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStorageTransferTest, "AnimalFarm.Storage.Transfer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FStorageTransferTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Player = NewObject<UInventoryComponent>();
	UStorageComponent* Storage = NewObject<UStorageComponent>();
	UItemDataAsset* Seeds = StorageShopTests::MakeItem(TEXT("Seeds"), 10);
	UItemDataAsset* Tool = StorageShopTests::MakeItem(TEXT("Tool"), 1, EItemType::Tool);
	TestEqual(TEXT("Storage has its own capacity"), Storage->GetCapacity(), 30);
	TestEqual(TEXT("Empty inventory space"), Player->GetAddableQuantity(Seeds), 200);
	Player->AddItems(Seeds, 13);
	TestEqual(TEXT("Space counts partial stacks"), Player->GetAddableQuantity(Seeds), 187);
	TestEqual(TEXT("Null item has no space"), Player->GetAddableQuantity(nullptr), 0);

	TestEqual(TEXT("Transfer part of a stack"), Player->TransferTo(Storage, 0, 4), 4);
	TestEqual(TEXT("Source reduced"), Player->GetQuantity(Seeds), 9);
	TestEqual(TEXT("Target increased"), Storage->GetQuantity(Seeds), 4);
	TestEqual(TEXT("Transfer is capped at slot quantity"), Player->TransferTo(Storage, 1, 100), 3);
	TestEqual(TEXT("Units conserved"), Player->GetQuantity(Seeds) + Storage->GetQuantity(Seeds), 13);
	TestEqual(TEXT("Self transfer rejected"), Player->TransferTo(Player, 0, 1), 0);
	TestEqual(TEXT("Null target rejected"), Player->TransferTo(nullptr, 0, 1), 0);
	TestEqual(TEXT("Empty slot rejected"), Player->TransferTo(Storage, 5, 1), 0);
	TestEqual(TEXT("Nonpositive quantity rejected"), Player->TransferTo(Storage, 0, 0), 0);

	// A full target keeps the remainder in the source slot.
	UInventoryComponent* Full = NewObject<UInventoryComponent>();
	Full->AddItems(Tool, 20);
	TestEqual(TEXT("Full target accepts nothing"), Storage->TransferTo(Full, 0, 7), 0);
	TestEqual(TEXT("Rejected transfer keeps items"), Storage->GetQuantity(Seeds), 7);
	Full->RemoveItem(Tool);
	Full->AddItems(Seeds, 5);
	TestEqual(TEXT("Partial transfer into remaining space"), Storage->TransferTo(Full, 0, 7), 5);
	TestEqual(TEXT("Remainder stays in storage"), Storage->GetQuantity(Seeds), 2);

	// Clicking a slot in the storage panel moves the whole stack.
	UStorageComponent* Chest = NewObject<UStorageComponent>();
	UInventoryComponent* Bag = NewObject<UInventoryComponent>();
	Bag->AddItems(Seeds, 6);
	UStorageWidget* Widget = NewObject<UStorageWidget>();
	Widget->Initialize();
	Widget->SetInventories(Bag, Chest);
	Widget->TakeWidget();
	if (TestNotNull(TEXT("Player panel built"), Widget->GetPlayerPanel()) && TestNotNull(TEXT("Storage panel built"), Widget->GetStoragePanel()))
	{
		UInventorySlotButton* BagSlot = StorageShopTests::FindSlot(Widget->GetPlayerPanel(), 0);
		if (TestNotNull(TEXT("Player slot exists"), BagSlot)) BagSlot->OnClicked.Broadcast();
		TestEqual(TEXT("Click stores stack"), Chest->GetQuantity(Seeds), 6);
		TestEqual(TEXT("Player stack emptied"), Bag->GetQuantity(Seeds), 0);
		UInventorySlotButton* ChestSlot = StorageShopTests::FindSlot(Widget->GetStoragePanel(), 0);
		if (TestNotNull(TEXT("Storage slot exists"), ChestSlot)) ChestSlot->OnClicked.Broadcast();
		TestEqual(TEXT("Click takes stack back"), Bag->GetQuantity(Seeds), 6);
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopTransactionTest, "AnimalFarm.Economy.BuyAndSell",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FShopTransactionTest::RunTest(const FString& Parameters)
{
	UShopComponent* Shop = NewObject<UShopComponent>();
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UCurrencyComponent* Wallet = NewObject<UCurrencyComponent>();
	UItemDataAsset* Seeds = StorageShopTests::MakeItem(TEXT("Seeds"), 10, EItemType::Seed, 5, 1);
	UItemDataAsset* Crop = StorageShopTests::MakeItem(TEXT("Crop"), 10, EItemType::Crop, 0, 12);
	UItemDataAsset* Tool = StorageShopTests::MakeItem(TEXT("Tool"), 1, EItemType::Tool, 30, 10);
	Shop->Stock = { Seeds, Crop, Tool };
	Wallet->AddMoney(100);

	StorageShopTests::Expect(*this, TEXT("Invalid quantity"), Shop->Buy(Inventory, Wallet, Seeds, 0), EShopResult::InvalidRequest);
	StorageShopTests::Expect(*this, TEXT("Missing wallet"), Shop->Buy(Inventory, nullptr, Seeds, 1), EShopResult::InvalidRequest);
	StorageShopTests::Expect(*this, TEXT("Crops are not sold to the player"), Shop->Buy(Inventory, Wallet, Crop, 1), EShopResult::NotForSale);
	StorageShopTests::Expect(*this, TEXT("Tools are not a buyable type"), Shop->Buy(Inventory, Wallet, Tool, 1), EShopResult::NotForSale);
	StorageShopTests::Expect(*this, TEXT("Unstocked item rejected"), Shop->Buy(Inventory, Wallet, StorageShopTests::MakeItem(TEXT("Other"), 10, EItemType::Seed, 1), 1), EShopResult::NotForSale);
	StorageShopTests::Expect(*this, TEXT("Too expensive"), Shop->Buy(Inventory, Wallet, Seeds, 21), EShopResult::InsufficientFunds);
	TestEqual(TEXT("Failed purchase keeps money"), Wallet->GetMoney(), 100);
	StorageShopTests::Expect(*this, TEXT("Buy uses item price"), Shop->Buy(Inventory, Wallet, Seeds, 12), EShopResult::Success);
	TestEqual(TEXT("Money deducted"), Wallet->GetMoney(), 40);
	TestEqual(TEXT("Items added"), Inventory->GetQuantity(Seeds), 12);

	// Space: fill every slot with one-per-slot tools except partial seed stacks.
	UInventoryComponent* Cramped = NewObject<UInventoryComponent>();
	Cramped->AddItems(Tool, 19);
	Cramped->AddItems(Seeds, 8);
	StorageShopTests::Expect(*this, TEXT("More than remaining space rejected"), Shop->Buy(Cramped, Wallet, Seeds, 3), EShopResult::InsufficientSpace);
	TestEqual(TEXT("No partial purchase"), Cramped->GetQuantity(Seeds), 8);
	TestEqual(TEXT("No charge for rejected purchase"), Wallet->GetMoney(), 40);
	StorageShopTests::Expect(*this, TEXT("Purchase fills remaining space"), Shop->Buy(Cramped, Wallet, Seeds, 2), EShopResult::Success);

	StorageShopTests::Expect(*this, TEXT("Seeds cannot be sold back"), Shop->Sell(Inventory, Wallet, Seeds, 1), EShopResult::NotSellable);
	StorageShopTests::Expect(*this, TEXT("Cannot sell unowned crop"), Shop->Sell(Inventory, Wallet, Crop, 1), EShopResult::InsufficientItems);
	Inventory->AddItems(Crop, 3);
	StorageShopTests::Expect(*this, TEXT("Cannot oversell"), Shop->Sell(Inventory, Wallet, Crop, 4), EShopResult::InsufficientItems);
	TestEqual(TEXT("Oversell keeps items"), Inventory->GetQuantity(Crop), 3);
	const int32 Before = Wallet->GetMoney();
	StorageShopTests::Expect(*this, TEXT("Sell crop"), Shop->Sell(Inventory, Wallet, Crop, 3), EShopResult::Success);
	TestEqual(TEXT("Sale pays item price"), Wallet->GetMoney(), Before + 36);
	TestEqual(TEXT("Sold items removed"), Inventory->GetQuantity(Crop), 0);

	UCurrencyComponent* Rich = NewObject<UCurrencyComponent>();
	Rich->AddMoney(MAX_int32 - 10);
	Inventory->AddItems(Crop, 1);
	StorageShopTests::Expect(*this, TEXT("Sale past max money rejected"), Shop->Sell(Inventory, Rich, Crop, 1), EShopResult::WalletFull);
	TestEqual(TEXT("Rejected sale keeps item"), Inventory->GetQuantity(Crop), 1);

	UItemDataAsset* Gift = StorageShopTests::MakeItem(TEXT("Gift"), 10, EItemType::Seed, 0);
	Shop->Stock.Add(Gift);
	UCurrencyComponent* Broke = NewObject<UCurrencyComponent>();
	StorageShopTests::Expect(*this, TEXT("Free items need no money"), Shop->Buy(Inventory, Broke, Gift, 2), EShopResult::Success);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopCatalogTest, "AnimalFarm.Economy.CatalogPrices",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FShopCatalogTest::RunTest(const FString& Parameters)
{
	UItemCatalog* Catalog = LoadObject<UItemCatalog>(nullptr, TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (!TestNotNull(TEXT("Saved catalog loads"), Catalog)) return false;
	UShopComponent* Shop = NewObject<UShopComponent>();
	Shop->Catalog = Catalog;
	const TArray<UItemDataAsset*> ForSale = Shop->GetBuyableItems();
	TestTrue(TEXT("Catalog provides stock"), ForSale.Num() > 0);
	for (UItemDataAsset* Item : ForSale)
	{
		TestTrue(*FString::Printf(TEXT("%s is a buyable type"), *Item->GetItemData().ItemID.ToString()),
			Shop->BuyableTypes.Contains(Item->GetItemData().ItemType));
	}
	UItemDataAsset* Seed = Catalog->FindItem(TEXT("WheatSeed"));
	UItemDataAsset* Wheat = Catalog->FindItem(TEXT("Wheat"));
	if (!TestNotNull(TEXT("Wheat seed exists"), Seed) || !TestNotNull(TEXT("Wheat exists"), Wheat)) return false;
	TestTrue(TEXT("Seed is for sale"), Shop->IsForSale(Seed));
	TestTrue(TEXT("Wheat is bought back"), Shop->WillBuy(Wheat));
	TestFalse(TEXT("Wheat is not for sale"), Shop->IsForSale(Wheat));

	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UCurrencyComponent* Wallet = NewObject<UCurrencyComponent>();
	const int64 Cost = UShopComponent::GetBuyTotal(Seed, 3);
	TestEqual(TEXT("Total uses table price"), Cost, static_cast<int64>(Seed->GetItemData().BuyPrice) * 3);
	Wallet->AddMoney(Cost);
	StorageShopTests::Expect(*this, TEXT("Buy at table price"), Shop->Buy(Inventory, Wallet, Seed, 3), EShopResult::Success);
	TestEqual(TEXT("Exact funds spent"), Wallet->GetMoney(), 0);
	Inventory->AddItems(Wheat, 2);
	StorageShopTests::Expect(*this, TEXT("Sell at table price"), Shop->Sell(Inventory, Wallet, Wheat, 2), EShopResult::Success);
	TestEqual(TEXT("Sale paid from table"), static_cast<int64>(Wallet->GetMoney()), UShopComponent::GetSellTotal(Wheat, 2));
	return true;
}

#endif
