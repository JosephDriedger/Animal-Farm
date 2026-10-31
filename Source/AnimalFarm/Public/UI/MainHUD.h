// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MainHUD.generated.h"

class UInventoryComponent;
class UCurrencyComponent;
class UItemSlot;
class UItemDataAsset;
class UTextBlock;

/**
 * 
 */
UCLASS()
class ANIMALFARM_API UMainHUD : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshSlotQuantities();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshEquippedHighlight(UItemDataAsset* NewEquippedItem);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void RefreshMoneyText(int32 NewTotal);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UItemSlot> Slot0;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UItemSlot> Slot1;

	// Optional - not required to exist in the widget blueprint.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MoneyText;

private:

	UPROPERTY()
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY()
	TObjectPtr<UCurrencyComponent> CurrencyComponent;
};
