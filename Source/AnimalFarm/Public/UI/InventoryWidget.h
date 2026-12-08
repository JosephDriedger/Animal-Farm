#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "Components/Button.h"
#include "InventoryWidget.generated.h"

class UInventoryComponent;
class UItemDataAsset;
class UTextBlock;
class UImage;
class UUniformGridPanel;

UCLASS()
class ANIMALFARM_API UInventorySlotButton : public UButton
{
	GENERATED_BODY()

public:
	// With a TransferTarget, clicking moves the stack (Shift: one unit) instead of holding it.
	void Setup(UInventoryComponent* InInventory, int32 InIndex, UInventoryComponent* InTransferTarget = nullptr,
		const FVector2D& SlotSize = FVector2D(124.0f, 104.0f));
	void Refresh();

private:
	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;
	UPROPERTY()
	TObjectPtr<UInventoryComponent> TransferTarget;
	UPROPERTY()
	TObjectPtr<UTextBlock> Label;
	UPROPERTY()
	TObjectPtr<UTextBlock> CountLabel;
	UPROPERTY()
	TObjectPtr<UTextBlock> NumberLabel;
	UPROPERTY()
	TObjectPtr<UImage> Icon;
	int32 Index = INDEX_NONE;
	// Longest name shown before it is shortened, from the slot width.
	int32 MaxNameLength = 12;

	UFUNCTION()
	void Select();
};

// Native inventory panel: no new widget Blueprint is required for the player flow.
UCLASS()
class ANIMALFARM_API UInventoryWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	void SetInventory(UInventoryComponent* InInventory);
	// Turns slot clicks into transfers to Target (used by the storage panel). Set before display.
	void SetTransferTarget(UInventoryComponent* Target) { TransferTarget = Target; }
	void SetTitle(const FText& InTitle) { Title = InTitle; }
	// Short how-to line under the title. Without one, the default inventory key hints are shown.
	void SetSubtitle(const FText& InSubtitle) { Subtitle = InSubtitle; }
	void SetColumns(int32 InColumns) { Columns = FMath::Max(1, InColumns); }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;
	UPROPERTY()
	TObjectPtr<UInventoryComponent> TransferTarget;
	UPROPERTY()
	TObjectPtr<UUniformGridPanel> Grid;
	FText Title;
	FText Subtitle;
	int32 Columns = 5;
	UPROPERTY()
	TArray<TObjectPtr<UInventorySlotButton>> Buttons;

	UFUNCTION()
	void Refresh();
	UFUNCTION()
	void RefreshHeld(int32 SlotIndex, UItemDataAsset* Item, int32 Quantity);
};
