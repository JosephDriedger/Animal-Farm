#include "UI/MainMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FarmMenuSubsystem.h"
#include "Core/FarmSaveGame.h"
#include "UI/FarmUIStyle.h"

bool UMainMenuWidget::HasAnySave() const
{
	for (int32 Index = 0; Index < UFarmSaveGame::NumSlots; ++Index)
	{
		if (UFarmSaveGame::SlotExists(Index)) return true;
	}
	return false;
}

TSharedRef<SWidget> UMainMenuWidget::RebuildWidget()
{
	UVerticalBox* Body = BuildMenuFrame(
		NSLOCTEXT("MainMenu", "Title", "Animal Farm"),
		NSLOCTEXT("MainMenu", "Tagline", "Raise crops, keep sheep, make a living."),
		40.0f);

	const bool bHasSave = HasAnySave();
	AddMenuEntry(Body, static_cast<int32>(EMainMenuAction::NewGame),
		NSLOCTEXT("MainMenu", "NewGame", "New Game"),
		NSLOCTEXT("MainMenu", "NewGameNote", "Start a fresh farm."), true);
	AddMenuEntry(Body, static_cast<int32>(EMainMenuAction::LoadGame),
		NSLOCTEXT("MainMenu", "LoadGame", "Load Game"),
		bHasSave
			? NSLOCTEXT("MainMenu", "LoadGameNote", "Pick up a saved farm.")
			: NSLOCTEXT("MainMenu", "LoadGameEmpty", "No saves yet."),
		false, bHasSave);
	AddMenuEntry(Body, static_cast<int32>(EMainMenuAction::Settings),
		NSLOCTEXT("MainMenu", "Settings", "Settings"),
		NSLOCTEXT("MainMenu", "SettingsNote", "Audio, graphics and controls."), false);
	AddMenuEntry(Body, static_cast<int32>(EMainMenuAction::Quit),
		NSLOCTEXT("MainMenu", "Quit", "Quit"),
		NSLOCTEXT("MainMenu", "QuitNote", "Close the game."), false);

	AddHintRow({
		{ NSLOCTEXT("MainMenu", "EnterKey", "Enter"), NSLOCTEXT("MainMenu", "EnterHint", "Choose") },
		{ NSLOCTEXT("MainMenu", "F10Key", "F10"), NSLOCTEXT("MainMenu", "F10Hint", "Settings") }
	});

	return Super::RebuildWidget();
}

void UMainMenuWidget::OnEntryClicked(int32 Command)
{
	Activate(static_cast<EMainMenuAction>(Command));
}

void UMainMenuWidget::Activate(EMainMenuAction Action)
{
	LastAction = Action;
	bActivated = true;

	UFarmMenuSubsystem* System = Menus();
	if (!System) return;

	switch (Action)
	{
	case EMainMenuAction::NewGame:
		System->StartNewGame();
		break;
	case EMainMenuAction::LoadGame:
		System->Push(EFarmMenu::LoadSlots);
		break;
	case EMainMenuAction::Settings:
		System->Push(EFarmMenu::Settings);
		break;
	case EMainMenuAction::Quit:
		// Nothing is in progress on the title screen, but closing the game is still worth a
		// second look: a misclick here costs the player their session.
		System->AskConfirm(
			NSLOCTEXT("MainMenu", "QuitTitle", "Quit Animal Farm?"),
			NSLOCTEXT("MainMenu", "QuitQuestion", "Anything you have not saved will be lost."),
			NSLOCTEXT("MainMenu", "QuitAccept", "Quit"), true,
			[System]() { System->QuitToDesktop(); });
		break;
	}
}
