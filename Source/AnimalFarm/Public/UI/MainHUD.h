// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MainHUD.generated.h"

class UCurrencyComponent;
class UInventoryComponent;
class UItemDataAsset;
class UItemSlot;
class UTextBlock;

/**
 * Always-on HUD: quick item slots, the held-item highlight and the money total.
 */
UCLASS()
class ANIMALFARM_API UMainHUD : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshSlotQuantities();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshHeldHighlight(int32 SlotIndex, UItemDataAsset* HeldItem, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshMoneyText(int32 NewTotal);
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UItemSlot> Slot0;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UItemSlot> Slot1;

	// Optional: add a TextBlock named MoneyText to WBP_MainHUD to show the money total.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MoneyText;
	
private:
	
	UPROPERTY()
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY()
	TObjectPtr<UCurrencyComponent> CurrencyComponent;
};
