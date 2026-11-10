// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainHUD.h"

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

void UMainHUD::RefreshMoneyText(int32 NewTotal)
{
	if (MoneyText) MoneyText->SetText(FText::Format(NSLOCTEXT("HUD", "Money", "${0}"), FText::AsNumber(NewTotal)));
}
