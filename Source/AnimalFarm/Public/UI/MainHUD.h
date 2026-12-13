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
class UWidget;

/**
 * Always-on HUD: the money total, the day and clock, and the hotbar.
 */
UCLASS()
class ANIMALFARM_API UMainHUD : public UUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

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

	/** Adds the day number and clock to the top-left, and the new-day banner (#37, #41). */
	void CreateDayClock();

	void RefreshDayClock();

	UFUNCTION()
	void HandleNewDay(int32 Day);

	UFUNCTION()
	void HandleAutosaved(int32 SlotIndex);

	void ShowBanner(const FText& Title, const FText& Subtitle);

	UPROPERTY()
	TObjectPtr<UTextBlock> DayText;

	UPROPERTY()
	TObjectPtr<UTextBlock> ClockText;

	// "Spring 3 · Rain" under the clock.
	UPROPERTY()
	TObjectPtr<UTextBlock> SeasonText;

	// What the new day's season and weather mean, first on the day's banner.
	FText DayLine;

	UPROPERTY()
	TObjectPtr<UWidget> Banner;

	UPROPERTY()
	TObjectPtr<UTextBlock> BannerTitle;

	UPROPERTY()
	TObjectPtr<UTextBlock> BannerSubtitle;

	// Seconds left before the banner hides.
	float BannerTimeLeft = 0.0f;

	// Lines under the banner title while it shows: what shipping carts sold overnight, and
	// where the farm was saved. They arrive in either order at the start of a day.
	int32 ShippedItems = 0;
	int64 ShippedMoney = 0;
	FText SaveLine;
	FDelegateHandle ShippedHandle;

	void HandleShipped(class AShippingCart* Cart, const struct FShipment& Sold);

	// The order board posting the morning's orders: adds its line to the day banner.
	UFUNCTION()
	void HandleOrdersPosted(int32 Posted, int32 Expired);

	UPROPERTY()
	TObjectPtr<class UFarmOrdersComponent> OrdersComponent;

	// Milestones and new ranks each get a banner of their own, shown one after another.
	UFUNCTION()
	void HandleMilestoneReached(int32 MilestoneIndex);

	UFUNCTION()
	void HandleRankReached(int32 RankIndex);

	UPROPERTY()
	TObjectPtr<class UFarmMilestonesComponent> MilestonesComponent;

	TArray<TPair<FText, FText>> QueuedBanners;

	// Writes the subtitle from the lines above, or Fallback when there are none.
	void RefreshBannerSubtitle(const FText& Fallback);

	UPROPERTY()
	TObjectPtr<UCurrencyComponent> CurrencyComponent;

	UPROPERTY()
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY()
	TArray<TObjectPtr<UInventorySlotButton>> HotbarButtons;
};
