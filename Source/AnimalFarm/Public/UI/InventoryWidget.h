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
class UCanvasPanel;
class UInventoryWidget;

UCLASS()
class ANIMALFARM_API UInventorySlotButton : public UButton
{
	GENERATED_BODY()

public:
	// With a TransferTarget, clicking moves the stack (Shift: one unit) instead of holding it.
	void Setup(UInventoryComponent* InInventory, int32 InIndex, UInventoryComponent* InTransferTarget = nullptr,
		const FVector2D& SlotSize = FVector2D(124.0f, 104.0f));
	// In the player's inventory panel, clicks go to the panel (pick up, put down, split).
	void SetPanel(UInventoryWidget* InPanel) { Panel = InPanel; }
	// The slot number in the top-left corner (hotbar slots show theirs).
	void SetShowNumber(bool bShow) { bShowNumber = bShow; Refresh(); }
	int32 GetIndex() const { return Index; }
	void Refresh();

private:
	TWeakObjectPtr<UInventoryWidget> Panel;
	bool bShowNumber = true;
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

	// The player's own inventory (no transfer target): the bag above, the hotbar row below, and
	// stacks are picked up and put down with the mouse.
	//   Click: pick up a stack / put the carried stack down (merging, or swapping with another item).
	//   Right-click: pick up half / put one down.
	//   Shift-click: send a stack between the hotbar and the bag.
	//   1-8 over a slot: swap it with that hotbar slot.
	void ClickSlot(int32 SlotIndex, bool bRightClick, bool bShift);
	bool SendToHotbar(int32 SlotIndex, int32 HotbarIndex);
	// Puts the carried stack back where it came from.
	void CancelCarry();
	bool IsCarrying() const { return CarrySlot != INDEX_NONE; }
	int32 GetCarrySlot() const { return CarrySlot; }
	// Never more than its slot still holds (an item used up or dropped while carried).
	int32 GetCarryQuantity() const;
	// Units picked up from SlotIndex (shown as gone from it while carried).
	int32 GetLifted(int32 SlotIndex) const { return SlotIndex == CarrySlot ? GetCarryQuantity() : 0; }
	bool IsPlayerLayout() const { return !TransferTarget; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	int32 CarrySlot = INDEX_NONE;
	int32 CarryQuantity = 0;
	UPROPERTY()
	TObjectPtr<UCanvasPanel> CarryLayer;
	UPROPERTY()
	TObjectPtr<UWidget> CarryVisual;
	UPROPERTY()
	TObjectPtr<UImage> CarryIcon;
	UPROPERTY()
	TObjectPtr<UTextBlock> CarryCount;

	UInventorySlotButton* HoveredSlot() const;
	void RefreshCarry();
	UUniformGridPanel* MakeGrid(int32 First, int32 Last, int32 GridColumns, const FVector2D& SlotSize, bool bNumbers);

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
