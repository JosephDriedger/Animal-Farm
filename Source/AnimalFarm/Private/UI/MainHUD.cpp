// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainHUD.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CurrencyComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"
#include "UI/ItemSlot.h"

void UMainHUD::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			InventoryComponent = Pawn->FindComponentByClass<UInventoryComponent>();
			CurrencyComponent = Pawn->FindComponentByClass<UCurrencyComponent>();
		}
	}
	
	if (InventoryComponent)
	{
		InventoryComponent->OnInventoryUpdated.AddUniqueDynamic(this, &UMainHUD::RefreshSlotQuantities);
		InventoryComponent->OnHeldItemChanged.AddUniqueDynamic(this, &UMainHUD::RefreshHeldHighlight);
		RefreshSlotQuantities();
		RefreshHeldHighlight(InventoryComponent->GetSelectedSlot(), InventoryComponent->GetHeldItem(), 0);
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
	if (InventoryComponent)
	{
		InventoryComponent->OnInventoryUpdated.RemoveDynamic(this, &UMainHUD::RefreshSlotQuantities);
		InventoryComponent->OnHeldItemChanged.RemoveDynamic(this, &UMainHUD::RefreshHeldHighlight);
	}
	if (CurrencyComponent)
	{
		CurrencyComponent->OnMoneyChanged.RemoveDynamic(this, &UMainHUD::RefreshMoneyText);
	}
	Super::NativeDestruct();
}

void UMainHUD::RefreshSlotQuantities()
{
	if (!InventoryComponent) return;
	
	if (Slot0)
	{
		int32 Count = InventoryComponent->GetQuantity(Slot0->Item);
		Slot0->SetupSlot(Slot0->Item, Count);
	}
	
	if (Slot1)
	{
		int32 Count = InventoryComponent->GetQuantity(Slot1->Item);
		Slot1->SetupSlot(Slot1->Item, Count);
	}
}

void UMainHUD::RefreshHeldHighlight(int32 SlotIndex, UItemDataAsset* HeldItem, int32 Quantity)
{
	if (Slot0) Slot0->SetSelected(HeldItem && Slot0->Item == HeldItem);
	if (Slot1) Slot1->SetSelected(HeldItem && Slot1->Item == HeldItem);
}

void UMainHUD::CreateDefaultMoneyText()
{
	UCanvasPanel* Canvas = WidgetTree ? Cast<UCanvasPanel>(WidgetTree->RootWidget) : nullptr;
	if (!Canvas) return;

	MoneyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MoneyText"));
	FSlateFontInfo Font = MoneyText->GetFont();
	Font.Size = 28;
	MoneyText->SetFont(Font);
	MoneyText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.3f)));
	MoneyText->SetShadowOffset(FVector2D(2.0f, 2.0f));
	MoneyText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
	MoneyText->SetVisibility(ESlateVisibility::HitTestInvisible);

	UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(MoneyText);
	CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f));
	CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
	CanvasSlot->SetPosition(FVector2D(-32.0f, 24.0f));
	CanvasSlot->SetAutoSize(true);
}

void UMainHUD::RefreshMoneyText(int32 NewTotal)
{
	if (MoneyText) MoneyText->SetText(FText::Format(NSLOCTEXT("HUD", "Money", "${0}"), FText::AsNumber(NewTotal)));
}
