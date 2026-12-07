#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "Components/Button.h"
#include "ShopWidget.generated.h"

class UCurrencyComponent;
class UFarmProgressComponent;
class UInventoryComponent;
class UItemDataAsset;
class UShopComponent;
class UShopWidget;
class UTextBlock;
class UVerticalBox;

// One buy/sell button in a shop row. Quantity <= 0 means "all owned" (sell tab).
UCLASS()
class ANIMALFARM_API UShopTradeButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(UShopWidget* InOwner, UItemDataAsset* InItem, int32 InQuantity, bool bInBuy, const FText& Label);

	UItemDataAsset* GetItem() const { return Item; }
	int32 GetQuantity() const { return Quantity; }
	bool IsBuy() const { return bBuy; }

private:
	UPROPERTY()
	TObjectPtr<UShopWidget> OwnerWidget;
	UPROPERTY()
	TObjectPtr<UItemDataAsset> Item;
	int32 Quantity = 1;
	bool bBuy = true;

	UFUNCTION()
	void Trade();
};

UCLASS()
class ANIMALFARM_API UShopTabButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(UShopWidget* InOwner, bool bInBuyTab, const FText& Label);
	bool IsBuyTab() const { return bBuyTab; }

private:
	UPROPERTY()
	TObjectPtr<UShopWidget> OwnerWidget;
	bool bBuyTab = true;

	UFUNCTION()
	void Choose();
};

// Native shop screen: Buy and Sell tabs, prices from the item table, and the player's money,
// which updates as soon as a trade succeeds. Buttons the player can't use are disabled.
UCLASS()
class ANIMALFARM_API UShopWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	void SetShop(UShopComponent* InShop, UInventoryComponent* InInventory, UCurrencyComponent* InWallet);

	UFUNCTION(BlueprintCallable, Category = "Shop")
	void ShowBuyTab(bool bBuy);

	UFUNCTION(BlueprintPure, Category = "Shop")
	bool IsBuyTabShown() const { return bShowBuy; }

	void RequestTrade(UItemDataAsset* Item, int32 Quantity, bool bBuy);

	FText GetMoneyText() const;
	FText GetStatusText() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UShopComponent> Shop;
	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;
	UPROPERTY()
	TObjectPtr<UCurrencyComponent> Wallet;
	// The buyer's progress, for locked rows. Null when the buyer has none.
	UPROPERTY()
	TObjectPtr<UFarmProgressComponent> Progress;

	UPROPERTY()
	TObjectPtr<UTextBlock> MoneyLabel;
	UPROPERTY()
	TObjectPtr<UTextBlock> StatusLabel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> Rows;
	UPROPERTY()
	TArray<TObjectPtr<UShopTabButton>> Tabs;

	bool bShowBuy = true;

	UFUNCTION()
	void RefreshRows();
	UFUNCTION()
	void RefreshMoney(int32 NewTotal);

	void AddRow(UItemDataAsset* Item);
	void SetStatus(const FText& Text, bool bError = false);
};
