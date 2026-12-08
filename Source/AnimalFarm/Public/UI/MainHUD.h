// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MainHUD.generated.h"

class UCurrencyComponent;
class UInventoryComponent;
class UInventorySlotButton;
class UItemDataAsset;
class UTextBlock;

/**
 * Always-on HUD: the money total and the hotbar.
 */
UCLASS()
class ANIMALFARM_API UMainHUD : public UUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshMoneyText(int32 NewTotal);

	// Optional: add a TextBlock named MoneyText to WBP_MainHUD to place and style the money
	// total yourself. Without one, a default label is added to the top-right of the HUD.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MoneyText;

private:

	/** Adds a default money label when the HUD Blueprint does not provide MoneyText. */
	void CreateDefaultMoneyText();

	/** Adds the hotbar along the bottom: the first inventory slots, with the held one lit. */
	void CreateHotbar();

	UFUNCTION()
	void RefreshHotbar();

	UFUNCTION()
	void RefreshHotbarHeld(int32 SlotIndex, UItemDataAsset* Item, int32 Quantity);

	UPROPERTY()
	TObjectPtr<UCurrencyComponent> CurrencyComponent;

	UPROPERTY()
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY()
	TArray<TObjectPtr<UInventorySlotButton>> HotbarButtons;
};
