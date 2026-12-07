#pragma once

#include "CoreMinimal.h"
#include "UI/FarmMenuWidget.h"
#include "SaveSlotWidget.generated.h"

class UVerticalBox;

// Slot selection, used for both saving and loading. Each row shows what is in the slot, so
// overwriting is a deliberate choice; empty slots cannot be loaded, and anything that would
// throw a farm away asks first.
UCLASS()
class ANIMALFARM_API USaveSlotWidget : public UFarmMenuWidget
{
	GENERATED_BODY()

public:
	virtual EFarmMenu MenuId() const override
	{
		return bSaving ? EFarmMenu::SaveSlots : EFarmMenu::LoadSlots;
	}

	// True to write a slot, false to read one. Set before the widget is built: the rows are
	// made when it takes its Slate widget.
	void Configure(bool bInSaving) { bSaving = bInSaving; }

	bool IsSaving() const { return bSaving; }

	// Writes or reads the slot, asking first where that costs the player a farm.
	// INDEX_NONE is the Back entry.
	void PickSlot(int32 SlotIndex);

	// Clears a slot, after asking.
	void DeleteSlotAt(int32 SlotIndex);

	// Row text for a slot, e.g. "Slot 1  -  Day 4  -  $320" or "Slot 2  -  Empty".
	FText GetSlotText(int32 SlotIndex) const;

	virtual void OnEntryClicked(int32 Command) override;

	// The last rows acted on, for tests.
	int32 LastPickedSlot = INDEX_NONE;
	int32 LastDeletedSlot = INDEX_NONE;
	bool bPicked = false;

	// Commands: a slot index picks that slot, DeleteBase + index clears it, BackCommand leaves.
	static constexpr int32 DeleteCommandBase = 10;
	static constexpr int32 BackCommand = 100;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	bool bSaving = false;

	void AddSlotRow(UVerticalBox* Body, int32 SlotIndex);
};
