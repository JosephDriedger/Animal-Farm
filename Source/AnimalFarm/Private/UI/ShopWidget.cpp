#include "UI/ShopWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/CurrencyComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/InventoryComponent.h"
#include "Components/ScrollBox.h"
#include "Components/ShopComponent.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Data/ItemDataAsset.h"
#include "InputCoreTypes.h"

namespace ShopWidgetStyle
{
	const FLinearColor Panel(0.025f, 0.04f, 0.045f, 0.98f);
	const FLinearColor Row(0.08f, 0.1f, 0.12f, 1.0f);
	const FLinearColor ActiveTab(0.25f, 0.65f, 0.3f);
	const FLinearColor IdleTab(0.12f, 0.15f, 0.18f);

	UTextBlock* Text(UWidgetTree* Tree, const FText& Value, int32 Size)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>();
		Block->SetText(Value);
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = Size;
		Block->SetFont(Font);
		return Block;
	}

	FText ResultText(EShopResult Result)
	{
		switch (Result)
		{
		case EShopResult::Success: return NSLOCTEXT("Shop", "Success", "Done.");
		case EShopResult::NotForSale: return NSLOCTEXT("Shop", "NotForSale", "That isn't for sale here.");
		case EShopResult::NotSellable: return NSLOCTEXT("Shop", "NotSellable", "The shop doesn't buy that.");
		case EShopResult::InsufficientFunds: return NSLOCTEXT("Shop", "Funds", "Not enough money.");
		case EShopResult::InsufficientSpace: return NSLOCTEXT("Shop", "Space", "Not enough inventory space.");
		case EShopResult::InsufficientItems: return NSLOCTEXT("Shop", "Items", "You don't have enough of that.");
		case EShopResult::WalletFull: return NSLOCTEXT("Shop", "WalletFull", "You can't carry any more money.");
		default: return NSLOCTEXT("Shop", "Invalid", "That trade isn't possible.");
		}
	}
}

void UShopTradeButton::Setup(UShopWidget* InOwner, UItemDataAsset* InItem, int32 InQuantity, bool bInBuy, const FText& Label)
{
	OwnerWidget = InOwner;
	Item = InItem;
	Quantity = InQuantity;
	bBuy = bInBuy;
	OnClicked.AddUniqueDynamic(this, &UShopTradeButton::Trade);
	UTextBlock* Text = NewObject<UTextBlock>(this);
	Text->SetText(Label);
	SetContent(Text);
}

void UShopTradeButton::Trade()
{
	if (OwnerWidget) OwnerWidget->RequestTrade(Item, Quantity, bBuy);
}

void UShopTabButton::Setup(UShopWidget* InOwner, bool bInBuyTab, const FText& Label)
{
	OwnerWidget = InOwner;
	bBuyTab = bInBuyTab;
	OnClicked.AddUniqueDynamic(this, &UShopTabButton::Choose);
	UTextBlock* Text = NewObject<UTextBlock>(this);
	Text->SetText(Label);
	SetContent(Text);
}

void UShopTabButton::Choose()
{
	if (OwnerWidget) OwnerWidget->ShowBuyTab(bBuyTab);
}

void UShopWidget::SetShop(UShopComponent* InShop, UInventoryComponent* InInventory, UCurrencyComponent* InWallet)
{
	Shop = InShop;
	Inventory = InInventory;
	Wallet = InWallet;
}

TSharedRef<SWidget> UShopWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	Tabs.Reset();
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(ShopWidgetStyle::Panel);
	Background->SetPadding(FMargin(20.0f));
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	Header->AddChildToHorizontalBox(ShopWidgetStyle::Text(WidgetTree, NSLOCTEXT("Shop", "Title", "Shop"), 22))
		->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MoneyLabel = ShopWidgetStyle::Text(WidgetTree, FText::GetEmpty(), 20);
	Header->AddChildToHorizontalBox(MoneyLabel)->SetVerticalAlignment(VAlign_Center);
	Content->AddChildToVerticalBox(Header);

	UHorizontalBox* TabRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (const bool bBuyTab : { true, false })
	{
		UShopTabButton* Tab = WidgetTree->ConstructWidget<UShopTabButton>();
		Tab->Setup(this, bBuyTab, bBuyTab ? NSLOCTEXT("Shop", "BuyTab", "Buy") : NSLOCTEXT("Shop", "SellTab", "Sell"));
		TabRow->AddChildToHorizontalBox(Tab)->SetPadding(FMargin(0.0f, 10.0f, 8.0f, 10.0f));
		Tabs.Add(Tab);
	}
	Content->AddChildToVerticalBox(TabRow);

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	Scroll->AddChild(Rows);
	Content->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	StatusLabel = ShopWidgetStyle::Text(WidgetTree, NSLOCTEXT("Shop", "Hint", "Esc: close"), 12);
	Content->AddChildToVerticalBox(StatusLabel)->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));

	Background->SetContent(Content);
	WidgetTree->RootWidget = Background;
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	RefreshMoney(Wallet ? Wallet->GetMoney() : 0);
	RefreshRows();
	return Result;
}

void UShopWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	if (Inventory) Inventory->OnInventoryUpdated.AddUniqueDynamic(this, &UShopWidget::RefreshRows);
	if (Wallet) Wallet->OnMoneyChanged.AddUniqueDynamic(this, &UShopWidget::RefreshMoney);
}

void UShopWidget::NativeDestruct()
{
	if (Inventory) Inventory->OnInventoryUpdated.RemoveDynamic(this, &UShopWidget::RefreshRows);
	if (Wallet) Wallet->OnMoneyChanged.RemoveDynamic(this, &UShopWidget::RefreshMoney);
	Super::NativeDestruct();
}

void UShopWidget::ShowBuyTab(bool bBuy)
{
	bShowBuy = bBuy;
	RefreshRows();
}

void UShopWidget::RefreshMoney(int32 NewTotal)
{
	if (MoneyLabel) MoneyLabel->SetText(FText::Format(NSLOCTEXT("Shop", "Money", "${0}"), FText::AsNumber(NewTotal)));
	// Affordability changes with money, so re-evaluate which buttons are enabled.
	RefreshRows();
}

void UShopWidget::RefreshRows()
{
	for (UShopTabButton* Tab : Tabs)
	{
		Tab->SetBackgroundColor(Tab->IsBuyTab() == bShowBuy ? ShopWidgetStyle::ActiveTab : ShopWidgetStyle::IdleTab);
	}
	if (!Rows || !WidgetTree) return;
	Rows->ClearChildren();
	if (!Shop || !Inventory)
	{
		return;
	}
	if (bShowBuy)
	{
		for (UItemDataAsset* Item : Shop->GetBuyableItems()) AddRow(Item);
	}
	else
	{
		TArray<UItemDataAsset*> Seen;
		for (const FInventoryStack& Stack : Inventory->GetSlots())
		{
			if (Stack.Item && Shop->WillBuy(Stack.Item) && !Seen.Contains(Stack.Item))
			{
				Seen.Add(Stack.Item);
				AddRow(Stack.Item);
			}
		}
		if (Seen.IsEmpty())
		{
			Rows->AddChildToVerticalBox(ShopWidgetStyle::Text(WidgetTree,
				NSLOCTEXT("Shop", "NothingToSell", "Nothing to sell. The shop buys crops, grown animals and animal products."), 14));
		}
	}
}

void UShopWidget::AddRow(UItemDataAsset* Item)
{
	const FItemData Data = Item->GetItemData();
	const int32 Owned = Inventory->GetQuantity(Item);
	UBorder* RowBorder = WidgetTree->ConstructWidget<UBorder>();
	RowBorder->SetBrushColor(ShopWidgetStyle::Row);
	RowBorder->SetPadding(FMargin(8.0f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	UImage* Icon = WidgetTree->ConstructWidget<UImage>();
	Icon->SetDesiredSizeOverride(FVector2D(36.0f, 36.0f));
	Icon->SetBrushFromTexture(Data.Icon.LoadSynchronous());
	Row->AddChildToHorizontalBox(Icon)->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));

	const int32 Price = bShowBuy ? Data.BuyPrice : Data.SellPrice;
	UTextBlock* Name = ShopWidgetStyle::Text(WidgetTree, FText::Format(NSLOCTEXT("Shop", "RowLabel", "{0}\n${1} each · You have {2}"),
		Data.DisplayName, FText::AsNumber(Price), FText::AsNumber(Owned)), 13);
	Name->SetToolTipText(Data.Description);
	UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(Name);
	NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	NameSlot->SetVerticalAlignment(VAlign_Center);

	auto AddButton = [&](int32 Quantity, const FText& Label, bool bEnabled)
	{
		UShopTradeButton* Button = WidgetTree->ConstructWidget<UShopTradeButton>();
		Button->Setup(this, Item, Quantity, bShowBuy, Label);
		Button->SetIsEnabled(bEnabled);
		Row->AddChildToHorizontalBox(Button)->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
	};
	if (bShowBuy)
	{
		const int32 Bulk = FMath::Clamp(Data.MaxStackSize, 1, 10);
		AddButton(1, NSLOCTEXT("Shop", "Buy1", "Buy 1"), Shop->CanBuy(Inventory, Wallet, Item, 1) == EShopResult::Success);
		if (Bulk > 1)
		{
			AddButton(Bulk, FText::Format(NSLOCTEXT("Shop", "BuyN", "Buy {0}"), FText::AsNumber(Bulk)),
				Shop->CanBuy(Inventory, Wallet, Item, Bulk) == EShopResult::Success);
		}
	}
	else
	{
		AddButton(1, NSLOCTEXT("Shop", "Sell1", "Sell 1"), Shop->CanSell(Inventory, Wallet, Item, 1) == EShopResult::Success);
		if (Owned > 1)
		{
			AddButton(0, FText::Format(NSLOCTEXT("Shop", "SellAll", "Sell all ({0})"), FText::AsNumber(Owned)),
				Shop->CanSell(Inventory, Wallet, Item, Owned) == EShopResult::Success);
		}
	}
	RowBorder->SetContent(Row);
	Rows->AddChildToVerticalBox(RowBorder)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
}

void UShopWidget::RequestTrade(UItemDataAsset* Item, int32 Quantity, bool bBuy)
{
	if (!Shop || !Inventory || !Item) return;
	const int32 Amount = Quantity > 0 ? Quantity : Inventory->GetQuantity(Item);
	const EShopResult Result = bBuy ? Shop->Buy(Inventory, Wallet, Item, Amount) : Shop->Sell(Inventory, Wallet, Item, Amount);
	if (Result == EShopResult::Success)
	{
		const int64 Total = bBuy ? UShopComponent::GetBuyTotal(Item, Amount) : UShopComponent::GetSellTotal(Item, Amount);
		SetStatus(FText::Format(bBuy ? NSLOCTEXT("Shop", "Bought", "Bought {0} × {1} for ${2}.") : NSLOCTEXT("Shop", "Sold", "Sold {0} × {1} for ${2}."),
			FText::AsNumber(Amount), Item->GetItemData().DisplayName, FText::AsNumber(Total)));
	}
	else
	{
		SetStatus(ShopWidgetStyle::ResultText(Result));
	}
	RefreshRows();
}

void UShopWidget::SetStatus(const FText& Text)
{
	if (StatusLabel) StatusLabel->SetText(Text);
}

FText UShopWidget::GetMoneyText() const
{
	return MoneyLabel ? MoneyLabel->GetText() : FText::GetEmpty();
}

FText UShopWidget::GetStatusText() const
{
	return StatusLabel ? StatusLabel->GetText() : FText::GetEmpty();
}

FReply UShopWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::I)
	{
		if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn())) Player->ToggleInventory();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}
