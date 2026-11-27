#include "UI/PauseMenuWidget.h"

#include "Components/VerticalBox.h"
#include "Core/FarmMenuSubsystem.h"
#include "Core/FarmSaveGame.h"
#include "UI/FarmUIStyle.h"

bool UPauseMenuWidget::HasAnySave() const
{
	for (int32 Index = 0; Index < UFarmSaveGame::NumSlots; ++Index)
	{
		if (UFarmSaveGame::SlotExists(Index)) return true;
	}
	return false;
}

TSharedRef<SWidget> UPauseMenuWidget::RebuildWidget()
{
	UVerticalBox* Body = BuildMenuFrame(
		NSLOCTEXT("Pause", "Title", "Paused"),
		NSLOCTEXT("Pause", "Subtitle", "The farm is on hold."),
		28.0f);

	const bool bHasSave = HasAnySave();
	AddMenuEntry(Body, static_cast<int32>(EPauseMenuAction::Resume),
		NSLOCTEXT("Pause", "Resume", "Resume"),
		NSLOCTEXT("Pause", "ResumeNote", "Back to the farm."), true);
	AddMenuEntry(Body, static_cast<int32>(EPauseMenuAction::SaveGame),
		NSLOCTEXT("Pause", "Save", "Save Game"),
		NSLOCTEXT("Pause", "SaveNote", "Write this farm to a slot."), false);
	AddMenuEntry(Body, static_cast<int32>(EPauseMenuAction::LoadGame),
		NSLOCTEXT("Pause", "Load", "Load Game"),
		bHasSave
			? NSLOCTEXT("Pause", "LoadNote", "Swap to a saved farm.")
			: NSLOCTEXT("Pause", "LoadEmpty", "No saves yet."),
		false, bHasSave);
	AddMenuEntry(Body, static_cast<int32>(EPauseMenuAction::Settings),
		NSLOCTEXT("Pause", "Settings", "Settings"),
		NSLOCTEXT("Pause", "SettingsNote", "Audio, graphics and controls."), false);
	AddMenuEntry(Body, static_cast<int32>(EPauseMenuAction::QuitToMainMenu),
		NSLOCTEXT("Pause", "Quit", "Quit to Main Menu"),
		NSLOCTEXT("Pause", "QuitNote", "Unsaved progress is lost."), false);

	AddHintRow({
		{ NSLOCTEXT("Pause", "EscKey", "Esc"), NSLOCTEXT("Pause", "EscAction", "Resume") },
		{ NSLOCTEXT("Pause", "PKey", "P"), NSLOCTEXT("Pause", "PAction", "Resume") }
	});

	return Super::RebuildWidget();
}

void UPauseMenuWidget::OnEntryClicked(int32 Command)
{
	Activate(static_cast<EPauseMenuAction>(Command));
}

void UPauseMenuWidget::Activate(EPauseMenuAction Action)
{
	LastAction = Action;
	bActivated = true;

	UFarmMenuSubsystem* System = Menus();
	if (!System) return;

	switch (Action)
	{
	case EPauseMenuAction::Resume:
		System->CloseAll();
		break;
	case EPauseMenuAction::SaveGame:
		System->Push(EFarmMenu::SaveSlots);
		break;
	case EPauseMenuAction::LoadGame:
		System->Push(EFarmMenu::LoadSlots);
		break;
	case EPauseMenuAction::Settings:
		System->Push(EFarmMenu::Settings);
		break;
	case EPauseMenuAction::QuitToMainMenu:
		System->AskConfirm(
			NSLOCTEXT("Pause", "QuitConfirmTitle", "Quit to Main Menu?"),
			NSLOCTEXT("Pause", "QuitConfirmQuestion", "Anything since your last save will be lost."),
			NSLOCTEXT("Pause", "QuitConfirmAccept", "Quit to Main Menu"), true,
			[System]() { System->QuitToTitle(); });
		break;
	}
}
