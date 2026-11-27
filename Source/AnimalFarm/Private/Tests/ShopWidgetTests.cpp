#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CurrencyComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ShopComponent.h"
#include "Data/ItemDataAsset.h"
#include "UI/ShopWidget.h"

namespace ShopWidgetTests
{
	UItemDataAsset* MakeItem(FName ID, EItemType Type, int32 Buy, int32 Sell)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.DisplayName = FText::FromName(ID);
		Item->ItemData.MaxStackSize = 99;
		Item->ItemData.ItemType = Type;
		Item->ItemData.BuyPrice = Buy;
		Item->ItemData.SellPrice = Sell;
		return Item;
	}

	template <typename T>
	TArray<T*> Find(UUserWidget* Widget)
	{
		TArray<UWidget*> All;
		Widget->WidgetTree->GetAllWidgets(All);
		TArray<T*> Result;
		for (UWidget* Child : All)
		{
			if (T* Match = Cast<T>(Child)) Result.Add(Match);
		}
		return Result;
	}

	UShopTradeButton* FindTrade(UUserWidget* Widget, UItemDataAsset* Item, int32 Quantity)
	{
		for (UShopTradeButton* Button : Find<UShopTradeButton>(Widget))
		{
			if (Button->GetItem() == Item && Button->GetQuantity() == Quantity) return Button;
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopWidgetTest, "AnimalFarm.Economy.ShopUI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FShopWidgetTest::RunTest(const FString& Parameters)
{
	using namespace ShopWidgetTests;
	UShopComponent* Shop = NewObject<UShopComponent>();
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UCurrencyComponent* Wallet = NewObject<UCurrencyComponent>();
	UItemDataAsset* Seeds = MakeItem(TEXT("Seeds"), EItemType::Seed, 4, 1);
	UItemDataAsset* Barn = MakeItem(TEXT("Barn"), EItemType::BuildingBlueprint, 500, 0);
	UItemDataAsset* Wheat = MakeItem(TEXT("Wheat"), EItemType::Crop, 0, 7);
	Shop->Stock = { Seeds, Barn };
	Wallet->AddMoney(50);

	UShopWidget* Widget = NewObject<UShopWidget>();
	Widget->Initialize();
	Widget->SetShop(Shop, Inventory, Wallet);
	// Hold the Slate widget: dropping it destructs the UMG widget and unbinds its delegates.
	TSharedRef<SWidget> SlateWidget = Widget->TakeWidget();
	Widget->AddToRoot();

	TestEqual(TEXT("Buy and Sell tabs"), Find<UShopTabButton>(Widget).Num(), 2);
	TestTrue(TEXT("Opens on Buy tab"), Widget->IsBuyTabShown());
	TestEqual(TEXT("Money shown"), Widget->GetMoneyText().ToString(), FString(TEXT("$50")));
	UShopTradeButton* BuyBarn = FindTrade(Widget, Barn, 1);
	if (TestNotNull(TEXT("Blueprint row listed"), BuyBarn)) TestFalse(TEXT("Unaffordable buy disabled"), BuyBarn->GetIsEnabled());
	UShopTradeButton* BuySeeds = FindTrade(Widget, Seeds, 10);
	if (TestNotNull(TEXT("Bulk seed button"), BuySeeds))
	{
		TestTrue(TEXT("Affordable buy enabled"), BuySeeds->GetIsEnabled());
		BuySeeds->OnClicked.Broadcast();
	}
	TestEqual(TEXT("Seeds bought"), Inventory->GetQuantity(Seeds), 10);
	TestEqual(TEXT("Money total updates immediately"), Widget->GetMoneyText().ToString(), FString(TEXT("$10")));
	TestTrue(TEXT("Status reports purchase"), Widget->GetStatusText().ToString().Contains(TEXT("Bought 10")));
	UShopTradeButton* BulkAgain = FindTrade(Widget, Seeds, 10);
	if (TestNotNull(TEXT("Rows rebuilt after trade"), BulkAgain)) TestFalse(TEXT("Now unaffordable"), BulkAgain->GetIsEnabled());

	Widget->ShowBuyTab(false);
	TestFalse(TEXT("Sell tab shown"), Widget->IsBuyTabShown());
	TestNull(TEXT("Seeds not offered for sale"), FindTrade(Widget, Seeds, 1));
	Inventory->AddItems(Wheat, 3);
	UShopTradeButton* SellAll = FindTrade(Widget, Wheat, 0);
	if (TestNotNull(TEXT("Sell all listed for owned crop"), SellAll)) SellAll->OnClicked.Broadcast();
	TestEqual(TEXT("Crops sold"), Inventory->GetQuantity(Wheat), 0);
	TestEqual(TEXT("Sale money shown"), Widget->GetMoneyText().ToString(), FString(TEXT("$31")));

	Widget->RemoveFromRoot();
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
