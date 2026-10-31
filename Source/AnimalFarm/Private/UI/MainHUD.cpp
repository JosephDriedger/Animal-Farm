// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainHUD.h"

#include "Components/CurrencyComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/TextBlock.h"
#include "Data/ItemDataAsset.h"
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
		InventoryComponent->OnInventoryUpdated.AddDynamic(this, &UMainHUD::RefreshSlotQuantities);
		InventoryComponent->OnEquippedItemChanged.AddDynamic(this, &UMainHUD::RefreshEquippedHighlight);
		RefreshSlotQuantities();
		RefreshEquippedHighlight(InventoryComponent->GetEquippedItem());
	}

	if (CurrencyComponent)
	{
		CurrencyComponent->OnMoneyChanged.AddDynamic(this, &UMainHUD::RefreshMoneyText);
		RefreshMoneyText(CurrencyComponent->GetMoney());
	}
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

void UMainHUD::RefreshEquippedHighlight(UItemDataAsset* NewEquippedItem)
{
	if (Slot0)
	{
		Slot0->SetSelected(Slot0->Item == NewEquippedItem);
	}

	if (Slot1)
	{
		Slot1->SetSelected(Slot1->Item == NewEquippedItem);
	}
}

void UMainHUD::RefreshMoneyText(int32 NewTotal)
{
	if (!MoneyText) return;

	MoneyText->SetText(FText::AsNumber(NewTotal));
}
