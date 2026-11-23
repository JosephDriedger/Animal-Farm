#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "StorageWidget.generated.h"

class UInventoryComponent;
class UInventoryWidget;
class UStorageComponent;

// Player inventory and building storage side by side. Clicking a stack moves it to the
// other panel; Shift-click moves one unit. Native, so no widget Blueprint is required.
UCLASS()
class ANIMALFARM_API UStorageWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	void SetInventories(UInventoryComponent* InPlayerInventory, UStorageComponent* InStorage);

	UInventoryWidget* GetPlayerPanel() const { return PlayerPanel; }
	UInventoryWidget* GetStoragePanel() const { return StoragePanel; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UInventoryComponent> PlayerInventory;
	UPROPERTY()
	TObjectPtr<UStorageComponent> Storage;
	UPROPERTY()
	TObjectPtr<UInventoryWidget> PlayerPanel;
	UPROPERTY()
	TObjectPtr<UInventoryWidget> StoragePanel;
};
