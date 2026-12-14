#include "UI/ShopWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmProgressComponent.h"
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
#include "UI/FarmUIStyle.h"

namespace ShopWidgetStyle
{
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
		case EShopResult::Locked: return NSLOCTEXT("Shop", "LockedResult", "Not unlocked yet. Clear more land or sell more.");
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
	FarmUI::StyleButton(this, FarmUI::EButtonKind::Primary);
	FarmUI::SetButtonLabel(this, Label, 13.0f);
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
	FarmUI::StyleButton(this, FarmUI::EButtonKind::Tab);
	FarmUI::SetButtonLabel(this, Label, 14.0f);
}

void UShopTabButton::Choose()
{
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	if (OwnerWidget) OwnerWidget->ShowBuyTab(bBuyTab);
}

void UShopWidget::SetShop(UShopComponent* InShop, UInventoryComponent* InInventory, UCurrencyComponent* InWallet)
{
	Shop = InShop;
	Inventory = InInventory;
	Wallet = InWallet;
	Progress = InInventory ? UFarmProgressComponent::Find(InInventory->GetOwner()) : nullptr;
}

TSharedRef<SWidget> UShopWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	Tabs.Reset();
	UBorder* Background = FarmUI::MakePanel(WidgetTree);
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();

	// Header: the shop name goes on the ribbon; the shopkeeper's line and the player's money
	// sit below it.
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	UVerticalBox* TitleBlock = WidgetTree->ConstructWidget<UVerticalBox>();
	// A shopkeeper names the shop and says a line (#19); a bare stall shows the defaults.
	const FText Title = Shop && !Shop->ShopTitle.IsEmpty() ? Shop->ShopTitle : NSLOCTEXT("Shop", "Title", "Shop");
	const FText Tagline = Shop && !Shop->Greeting.IsEmpty()
		? FText::Format(NSLOCTEXT("Shop", "Greeting", "\"{0}\""), Shop->Greeting)
		: NSLOCTEXT("Shop", "Tagline", "Seeds, supplies and building blueprints");
	UTextBlock* TaglineText = FarmUI::MakeText(WidgetTree, Tagline, 14.0f, false, FarmUI::Colors::Muted);
	TaglineText->SetAutoWrapText(true);
	TitleBlock->AddChildToVerticalBox(TaglineText);
	UHorizontalBoxSlot* TitleSlot = Header->AddChildToHorizontalBox(TitleBlock);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));
	UTextBlock* Amount = nullptr;
	UWidget* Pill = FarmUI::MakeMoneyPill(WidgetTree, Amount, 18.0f);
	MoneyLabel = Amount;
	Header->AddChildToHorizontalBox(Pill)->SetVerticalAlignment(VAlign_Center);
	Content->AddChildToVerticalBox(Header);

	// Buy / Sell as a segmented control.
	UBorder* TabTrack = FarmUI::MakeCard(WidgetTree, FMargin(4.0f), FarmUI::Colors::Inset);
	UHorizontalBox* TabRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (const bool bBuyTab : { true, false })
	{
		UShopTabButton* Tab = WidgetTree->ConstructWidget<UShopTabButton>();
		Tab->Setup(this, bBuyTab, bBuyTab ? NSLOCTEXT("Shop", "BuyTab", "Buy") : NSLOCTEXT("Shop", "SellTab", "Sell"));
		TabRow->AddChildToHorizontalBox(Tab)->SetPadding(FMargin(bBuyTab ? 0.0f : 4.0f, 0.0f, 0.0f, 0.0f));
		Tabs.Add(Tab);
	}
	TabTrack->SetContent(TabRow);
	UVerticalBoxSlot* TabSlot = Content->AddChildToVerticalBox(TabTrack);
	TabSlot->SetHorizontalAlignment(HAlign_Left);
	TabSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 12.0f));

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	FarmUI::StyleScrollBox(Scroll);
	Rows =WidgetTree->ConstructWidget<UVerticalBox>();
	Scroll->AddChild(Rows);
	Content->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Footer: last trade result on the left, key hints on the right.
	Content->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 10.0f));
	UHorizontalBox* Footer = WidgetTree->ConstructWidget<UHorizontalBox>();
	StatusLabel = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 13.0f, true, FarmUI::Colors::Good);
	UHorizontalBoxSlot* StatusSlot = Footer->AddChildToHorizontalBox(StatusLabel);
	StatusSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	StatusSlot->SetVerticalAlignment(VAlign_Center);
	Footer->AddChildToHorizontalBox(FarmUI::MakeHintBar(WidgetTree, {
		{ NSLOCTEXT("Shop", "EscKey", "Esc"), NSLOCTEXT("Shop", "EscAction", "Close") } }))->SetVerticalAlignment(VAlign_Center);
	Content->AddChildToVerticalBox(Footer);

	Background->SetContent(Content);
	WidgetTree->RootWidget = FarmUI::AddTitleRibbon(WidgetTree, Background, Title);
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
	if (Progress) Progress->OnProgressChanged.AddUniqueDynamic(this, &UShopWidget::RefreshRows);
}

void UShopWidget::NativeDestruct()
{
	if (Inventory) Inventory->OnInventoryUpdated.RemoveDynamic(this, &UShopWidget::RefreshRows);
	if (Wallet) Wallet->OnMoneyChanged.RemoveDynamic(this, &UShopWidget::RefreshMoney);
	if (Progress) Progress->OnProgressChanged.RemoveDynamic(this, &UShopWidget::RefreshRows);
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
		FarmUI::StyleButton(Tab, Tab->IsBuyTab() == bShowBuy ? FarmUI::EButtonKind::TabActive : FarmUI::EButtonKind::Tab);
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
			UBorder* Empty = FarmUI::MakeCard(WidgetTree, FMargin(18.0f, 22.0f), FarmUI::Colors::Inset);
			UVerticalBox* EmptyText = WidgetTree->ConstructWidget<UVerticalBox>();
			EmptyText->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, NSLOCTEXT("Shop", "NothingToSellTitle", "Nothing to Sell Yet"), 16.0f, true))
				->SetHorizontalAlignment(HAlign_Center);
			UTextBlock* Detail = FarmUI::MakeText(WidgetTree,
				NSLOCTEXT("Shop", "NothingToSell", "Nothing to sell. The shop buys crops, grown animals, animal products and goods."), 13.0f, false, FarmUI::Colors::Muted);
			Detail->SetJustification(ETextJustify::Center);
			Detail->SetAutoWrapText(true);
			EmptyText->AddChildToVerticalBox(Detail)->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
			Empty->SetContent(EmptyText);
			Rows->AddChildToVerticalBox(Empty);
		}
	}
}

void UShopWidget::AddRow(UItemDataAsset* Item)
{
	const FItemData Data = Item->GetItemData();
	const int32 Owned = Inventory->GetQuantity(Item);
	UBorder* RowBorder = FarmUI::MakeCard(WidgetTree, FMargin(10.0f, 8.0f, 12.0f, 8.0f));
	RowBorder->SetToolTipText(Data.Description);
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	// Icon well: the item icon, or its first letter when the item has no icon yet.
	USizeBox* IconSize = WidgetTree->ConstructWidget<USizeBox>();
	IconSize->SetWidthOverride(48.0f);
	IconSize->SetHeightOverride(48.0f);
	UBorder* Well = FarmUI::MakeCard(WidgetTree, FMargin(5.0f), FarmUI::Colors::Inset);
	Well->SetHorizontalAlignment(HAlign_Center);
	Well->SetVerticalAlignment(VAlign_Center);
	if (UTexture2D* Texture = Data.Icon.LoadSynchronous())
	{
		UImage* Icon = WidgetTree->ConstructWidget<UImage>();
		Icon->SetBrushFromTexture(Texture);
		Icon->SetDesiredSizeOverride(FVector2D(38.0f, 38.0f));
		Well->SetContent(Icon);
	}
	else
	{
		Well->SetContent(FarmUI::MakeText(WidgetTree, FText::FromString(Data.DisplayName.ToString().Left(1).ToUpper()), 20.0f, true, FarmUI::Colors::Muted));
	}
	IconSize->SetContent(Well);
	Row->AddChildToHorizontalBox(IconSize)->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));

	const int32 Price = bShowBuy ? Data.BuyPrice : Data.SellPrice;
	UVerticalBox* Info = WidgetTree->ConstructWidget<UVerticalBox>();
	Info->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, Data.DisplayName, 15.0f, true));
	UHorizontalBox* Details = WidgetTree->ConstructWidget<UHorizontalBox>();
	Details->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, FText::Format(NSLOCTEXT("Shop", "Price", "${0} each"), FText::AsNumber(Price)), 13.0f, true, FarmUI::Colors::Gold));
	if (bShowBuy && Progress && !Progress->IsUnlocked(Data))
	{
		// Locked (#50): say what the player still has to do instead of how many they own.
		Details->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, FText::Format(NSLOCTEXT("Shop", "Locked", "   ·   Locked: {0}"),
			Progress->DescribeMissing(Data)), 13.0f, true, FarmUI::Colors::Danger));
	}
	else
	{
		Details->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, FText::Format(NSLOCTEXT("Shop", "Owned", "   ·   You have {0}"), FText::AsNumber(Owned)), 13.0f, false, FarmUI::Colors::Muted));
	}
	Info->AddChildToVerticalBox(Details)->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
	UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(Info);
	NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	NameSlot->SetVerticalAlignment(VAlign_Center);

	auto AddButton = [&](int32 Quantity, const FText& Label, bool bEnabled)
	{
		UShopTradeButton* Button = WidgetTree->ConstructWidget<UShopTradeButton>();
		Button->Setup(this, Item, Quantity, bShowBuy, Label);
		Button->SetIsEnabled(bEnabled);
		UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button);
		ButtonSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
		ButtonSlot->SetVerticalAlignment(VAlign_Center);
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
			AddButton(0, FText::Format(NSLOCTEXT("Shop", "SellAll", "Sell All ({0})"), FText::AsNumber(Owned)),
				Shop->CanSell(Inventory, Wallet, Item, Owned) == EShopResult::Success);
		}
	}
	RowBorder->SetContent(Row);
	Rows->AddChildToVerticalBox(RowBorder)->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 6.0f));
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
		UFarmAudioSubsystem::Play(this, EFarmSound::UIError);
		SetStatus(ShopWidgetStyle::ResultText(Result), true);
	}
	RefreshRows();
}

void UShopWidget::SetStatus(const FText& Text, bool bError)
{
	if (!StatusLabel) return;
	StatusLabel->SetText(Text);
	StatusLabel->SetColorAndOpacity(FSlateColor(bError ? FarmUI::Colors::Danger : FarmUI::Colors::Good));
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
