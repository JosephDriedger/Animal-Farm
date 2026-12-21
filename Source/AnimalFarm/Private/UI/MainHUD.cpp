// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainHUD.h"
#include "Buildings/ShippingCart.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmMilestonesComponent.h"
#include "Components/FarmOrdersComponent.h"
#include "Audio/FarmAudioSubsystem.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/InventoryComponent.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "Environment/FarmWeatherSubsystem.h"
#include "UI/InventoryWidget.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"
#include "UI/FarmUIStyle.h"

void UMainHUD::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			CurrencyComponent = Pawn->FindComponentByClass<UCurrencyComponent>();
			InventoryComponent = Pawn->FindComponentByClass<UInventoryComponent>();
			OrdersComponent = UFarmOrdersComponent::Find(Pawn);
			MilestonesComponent = UFarmMilestonesComponent::Find(Pawn);
		}
	}
	if (MilestonesComponent)
	{
		MilestonesComponent->OnMilestoneReached.AddUniqueDynamic(this, &UMainHUD::HandleMilestoneReached);
		MilestonesComponent->OnRankReached.AddUniqueDynamic(this, &UMainHUD::HandleRankReached);
	}

	if (InventoryComponent)
	{
		CreateHotbar();
		InventoryComponent->OnInventoryUpdated.AddUniqueDynamic(this, &UMainHUD::RefreshHotbar);
		InventoryComponent->OnHeldItemChanged.AddUniqueDynamic(this, &UMainHUD::RefreshHotbarHeld);
		RefreshHotbar();
	}
	
	if (CurrencyComponent)
	{
		if (!MoneyText) CreateDefaultMoneyText();
		CurrencyComponent->OnMoneyChanged.AddUniqueDynamic(this, &UMainHUD::RefreshMoneyText);
		RefreshMoneyText(CurrencyComponent->GetMoney());
	}

	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this))
	{
		CreateDayClock();
		Cycle->OnNewDay.AddUniqueDynamic(this, &UMainHUD::HandleNewDay);
		Cycle->OnAutosaved.AddUniqueDynamic(this, &UMainHUD::HandleAutosaved);
		if (!ShippedHandle.IsValid()) ShippedHandle = AShippingCart::OnShipped.AddUObject(this, &UMainHUD::HandleShipped);
		if (OrdersComponent) OrdersComponent->OnOrdersPosted.AddUniqueDynamic(this, &UMainHUD::HandleOrdersPosted);
		RefreshDayClock();
	}
}

void UMainHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshDayClock();
	if (Banner && BannerTimeLeft > 0.0f)
	{
		BannerTimeLeft -= InDeltaTime;
		// Fade out over the last half second.
		Banner->SetRenderOpacity(FMath::Clamp(BannerTimeLeft / 0.5f, 0.0f, 1.0f));
		if (BannerTimeLeft <= 0.0f)
		{
			Banner->SetVisibility(ESlateVisibility::Collapsed);
			// The next banner starts with no lines of its own.
			ShippedItems = 0;
			ShippedMoney = 0;
			SaveLine = FText::GetEmpty();
			DayLine = FText::GetEmpty();
		}
	}
	// Milestone banners wait their turn, so they never cut the day's banner short.
	if (BannerTimeLeft <= 0.0f && !QueuedBanners.IsEmpty())
	{
		const TPair<FText, FText> Next = QueuedBanners[0];
		QueuedBanners.RemoveAt(0);
		ShowBanner(Next.Key, Next.Value);
		UFarmAudioSubsystem::Play(this, EFarmSound::PromptComplete);
	}
}

void UMainHUD::HandleMilestoneReached(int32 MilestoneIndex)
{
	if (!MilestonesComponent || !MilestonesComponent->Milestones.IsValidIndex(MilestoneIndex)) return;
	const FFarmMilestone& Milestone = MilestonesComponent->Milestones[MilestoneIndex];
	QueuedBanners.Emplace(FText::Format(NSLOCTEXT("HUD", "MilestoneTitle", "Milestone: {0}"), Milestone.Title),
		FText::Format(NSLOCTEXT("HUD", "MilestoneSubtitle", "{0}   ·   +${1}"),
			UFarmMilestonesComponent::DescribeGoal(Milestone.Stat, Milestone.Target), FText::AsNumber(Milestone.Reward)));
}

void UMainHUD::HandleRankReached(int32 RankIndex)
{
	if (!MilestonesComponent || !MilestonesComponent->Ranks.IsValidIndex(RankIndex)) return;
	QueuedBanners.Emplace(FText::Format(NSLOCTEXT("HUD", "RankTitle", "New Rank: {0}"), MilestonesComponent->Ranks[RankIndex].Title),
		FText::Format(NSLOCTEXT("HUD", "RankSubtitle", "{0} milestones reached. Press J to see what's next."),
			FText::AsNumber(MilestonesComponent->GetReachedCount())));
}

void UMainHUD::CreateDayClock()
{
	UCanvasPanel* Canvas = WidgetTree ? Cast<UCanvasPanel>(WidgetTree->RootWidget) : nullptr;
	if (!Canvas || DayText) return;

	// "Day 3" over the clock, in a pill matching the money total on the other side.
	UBorder* Pill = WidgetTree->ConstructWidget<UBorder>();
	Pill->SetBrush(FarmUI::Rounded(FarmUI::Colors::CardHover, 22.0f, FarmUI::Colors::PanelOutline, 2.0f));
	Pill->SetPadding(FMargin(18.0f, 6.0f, 18.0f, 8.0f));
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	DayText = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 20.0f, true, FarmUI::Colors::Text);
	ClockText = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 14.0f, false, FarmUI::Colors::Muted);
	Column->AddChildToVerticalBox(DayText)->SetHorizontalAlignment(HAlign_Center);
	Column->AddChildToVerticalBox(ClockText)->SetHorizontalAlignment(HAlign_Center);
	SeasonText = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 13.0f, true, FarmUI::Colors::Muted);
	Column->AddChildToVerticalBox(SeasonText)->SetHorizontalAlignment(HAlign_Center);
	Pill->SetContent(Column);
	Pill->SetVisibility(ESlateVisibility::HitTestInvisible);

	UCanvasPanelSlot* PillSlot = Canvas->AddChildToCanvas(Pill);
	PillSlot->SetAnchors(FAnchors(0.0f, 0.0f));
	PillSlot->SetPosition(FVector2D(32.0f, 24.0f));
	PillSlot->SetAutoSize(true);

	// The banner announcing a new day, hidden until one starts.
	UBorder* BannerPanel = FarmUI::MakePanel(WidgetTree, FMargin(36.0f, 16.0f));
	UVerticalBox* BannerColumn = WidgetTree->ConstructWidget<UVerticalBox>();
	BannerTitle = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 30.0f, true, FarmUI::Colors::Text);
	BannerSubtitle = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 15.0f, false, FarmUI::Colors::Muted);
	BannerColumn->AddChildToVerticalBox(BannerTitle)->SetHorizontalAlignment(HAlign_Center);
	BannerColumn->AddChildToVerticalBox(BannerSubtitle)->SetHorizontalAlignment(HAlign_Center);
	BannerPanel->SetContent(BannerColumn);
	BannerPanel->SetVisibility(ESlateVisibility::Collapsed);
	Banner = BannerPanel;

	UCanvasPanelSlot* BannerSlot = Canvas->AddChildToCanvas(BannerPanel);
	// Above the middle, clear of the first-day guide along the top.
	BannerSlot->SetAnchors(FAnchors(0.5f, 0.32f));
	BannerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	BannerSlot->SetPosition(FVector2D::ZeroVector);
	BannerSlot->SetAutoSize(true);
}

void UMainHUD::RefreshDayClock()
{
	const UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this);
	if (!Cycle || !DayText || !ClockText) return;
	const FText Day = FText::Format(NSLOCTEXT("HUD", "Day", "Day {0}"), FText::AsNumber(Cycle->GetDay()));
	if (!DayText->GetText().EqualTo(Day)) DayText->SetText(Day);
	const FText Clock = Cycle->GetClockText();
	if (!ClockText->GetText().EqualTo(Clock)) ClockText->SetText(Clock);
	const UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(this);
	if (SeasonText && Weather)
	{
		const FText Season = FText::Format(NSLOCTEXT("HUD", "SeasonLine", "{0} {1}  ·  {2}"),
			UFarmWeatherSubsystem::SeasonName(Weather->GetSeason()), FText::AsNumber(UFarmWeatherSubsystem::DayOfSeason(Cycle->GetDay())),
			UFarmWeatherSubsystem::WeatherName(Weather->GetWeather()));
		if (!SeasonText->GetText().EqualTo(Season)) SeasonText->SetText(Season);
	}
}

void UMainHUD::HandleNewDay(int32 Day)
{
	if (const UFarmWeatherSubsystem* Weather = UFarmWeatherSubsystem::Get(this))
	{
		DayLine = UFarmWeatherSubsystem::DescribeDay(Weather->GetSeason(), Weather->GetWeather(), UFarmWeatherSubsystem::DayOfSeason(Day) == 1);
	}
	ShowBanner(FText::Format(NSLOCTEXT("HUD", "NewDay", "Day {0}"), FText::AsNumber(Day)),
		NSLOCTEXT("HUD", "NewDaySubtitle", "A new day on the farm"));
	// A cart may have sold before this ran; keep its line.
	RefreshBannerSubtitle(NSLOCTEXT("HUD", "NewDaySubtitle", "A new day on the farm"));
}

void UMainHUD::HandleAutosaved(int32 SlotIndex)
{
	SaveLine = FText::Format(NSLOCTEXT("HUD", "Autosaved", "Farm saved to slot {0}"), FText::AsNumber(SlotIndex + 1));
	RefreshBannerSubtitle(SaveLine);
}

void UMainHUD::HandleShipped(AShippingCart* Cart, const FShipment& Sold)
{
	if (Sold.IsEmpty()) return;
	ShippedItems += Sold.Items;
	ShippedMoney += Sold.Money;
	const FText Title = NSLOCTEXT("HUD", "ShippedTitle", "Shipped");
	// The cart sells at the start of a day, so the day banner is usually up already.
	if (BannerTimeLeft <= 0.0f) ShowBanner(Title, FText::GetEmpty());
	RefreshBannerSubtitle(FText::GetEmpty());
}

void UMainHUD::HandleOrdersPosted(int32 Posted, int32 Expired)
{
	// Only as part of the day banner: the first morning's orders go up before there is one.
	if (BannerTimeLeft > 0.0f) RefreshBannerSubtitle(FText::GetEmpty());
}

void UMainHUD::RefreshBannerSubtitle(const FText& Fallback)
{
	if (!BannerSubtitle) return;
	TArray<FText> Lines;
	if (!DayLine.IsEmpty()) Lines.Add(DayLine);
	if (ShippedItems > 0)
	{
		Lines.Add(FText::Format(NSLOCTEXT("HUD", "ShippedLine", "The shipping cart sold {0} {0}|plural(one=item,other=items) for ${1}"),
			FText::AsNumber(ShippedItems), FText::AsNumber(ShippedMoney)));
	}
	// Today's new orders, whichever of the day and the board spoke first.
	const UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this);
	if (OrdersComponent && Cycle && OrdersComponent->GetPostedDay() == Cycle->GetDay() && OrdersComponent->GetLastPosted() > 0)
	{
		Lines.Add(FText::Format(NSLOCTEXT("HUD", "OrdersLine", "{0} new {0}|plural(one=order,other=orders) on the board"),
			FText::AsNumber(OrdersComponent->GetLastPosted())));
	}
	if (!SaveLine.IsEmpty()) Lines.Add(SaveLine);
	BannerSubtitle->SetText(Lines.IsEmpty() ? Fallback : FText::Join(NSLOCTEXT("HUD", "LineSeparator", "  ·  "), Lines));
}

void UMainHUD::ShowBanner(const FText& Title, const FText& Subtitle)
{
	if (!Banner || !BannerTitle || !BannerSubtitle) return;
	BannerTitle->SetText(Title);
	BannerSubtitle->SetText(Subtitle);
	Banner->SetRenderOpacity(1.0f);
	Banner->SetVisibility(ESlateVisibility::HitTestInvisible);
	BannerTimeLeft = 4.0f;
}

void UMainHUD::NativeDestruct()
{
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this))
	{
		Cycle->OnNewDay.RemoveDynamic(this, &UMainHUD::HandleNewDay);
		Cycle->OnAutosaved.RemoveDynamic(this, &UMainHUD::HandleAutosaved);
	}
	if (OrdersComponent) OrdersComponent->OnOrdersPosted.RemoveDynamic(this, &UMainHUD::HandleOrdersPosted);
	if (MilestonesComponent)
	{
		MilestonesComponent->OnMilestoneReached.RemoveDynamic(this, &UMainHUD::HandleMilestoneReached);
		MilestonesComponent->OnRankReached.RemoveDynamic(this, &UMainHUD::HandleRankReached);
	}
	AShippingCart::OnShipped.Remove(ShippedHandle);
	ShippedHandle.Reset();
	if (CurrencyComponent)
	{
		CurrencyComponent->OnMoneyChanged.RemoveDynamic(this, &UMainHUD::RefreshMoneyText);
	}
	if (InventoryComponent)
	{
		InventoryComponent->OnInventoryUpdated.RemoveDynamic(this, &UMainHUD::RefreshHotbar);
		InventoryComponent->OnHeldItemChanged.RemoveDynamic(this, &UMainHUD::RefreshHotbarHeld);
	}
	Super::NativeDestruct();
}

void UMainHUD::CreateHotbar()
{
	UCanvasPanel* Canvas = WidgetTree ? Cast<UCanvasPanel>(WidgetTree->RootWidget) : nullptr;
	if (!Canvas || !HotbarButtons.IsEmpty()) return;

	// A parchment strip of slots along the bottom, with the keys that work it underneath.
	UBorder* Panel = FarmUI::MakePanel(WidgetTree, FMargin(14.0f, 12.0f));
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	const int32 Count = FMath::Min(UInventoryComponent::HotbarSize, InventoryComponent->GetCapacity());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UInventorySlotButton* Button = WidgetTree->ConstructWidget<UInventorySlotButton>();
		Button->Setup(InventoryComponent, Index, nullptr, FVector2D(92.0f, 84.0f));
		Row->AddChildToHorizontalBox(Button)->SetPadding(FMargin(3.0f, 0.0f));
		HotbarButtons.Add(Button);
	}
	Content->AddChildToVerticalBox(Row);
	UHorizontalBox* Hints = FarmUI::MakeHintBar(WidgetTree, {
		{ NSLOCTEXT("HUD", "HotbarPickKey", "1-8"), NSLOCTEXT("HUD", "HotbarPickAction", "Hold") },
		{ NSLOCTEXT("HUD", "HotbarSwitchKey", "Wheel"), NSLOCTEXT("HUD", "HotbarSwitchAction", "Switch") },
		{ NSLOCTEXT("HUD", "HotbarUseKey", "Space / Click"), NSLOCTEXT("HUD", "HotbarUseAction", "Use") },
		{ NSLOCTEXT("HUD", "JournalKey", "J"), NSLOCTEXT("HUD", "JournalAction", "Journal") } });
	Content->AddChildToVerticalBox(Hints)->SetPadding(FMargin(4.0f, 8.0f, 0.0f, 0.0f));
	Panel->SetContent(Content);
	// Shows only: clicks go through to the game, where the mouse is the tool button.
	Panel->SetVisibility(ESlateVisibility::HitTestInvisible);

	UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Panel);
	CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	CanvasSlot->SetAlignment(FVector2D(0.5f, 1.0f));
	CanvasSlot->SetPosition(FVector2D(0.0f, -20.0f));
	CanvasSlot->SetAutoSize(true);
}

void UMainHUD::RefreshHotbar()
{
	for (UInventorySlotButton* Button : HotbarButtons)
	{
		if (Button) Button->Refresh();
	}
}

void UMainHUD::RefreshHotbarHeld(int32 SlotIndex, UItemDataAsset* Item, int32 Quantity)
{
	RefreshHotbar();
}

void UMainHUD::CreateDefaultMoneyText()
{
	UCanvasPanel* Canvas = WidgetTree ? Cast<UCanvasPanel>(WidgetTree->RootWidget) : nullptr;
	if (!Canvas) return;

	// Gold coin and amount in a dark pill, matching the shop header.
	UTextBlock* Amount = nullptr;
	UWidget* Pill = FarmUI::MakeMoneyPill(WidgetTree, Amount, 22.0f);
	MoneyText = Amount;
	Pill->SetVisibility(ESlateVisibility::HitTestInvisible);

	UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Pill);
	CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f));
	CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
	CanvasSlot->SetPosition(FVector2D(-32.0f, 24.0f));
	CanvasSlot->SetAutoSize(true);
}

void UMainHUD::RefreshMoneyText(int32 NewTotal)
{
	if (MoneyText) MoneyText->SetText(FText::Format(NSLOCTEXT("HUD", "Money", "${0}"), FText::AsNumber(NewTotal)));
}
