#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "UI/FarmMenuTypes.h"
#include "Components/Button.h"
#include "SaveSlotWidget.generated.h"

class USaveSlotWidget;
class UVerticalBox;

UCLASS()
class ANIMALFARM_API USaveSlotButton : public UButton
{
	GENERATED_BODY()

public:
	// SlotIndex of INDEX_NONE is the Back entry.
	void Setup(USaveSlotWidget* InOwner, int32 InSlotIndex, const FText& Label, bool bPrimary);

private:
	UPROPERTY()
	TObjectPtr<USaveSlotWidget> OwnerWidget;
	int32 SlotIndex = INDEX_NONE;

	UFUNCTION()
	void Run();
};

// Slot selection, used for both saving and loading. Each row shows what is in the slot so
// overwriting is a deliberate choice; empty slots cannot be loaded.
UCLASS()
class ANIMALFARM_API USaveSlotWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	// True to write a slot, false to read one. Set before the widget is built.
	void Configure(bool bInSaving, EFarmMenu InOrigin) { bSaving = bInSaving; Origin = InOrigin; }

	bool IsSaving() const { return bSaving; }

	// Writes or reads the slot. INDEX_NONE goes back to the menu this was opened from.
	void PickSlot(int32 SlotIndex);

	// Row text for a slot, e.g. "Slot 1  -  Day 1  -  $320" or "Slot 2  -  Empty".
	FText GetSlotText(int32 SlotIndex) const;

	// Off: record the choice without touching the world or disk.
	bool bLiveMenu = true;

	int32 LastPickedSlot = INDEX_NONE;
	bool bPicked = false;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	bool bSaving = false;
	EFarmMenu Origin = EFarmMenu::MainMenu;

	UPROPERTY()
	TObjectPtr<UVerticalBox> Body;

	void GoBack();
};
