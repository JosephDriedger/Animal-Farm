// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainHUD.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CurrencyComponent.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/InventoryComponent.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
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
		}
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
}

void UMainHUD::NativeDestruct()
{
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
		{ NSLOCTEXT("HUD", "HotbarSwitchKey", "Q / R"), NSLOCTEXT("HUD", "HotbarSwitchAction", "Switch") },
		{ NSLOCTEXT("HUD", "HotbarUseKey", "Space / Click"), NSLOCTEXT("HUD", "HotbarUseAction", "Use") } });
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
