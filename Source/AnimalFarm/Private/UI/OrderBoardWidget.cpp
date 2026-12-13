#include "UI/OrderBoardWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/CurrencyComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/InventoryComponent.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Data/ItemDataAsset.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "InputCoreTypes.h"
#include "UI/FarmUIStyle.h"

#define LOCTEXT_NAMESPACE "Orders"

void UOrderDeliverButton::Setup(UOrderBoardWidget* InOwner, int32 InIndex, const FText& Label)
{
	OwnerWidget = InOwner;
	Index = InIndex;
	OnClicked.AddUniqueDynamic(this, &UOrderDeliverButton::Deliver);
	FarmUI::StyleButton(this, FarmUI::EButtonKind::Primary);
	FarmUI::SetButtonLabel(this, Label, 13.0f);
}

void UOrderDeliverButton::Deliver()
{
	if (OwnerWidget) OwnerWidget->RequestDelivery(Index);
}

void UOrderBoardWidget::SetOrders(UFarmOrdersComponent* InOrders, UInventoryComponent* InInventory, UCurrencyComponent* InWallet)
{
	Orders = InOrders;
	Inventory = InInventory;
	Wallet = InWallet;
}

TSharedRef<SWidget> UOrderBoardWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = FarmUI::MakePanel(WidgetTree);
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Tagline = FarmUI::MakeText(WidgetTree,
		LOCTEXT("Tagline", "The townsfolk pay well for what they need. New orders go up every morning."), 14.0f, false, FarmUI::Colors::Muted);
	Tagline->SetAutoWrapText(true);
	UHorizontalBoxSlot* TaglineSlot = Header->AddChildToHorizontalBox(Tagline);
	TaglineSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TaglineSlot->SetVerticalAlignment(VAlign_Center);
	TaglineSlot->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));
	UTextBlock* Amount = nullptr;
	UWidget* Pill = FarmUI::MakeMoneyPill(WidgetTree, Amount, 18.0f);
	MoneyLabel = Amount;
	Header->AddChildToHorizontalBox(Pill)->SetVerticalAlignment(VAlign_Center);
	Content->AddChildToVerticalBox(Header)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	FarmUI::StyleScrollBox(Scroll);
	Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	Scroll->AddChild(Rows);
	Content->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	Content->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 10.0f));
	UHorizontalBox* Footer = WidgetTree->ConstructWidget<UHorizontalBox>();
	UVerticalBox* FooterText = WidgetTree->ConstructWidget<UVerticalBox>();
	StatusLabel = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 13.0f, true, FarmUI::Colors::Good);
	FilledLabel = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 12.0f, false, FarmUI::Colors::Muted);
	FooterText->AddChildToVerticalBox(StatusLabel);
	FooterText->AddChildToVerticalBox(FilledLabel);
	UHorizontalBoxSlot* StatusSlot = Footer->AddChildToHorizontalBox(FooterText);
	StatusSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	StatusSlot->SetVerticalAlignment(VAlign_Center);
	Footer->AddChildToHorizontalBox(FarmUI::MakeHintBar(WidgetTree, {
		{ LOCTEXT("EscKey", "Esc"), LOCTEXT("EscAction", "Close") } }))->SetVerticalAlignment(VAlign_Center);
	Content->AddChildToVerticalBox(Footer);

	Background->SetContent(Content);
	WidgetTree->RootWidget = FarmUI::AddTitleRibbon(WidgetTree, Background, LOCTEXT("Title", "Order Board"));
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	RefreshMoney(Wallet ? Wallet->GetMoney() : 0);
	RefreshRows();
	return Result;
}

void UOrderBoardWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	if (Orders) Orders->OnOrdersChanged.AddUniqueDynamic(this, &UOrderBoardWidget::RefreshRows);
	if (Inventory) Inventory->OnInventoryUpdated.AddUniqueDynamic(this, &UOrderBoardWidget::RefreshRows);
	if (Wallet) Wallet->OnMoneyChanged.AddUniqueDynamic(this, &UOrderBoardWidget::RefreshMoney);
}

void UOrderBoardWidget::NativeDestruct()
{
	if (Orders) Orders->OnOrdersChanged.RemoveDynamic(this, &UOrderBoardWidget::RefreshRows);
	if (Inventory) Inventory->OnInventoryUpdated.RemoveDynamic(this, &UOrderBoardWidget::RefreshRows);
	if (Wallet) Wallet->OnMoneyChanged.RemoveDynamic(this, &UOrderBoardWidget::RefreshMoney);
	Super::NativeDestruct();
}

void UOrderBoardWidget::RefreshMoney(int32 NewTotal)
{
	if (MoneyLabel) MoneyLabel->SetText(FText::Format(LOCTEXT("Money", "${0}"), FText::AsNumber(NewTotal)));
}

void UOrderBoardWidget::RefreshRows()
{
	if (!Rows || !WidgetTree) return;
	Rows->ClearChildren();
	if (FilledLabel && Orders)
	{
		FilledLabel->SetText(FText::Format(LOCTEXT("Filled", "Orders filled: {0}"), FText::AsNumber(Orders->GetCompletedOrders())));
	}
	if (!Orders) return;
	const UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this);
	const int32 Today = Cycle ? Cycle->GetDay() : 1;
	const TArray<FFarmOrder>& Open = Orders->GetOrders();
	for (int32 Index = 0; Index < Open.Num(); ++Index) AddRow(Index, Open[Index], Today);
	if (Open.IsEmpty())
	{
		UBorder* Empty = FarmUI::MakeCard(WidgetTree, FMargin(18.0f, 22.0f), FarmUI::Colors::Inset);
		UVerticalBox* EmptyText = WidgetTree->ConstructWidget<UVerticalBox>();
		EmptyText->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, LOCTEXT("NoneTitle", "No orders right now"), 16.0f, true))
			->SetHorizontalAlignment(HAlign_Center);
		UTextBlock* Detail = FarmUI::MakeText(WidgetTree,
			LOCTEXT("NoneDetail", "Check back in the morning. Orders ask for what your farm can make, so unlocking more brings more."), 13.0f, false, FarmUI::Colors::Muted);
		Detail->SetJustification(ETextJustify::Center);
		Detail->SetAutoWrapText(true);
		EmptyText->AddChildToVerticalBox(Detail)->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		Empty->SetContent(EmptyText);
		Rows->AddChildToVerticalBox(Empty);
	}
}

void UOrderBoardWidget::AddRow(int32 Index, const FFarmOrder& Order, int32 Today)
{
	UItemDataAsset* Item = Orders->FindItem(Order.ItemID);
	const FItemData Data = Item ? Item->GetItemData() : FItemData();
	const FText ItemName = Item ? Data.DisplayName : FText::FromName(Order.ItemID);
	const int32 Owned = Item && Inventory ? Inventory->GetQuantity(Item) : 0;
	const int32 Give = Orders->GetDeliverableCount(Index, Inventory);

	UBorder* RowBorder = FarmUI::MakeCard(WidgetTree, FMargin(10.0f, 8.0f, 12.0f, 8.0f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	USizeBox* IconSize = WidgetTree->ConstructWidget<USizeBox>();
	IconSize->SetWidthOverride(52.0f);
	IconSize->SetHeightOverride(52.0f);
	UBorder* Well = FarmUI::MakeCard(WidgetTree, FMargin(5.0f), FarmUI::Colors::Inset);
	Well->SetHorizontalAlignment(HAlign_Center);
	Well->SetVerticalAlignment(VAlign_Center);
	if (UTexture2D* Texture = Item ? Data.Icon.LoadSynchronous() : nullptr)
	{
		UImage* Icon = WidgetTree->ConstructWidget<UImage>();
		Icon->SetBrushFromTexture(Texture);
		Icon->SetDesiredSizeOverride(FVector2D(42.0f, 42.0f));
		Well->SetContent(Icon);
	}
	IconSize->SetContent(Well);
	Row->AddChildToHorizontalBox(IconSize)->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));

	UVerticalBox* Info = WidgetTree->ConstructWidget<UVerticalBox>();
	Info->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, FText::Format(LOCTEXT("Wants", "{0} × {1}"),
		FText::AsNumber(Order.Quantity), ItemName), 15.0f, true));
	Info->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, FText::FromString(Order.Customer), 12.0f, false, FarmUI::Colors::Muted));

	const int32 DaysLeft = Order.DueDay - Today;
	const FText Due = DaysLeft <= 0 ? LOCTEXT("DueToday", "Due today")
		: (DaysLeft == 1 ? LOCTEXT("DueTomorrow", "Due tomorrow") : FText::Format(LOCTEXT("DueIn", "{0} days left"), FText::AsNumber(DaysLeft + 1)));
	UHorizontalBox* Details = WidgetTree->ConstructWidget<UHorizontalBox>();
	Details->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, FText::Format(LOCTEXT("Reward", "Pays ${0}"), FText::AsNumber(Order.Reward)), 13.0f, true, FarmUI::Colors::Gold));
	Details->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, FText::Format(LOCTEXT("Due", "   ·   {0}"), Due), 13.0f, true,
		DaysLeft <= 0 ? FarmUI::Colors::Danger : FarmUI::Colors::Text));
	const FText Progress = Order.Delivered > 0
		? FText::Format(LOCTEXT("Progress", "   ·   {0} of {1} brought, you have {2}"), FText::AsNumber(Order.Delivered), FText::AsNumber(Order.Quantity), FText::AsNumber(Owned))
		: FText::Format(LOCTEXT("Owned", "   ·   You have {0}"), FText::AsNumber(Owned));
	Details->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, Progress, 13.0f, false, FarmUI::Colors::Muted));
	Info->AddChildToVerticalBox(Details)->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
	UHorizontalBoxSlot* InfoSlot = Row->AddChildToHorizontalBox(Info);
	InfoSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	InfoSlot->SetVerticalAlignment(VAlign_Center);

	UOrderDeliverButton* Button = WidgetTree->ConstructWidget<UOrderDeliverButton>();
	const bool bFills = Give >= Order.GetRemaining();
	Button->Setup(this, Index, Give <= 0 ? LOCTEXT("NoneToGive", "Hand over")
		: (bFills ? LOCTEXT("Fill", "Fill order") : FText::Format(LOCTEXT("GiveN", "Hand over {0}"), FText::AsNumber(Give))));
	Button->SetIsEnabled(Give > 0);
	UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button);
	ButtonSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
	ButtonSlot->SetVerticalAlignment(VAlign_Center);

	RowBorder->SetContent(Row);
	Rows->AddChildToVerticalBox(RowBorder)->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 6.0f));
}

void UOrderBoardWidget::RequestDelivery(int32 Index)
{
	if (!Orders || !Orders->GetOrders().IsValidIndex(Index)) return;
	const FFarmOrder Order = Orders->GetOrders()[Index];
	const UItemDataAsset* Item = Orders->FindItem(Order.ItemID);
	const FText ItemName = Item ? Item->GetItemData().DisplayName : FText::FromName(Order.ItemID);
	const int32 Give = Orders->GetDeliverableCount(Index, Inventory);
	switch (Orders->Deliver(Index, Inventory, Wallet))
	{
	case EOrderDeliveryResult::Completed:
		UFarmAudioSubsystem::Play(this, EFarmSound::Coin);
		SetStatus(FText::Format(LOCTEXT("Completed", "Order filled! {0} paid ${1}."), FText::FromString(Order.Customer), FText::AsNumber(Order.Reward)));
		break;
	case EOrderDeliveryResult::Delivered:
		SetStatus(FText::Format(LOCTEXT("Delivered", "Handed over {0} {1}. {2} more to go."), FText::AsNumber(Give), ItemName,
			FText::AsNumber(Order.GetRemaining() - Give)));
		break;
	case EOrderDeliveryResult::WalletFull:
		UFarmAudioSubsystem::Play(this, EFarmSound::UIError);
		SetStatus(LOCTEXT("WalletFull", "You can't carry any more money."), true);
		break;
	default:
		UFarmAudioSubsystem::Play(this, EFarmSound::UIError);
		SetStatus(FText::Format(LOCTEXT("NothingToGive", "You don't have any {0}."), ItemName), true);
		break;
	}
	RefreshRows();
}

void UOrderBoardWidget::SetStatus(const FText& Text, bool bError)
{
	if (!StatusLabel) return;
	StatusLabel->SetText(Text);
	StatusLabel->SetColorAndOpacity(FSlateColor(bError ? FarmUI::Colors::Danger : FarmUI::Colors::Good));
}

FText UOrderBoardWidget::GetStatusText() const
{
	return StatusLabel ? StatusLabel->GetText() : FText::GetEmpty();
}

int32 UOrderBoardWidget::GetRowCount() const
{
	return Orders ? Orders->GetOrders().Num() : 0;
}

FReply UOrderBoardWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::I)
	{
		if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn())) Player->ToggleInventory();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

#undef LOCTEXT_NAMESPACE
