#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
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
	void Setup(UInventoryComponent* InInventory, int32 InIndex);
	void Refresh();

private:
	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;
	UPROPERTY()
	TObjectPtr<UTextBlock> Label;
	UPROPERTY()
	TObjectPtr<UImage> Icon;
	int32 Index = INDEX_NONE;

	UFUNCTION()
	void Select();
};

// Native inventory panel: no new widget Blueprint is required for the player flow.
UCLASS()
class ANIMALFARM_API UInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetInventory(UInventoryComponent* InInventory);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;
	UPROPERTY()
	TObjectPtr<UUniformGridPanel> Grid;
	UPROPERTY()
	TArray<TObjectPtr<UInventorySlotButton>> Buttons;

	UFUNCTION()
	void Refresh();
	UFUNCTION()
	void RefreshHeld(int32 SlotIndex, UItemDataAsset* Item, int32 Quantity);
};
