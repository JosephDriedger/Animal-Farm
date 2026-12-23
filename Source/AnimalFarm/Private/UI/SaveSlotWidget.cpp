#include "UI/SaveSlotWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FarmMenuSubsystem.h"
#include "Core/FarmSaveGame.h"
#include "UI/FarmUIStyle.h"

FText USaveSlotWidget::GetSlotText(int32 SlotIndex) const
{
	const FText Label = FText::Format(NSLOCTEXT("SaveSlots", "SlotNumber", "Slot {0}"), FText::AsNumber(SlotIndex + 1));
	if (const UFarmSaveGame* Save = UFarmSaveGame::Peek(SlotIndex))
	{
		return FText::Format(NSLOCTEXT("SaveSlots", "SlotFilled", "{0}  -  {1}"), Label, Save->DescribeSlot());
	}
	return FText::Format(NSLOCTEXT("SaveSlots", "SlotEmpty", "{0}  -  Empty"), Label);
}

TSharedRef<SWidget> USaveSlotWidget::RebuildWidget()
{
	UVerticalBox* Body = BuildMenuFrame(
		bSaving ? NSLOCTEXT("SaveSlots", "SaveTitle", "Save Game") : NSLOCTEXT("SaveSlots", "LoadTitle", "Load Game"),
		bSaving
			? NSLOCTEXT("SaveSlots", "SaveNote", "Choose a slot. A slot with a farm in it is overwritten.")
			: NSLOCTEXT("SaveSlots", "LoadNote", "Choose a farm to carry on with."),
		26.0f);

	for (int32 Index = 0; Index < UFarmSaveGame::NumSlots; ++Index)
	{
		AddSlotRow(Body, Index);
	}

	if (Body && WidgetTree)
	{
		Body->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 10.0f));
	}
	AddMenuEntry(Body, BackCommand, NSLOCTEXT("SaveSlots", "Back", "Back"), FText::GetEmpty(), true);

	AddHintRow({ { NSLOCTEXT("SaveSlots", "EscKey", "Esc"), NSLOCTEXT("SaveSlots", "EscAction", "Back") } });

	return Super::RebuildWidget();
}

void USaveSlotWidget::AddSlotRow(UVerticalBox* Body, int32 SlotIndex)
{
	if (!Body || !WidgetTree) return;
	const bool bOccupied = UFarmSaveGame::SlotExists(SlotIndex);

	// The slot fills the row, with a small clear button beside it when there is something to
	// clear, so deleting a farm is never where the player expects to click to load one.
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	UFarmMenuEntryButton* Pick = WidgetTree->ConstructWidget<UFarmMenuEntryButton>();
	Pick->Setup(this, SlotIndex, GetSlotText(SlotIndex), FarmUI::EButtonKind::Option, 14.0f);
	// Reading an empty slot would put the player nowhere, so only saving offers it.
	Pick->SetIsEnabled(bSaving || bOccupied);
	Row->AddChildToHorizontalBox(Pick)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	if (bOccupied)
	{
		UFarmMenuEntryButton* Clear = WidgetTree->ConstructWidget<UFarmMenuEntryButton>();
		Clear->Setup(this, DeleteCommandBase + SlotIndex, NSLOCTEXT("SaveSlots", "Delete", "x"),
			FarmUI::EButtonKind::Icon, 14.0f);
		Clear->SetToolTipText(NSLOCTEXT("SaveSlots", "DeleteTip", "Delete This Save"));
		Row->AddChildToHorizontalBox(Clear)->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
	}

	Body->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
	if (Pick->GetIsEnabled() && !GetDesiredFocusWidget()) SetDesiredFocusWidget(Pick);

	const UFarmSaveGame* Save = UFarmSaveGame::Peek(SlotIndex);
	const FText When = Save ? Save->DescribeSaveTime() : FText::GetEmpty();
	UTextBlock* Line = FarmUI::MakeText(WidgetTree,
		When.IsEmpty()
			? NSLOCTEXT("SaveSlots", "NeverSaved", "Nothing Saved Here Yet")
			: FText::Format(NSLOCTEXT("SaveSlots", "SavedAt", "Saved {0}"), When),
		11.0f, false, FarmUI::Colors::Muted);
	Body->AddChildToVerticalBox(Line)->SetPadding(FMargin(4.0f, 0.0f, 0.0f, 10.0f));
}

void USaveSlotWidget::OnEntryClicked(int32 Command)
{
	if (Command == BackCommand)
	{
		PickSlot(INDEX_NONE);
		return;
	}
	if (Command >= DeleteCommandBase)
	{
		DeleteSlotAt(Command - DeleteCommandBase);
		return;
	}
	PickSlot(Command);
}

void USaveSlotWidget::PickSlot(int32 SlotIndex)
{
	LastPickedSlot = SlotIndex;
	bPicked = true;

	UFarmMenuSubsystem* System = Menus();
	if (!System) return;

	if (SlotIndex == INDEX_NONE)
	{
		System->Back();
		return;
	}

	const bool bOccupied = UFarmSaveGame::SlotExists(SlotIndex);
	const FText SlotLabel = FText::AsNumber(SlotIndex + 1);

	if (bSaving)
	{
		if (bOccupied)
		{
			System->AskConfirm(
				FText::Format(NSLOCTEXT("SaveSlots", "OverwriteTitle", "Overwrite Slot {0}?"), SlotLabel),
				FText::Format(NSLOCTEXT("SaveSlots", "OverwriteQuestion", "{0} is already there and cannot be got back."),
					GetSlotText(SlotIndex)),
				NSLOCTEXT("SaveSlots", "OverwriteAccept", "Overwrite"), true,
				[System, SlotIndex]()
				{
					System->SaveToSlot(SlotIndex);
					// Saving leaves the player where they were, so step back to the menu.
					System->Back();
				});
			return;
		}
		System->SaveToSlot(SlotIndex);
		System->Back();
		return;
	}

	if (!bOccupied) return;

	// Loading from the pause menu replaces a farm that is already being played; from the title
	// screen there is nothing to lose.
	if (System->Root() == EFarmMenu::PauseMenu)
	{
		System->AskConfirm(
			NSLOCTEXT("SaveSlots", "LoadOverTitle", "Load Over This Farm?"),
			NSLOCTEXT("SaveSlots", "LoadOverQuestion", "Anything since your last save will be lost."),
			NSLOCTEXT("SaveSlots", "LoadOverAccept", "Load"), true,
			[System, SlotIndex]() { System->LoadSlot(SlotIndex); });
		return;
	}
	System->LoadSlot(SlotIndex);
}

void USaveSlotWidget::DeleteSlotAt(int32 SlotIndex)
{
	LastDeletedSlot = SlotIndex;

	UFarmMenuSubsystem* System = Menus();
	if (!System || !UFarmSaveGame::SlotExists(SlotIndex)) return;

	System->AskConfirm(
		FText::Format(NSLOCTEXT("SaveSlots", "DeleteTitle", "Delete Slot {0}?"), FText::AsNumber(SlotIndex + 1)),
		FText::Format(NSLOCTEXT("SaveSlots", "DeleteQuestion", "{0} will be gone for good."), GetSlotText(SlotIndex)),
		NSLOCTEXT("SaveSlots", "DeleteAccept", "Delete"), true,
		[System, SlotIndex]() { System->DeleteSlot(SlotIndex); });
}
