#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "Components/Button.h"
#include "Components/FarmOrdersComponent.h"
#include "OrderBoardWidget.generated.h"

class UCurrencyComponent;
class UInventoryComponent;
class UOrderBoardWidget;
class UTextBlock;
class UVerticalBox;

// "Hand over" on one order row.
UCLASS()
class ANIMALFARM_API UOrderDeliverButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(UOrderBoardWidget* InOwner, int32 InIndex, const FText& Label);

private:
	UPROPERTY()
	TObjectPtr<UOrderBoardWidget> OwnerWidget;
	int32 Index = INDEX_NONE;

	UFUNCTION()
	void Deliver();
};

// The order board screen: each open order with who wants it, what it pays, how long is left
// and how many the player has, and a button to hand over what they're carrying.
UCLASS()
class ANIMALFARM_API UOrderBoardWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	void SetOrders(UFarmOrdersComponent* InOrders, UInventoryComponent* InInventory, UCurrencyComponent* InWallet);

	// Hands over what the player has of order Index, and says how it went.
	void RequestDelivery(int32 Index);

	FText GetStatusText() const;
	int32 GetRowCount() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UFarmOrdersComponent> Orders;
	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;
	UPROPERTY()
	TObjectPtr<UCurrencyComponent> Wallet;

	UPROPERTY()
	TObjectPtr<UTextBlock> MoneyLabel;
	UPROPERTY()
	TObjectPtr<UTextBlock> StatusLabel;
	UPROPERTY()
	TObjectPtr<UTextBlock> FilledLabel;
	UPROPERTY()
	TObjectPtr<UVerticalBox> Rows;

	UFUNCTION()
	void RefreshRows();
	UFUNCTION()
	void RefreshMoney(int32 NewTotal);

	void AddRow(int32 Index, const FFarmOrder& Order, int32 Today);
	void SetStatus(const FText& Text, bool bError = false);
};
