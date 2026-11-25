#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Core/FarmSaveGame.h"
#include "UI/MainMenuWidget.h"
#include "UI/PauseMenuWidget.h"
#include "UI/SaveSlotWidget.h"

// The menus are driven through their Activate/PickSlot entry points with bLiveMenu off, so
// the tests exercise the real widget tree without a world, a pawn or the save directory.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmMainMenuTest, "AnimalFarm.Menus.MainMenu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmMainMenuTest::RunTest(const FString& Parameters)
{
	UMainMenuWidget* Menu = NewObject<UMainMenuWidget>();
	Menu->bLiveMenu = false;
	Menu->Initialize();
	TSharedRef<SWidget> SlateWidget = Menu->TakeWidget();

	TestFalse(TEXT("Nothing chosen yet"), Menu->bActivated);
	Menu->Activate(EMainMenuAction::NewGame);
	TestTrue(TEXT("New Game registers"), Menu->bActivated);
	TestEqual(TEXT("New Game is the entry run"), static_cast<int32>(Menu->LastAction), static_cast<int32>(EMainMenuAction::NewGame));

	Menu->Activate(EMainMenuAction::LoadGame);
	TestEqual(TEXT("Load Game is the entry run"), static_cast<int32>(Menu->LastAction), static_cast<int32>(EMainMenuAction::LoadGame));
	Menu->Activate(EMainMenuAction::Settings);
	TestEqual(TEXT("Settings is the entry run"), static_cast<int32>(Menu->LastAction), static_cast<int32>(EMainMenuAction::Settings));
	// Quit must not actually close the editor while the menu is not live.
	Menu->Activate(EMainMenuAction::Quit);
	TestEqual(TEXT("Quit is the entry run"), static_cast<int32>(Menu->LastAction), static_cast<int32>(EMainMenuAction::Quit));

	Menu->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmPauseMenuTest, "AnimalFarm.Menus.PauseMenu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmPauseMenuTest::RunTest(const FString& Parameters)
{
	UPauseMenuWidget* Menu = NewObject<UPauseMenuWidget>();
	Menu->bLiveMenu = false;
	Menu->Initialize();
	TSharedRef<SWidget> SlateWidget = Menu->TakeWidget();

	Menu->Activate(EPauseMenuAction::SaveGame);
	TestEqual(TEXT("Save Game is the entry run"), static_cast<int32>(Menu->LastAction), static_cast<int32>(EPauseMenuAction::SaveGame));
	Menu->Activate(EPauseMenuAction::QuitToMainMenu);
	TestEqual(TEXT("Quit to main menu is the entry run"), static_cast<int32>(Menu->LastAction), static_cast<int32>(EPauseMenuAction::QuitToMainMenu));
	Menu->Activate(EPauseMenuAction::Resume);
	TestEqual(TEXT("Resume is the entry run"), static_cast<int32>(Menu->LastAction), static_cast<int32>(EPauseMenuAction::Resume));

	Menu->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSaveSlotMenuTest, "AnimalFarm.Menus.SaveSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmSaveSlotMenuTest::RunTest(const FString& Parameters)
{
	USaveSlotWidget* Slots = NewObject<USaveSlotWidget>();
	Slots->bLiveMenu = false;
	Slots->Configure(true, EFarmMenu::PauseMenu);
	Slots->Initialize();
	TSharedRef<SWidget> SlateWidget = Slots->TakeWidget();

	TestTrue(TEXT("Configured for saving"), Slots->IsSaving());
	// Row text names the slot whether or not a farm is in it, so this holds on a machine
	// with saves as well as a clean one.
	TestTrue(TEXT("First row names slot 1"), Slots->GetSlotText(0).ToString().StartsWith(TEXT("Slot 1")));
	TestTrue(TEXT("Last row names the last slot"),
		Slots->GetSlotText(UFarmSaveGame::NumSlots - 1).ToString().StartsWith(FString::Printf(TEXT("Slot %d"), UFarmSaveGame::NumSlots)));

	Slots->PickSlot(INDEX_NONE);
	TestTrue(TEXT("Back registers"), Slots->bPicked);
	TestEqual(TEXT("Back picks no slot"), Slots->LastPickedSlot, static_cast<int32>(INDEX_NONE));
	Slots->PickSlot(1);
	TestEqual(TEXT("Picking slot 2 registers"), Slots->LastPickedSlot, 1);

	Slots->ReleaseSlateResources(true);

	USaveSlotWidget* Loading = NewObject<USaveSlotWidget>();
	Loading->bLiveMenu = false;
	Loading->Configure(false, EFarmMenu::MainMenu);
	Loading->Initialize();
	TSharedRef<SWidget> LoadingWidget = Loading->TakeWidget();
	TestFalse(TEXT("Configured for loading"), Loading->IsSaving());
	Loading->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSaveGameTest, "AnimalFarm.Save.Slots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmSaveGameTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("First slot name"), UFarmSaveGame::SlotName(0), FString(TEXT("FarmSlot0")));
	TestEqual(TEXT("Last slot name"), UFarmSaveGame::SlotName(UFarmSaveGame::NumSlots - 1),
		FString::Printf(TEXT("FarmSlot%d"), UFarmSaveGame::NumSlots - 1));
	// Out-of-range indices clamp rather than naming a slot the menus never show.
	TestEqual(TEXT("Index above the range clamps"), UFarmSaveGame::SlotName(99),
		FString::Printf(TEXT("FarmSlot%d"), UFarmSaveGame::NumSlots - 1));
	TestEqual(TEXT("Negative index clamps"), UFarmSaveGame::SlotName(-4), FString(TEXT("FarmSlot0")));

	UFarmSaveGame* Save = NewObject<UFarmSaveGame>();
	Save->Day = 4;
	Save->Money = 320;
	TestEqual(TEXT("Slot summary reads day and money"), Save->DescribeSlot().ToString(), FString(TEXT("Day 4  -  $320")));
	TestTrue(TEXT("An unwritten save has no timestamp"), Save->DescribeSaveTime().IsEmpty());
	Save->SavedAtUtc = FDateTime::UtcNow();
	TestFalse(TEXT("A written save has a timestamp"), Save->DescribeSaveTime().IsEmpty());

	// Both directions refuse a missing player instead of crashing.
	TestNull(TEXT("Nothing to capture without a player"), UFarmSaveGame::CaptureFrom(nullptr));
	TestFalse(TEXT("Nothing to apply without a player"), Save->ApplyTo(nullptr));
	return true;
}

#endif
