#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Core/FarmMenuSubsystem.h"
#include "Core/FarmSaveGame.h"
#include "Engine/LocalPlayer.h"
#include "UI/ConfirmWidget.h"
#include "UI/MainMenuWidget.h"
#include "UI/PauseMenuWidget.h"
#include "UI/SaveSlotWidget.h"

// The menu system is driven directly with bLiveMenus off, so the stack, the back navigation
// and the confirm prompts are exercised without a world, a pawn, a viewport or the save
// directory. The screens get the same system injected, which is how a click on an entry can
// be checked all the way through to what it asked the system to do.
//
// Nothing here writes a real save slot: these tests run on the developer's own machine, where
// that would overwrite their game.

namespace
{
	UFarmMenuSubsystem* MakeTestSystem()
	{
		// The subsystem is ClassWithin ULocalPlayer, so it needs one as its outer. This local
		// player never joins a game instance, so the system still finds no controller.
		ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
		UFarmMenuSubsystem* System = NewObject<UFarmMenuSubsystem>(LocalPlayer);
		System->bLiveMenus = false;
		return System;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmMenuSystemTest, "AnimalFarm.Menus.System",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmMenuSystemTest::RunTest(const FString& Parameters)
{
	UFarmMenuSubsystem* System = MakeTestSystem();

	TestFalse(TEXT("Nothing is open to start with"), System->IsOpen());
	TestEqual(TEXT("No screen on top"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::None));

	System->Open(EFarmMenu::PauseMenu);
	TestTrue(TEXT("The pause menu opens"), System->IsOpen());
	TestEqual(TEXT("One screen deep"), System->Depth(), 1);
	TestEqual(TEXT("The pause menu is the root"), static_cast<int32>(System->Root()), static_cast<int32>(EFarmMenu::PauseMenu));

	System->Push(EFarmMenu::SaveSlots);
	System->Push(EFarmMenu::Confirm);
	TestEqual(TEXT("Three screens deep"), System->Depth(), 3);
	TestEqual(TEXT("The prompt is on top"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::Confirm));
	TestEqual(TEXT("The root is still the pause menu"), static_cast<int32>(System->Root()), static_cast<int32>(EFarmMenu::PauseMenu));

	System->Back();
	TestEqual(TEXT("Back returns to the slot list"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::SaveSlots));
	System->Back();
	TestEqual(TEXT("Back returns to the pause menu"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::PauseMenu));
	System->Back();
	TestFalse(TEXT("Back off the root closes the menus"), System->IsOpen());

	// Back with nothing open is harmless.
	System->Back();
	TestEqual(TEXT("Still closed"), System->Depth(), 0);

	// Open replaces the stack rather than adding to it.
	System->Open(EFarmMenu::MainMenu);
	System->Push(EFarmMenu::Settings);
	System->Open(EFarmMenu::PauseMenu);
	TestEqual(TEXT("Open starts a fresh stack"), System->Depth(), 1);

	System->CloseAll();
	TestFalse(TEXT("CloseAll empties the stack"), System->IsOpen());

	// Esc opens the pause menu from the farm and shuts it again.
	System->TogglePauseMenu();
	TestEqual(TEXT("Esc opens the pause menu"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::PauseMenu));
	System->TogglePauseMenu();
	TestFalse(TEXT("Esc closes it again"), System->IsOpen());

	// On the title screen Esc must not fall through into the farm behind it.
	System->Open(EFarmMenu::MainMenu);
	System->TogglePauseMenu();
	TestEqual(TEXT("Esc leaves the title screen up"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::MainMenu));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmMenuConfirmTest, "AnimalFarm.Menus.Confirm",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmMenuConfirmTest::RunTest(const FString& Parameters)
{
	UFarmMenuSubsystem* System = MakeTestSystem();
	System->Open(EFarmMenu::PauseMenu);

	int32 Ran = 0;
	System->AskConfirm(NSLOCTEXT("MenuTests", "Title", "Title"), NSLOCTEXT("MenuTests", "Body", "Body"),
		NSLOCTEXT("MenuTests", "Accept", "Do it"), true, [&Ran]() { ++Ran; });

	TestEqual(TEXT("The prompt goes on top"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::Confirm));
	TestEqual(TEXT("The action waits for an answer"), Ran, 0);
	TestEqual(TEXT("The prompt carries its accept label"), System->ConfirmAcceptLabel().ToString(), FString(TEXT("Do it")));
	TestTrue(TEXT("The prompt is marked as costly"), System->ConfirmIsDanger());

	System->ConfirmAccepted();
	TestEqual(TEXT("Accepting runs the action once"), Ran, 1);
	TestEqual(TEXT("Accepting leaves the prompt"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::PauseMenu));

	// Cancelling is just a step back, and the action never runs.
	int32 NeverRan = 0;
	System->AskConfirm(FText::GetEmpty(), FText::GetEmpty(), FText::GetEmpty(), false, [&NeverRan]() { ++NeverRan; });
	System->Back();
	TestEqual(TEXT("Cancelling drops the action"), NeverRan, 0);
	TestEqual(TEXT("Cancelling returns to the menu"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::PauseMenu));

	// The prompt widget itself answers through the system.
	System->AskConfirm(FText::GetEmpty(), FText::GetEmpty(), FText::GetEmpty(), false, [&Ran]() { ++Ran; });
	UFarmConfirmWidget* Prompt = NewObject<UFarmConfirmWidget>();
	Prompt->SetMenuSystem(System);
	Prompt->Configure(System->ConfirmTitle(), System->ConfirmQuestion(), System->ConfirmAcceptLabel(), System->ConfirmIsDanger());
	Prompt->Initialize();
	TSharedRef<SWidget> PromptWidget = Prompt->TakeWidget();
	TestFalse(TEXT("Unanswered to start with"), Prompt->bAnswered);
	Prompt->OnEntryClicked(UFarmConfirmWidget::AcceptCommand);
	TestTrue(TEXT("The prompt records the answer"), Prompt->bAnswered);
	TestTrue(TEXT("Accept is the answer"), Prompt->bAccepted);
	TestEqual(TEXT("Accepting through the widget runs the action"), Ran, 2);
	Prompt->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmMainMenuTest, "AnimalFarm.Menus.MainMenu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmMainMenuTest::RunTest(const FString& Parameters)
{
	UFarmMenuSubsystem* System = MakeTestSystem();
	System->Open(EFarmMenu::MainMenu);

	UMainMenuWidget* Menu = NewObject<UMainMenuWidget>();
	Menu->SetMenuSystem(System);
	Menu->Initialize();
	TSharedRef<SWidget> SlateWidget = Menu->TakeWidget();

	TestFalse(TEXT("Nothing chosen yet"), Menu->bActivated);

	Menu->Activate(EMainMenuAction::Settings);
	TestTrue(TEXT("Choosing an entry registers"), Menu->bActivated);
	TestEqual(TEXT("Settings opens on top of the title screen"), static_cast<int32>(System->Current()),
		static_cast<int32>(EFarmMenu::Settings));
	TestEqual(TEXT("The title screen is still underneath"), static_cast<int32>(System->Root()),
		static_cast<int32>(EFarmMenu::MainMenu));
	System->Back();

	Menu->Activate(EMainMenuAction::LoadGame);
	TestEqual(TEXT("Load Game opens the slot list for reading"), static_cast<int32>(System->Current()),
		static_cast<int32>(EFarmMenu::LoadSlots));
	System->Back();

	// Quit asks first, and only closes the game once the prompt is accepted.
	Menu->Activate(EMainMenuAction::Quit);
	TestEqual(TEXT("Quit asks first"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::Confirm));
	TestFalse(TEXT("Nothing has quit yet"), System->LastAction == FName(TEXT("QuitToDesktop")));
	System->ConfirmAccepted();
	TestTrue(TEXT("Accepting quits"), System->LastAction == FName(TEXT("QuitToDesktop")));

	// Esc on the title screen stays put rather than dropping into the farm behind it.
	System->Open(EFarmMenu::MainMenu);
	Menu->GoBack();
	TestEqual(TEXT("Esc leaves the title screen up"), static_cast<int32>(System->Current()),
		static_cast<int32>(EFarmMenu::MainMenu));

	// New Game hands the player the farm.
	Menu->Activate(EMainMenuAction::NewGame);
	TestTrue(TEXT("New Game starts a game"), System->LastAction == FName(TEXT("NewGame")));
	TestFalse(TEXT("New Game closes the menus"), System->IsOpen());

	Menu->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmPauseMenuTest, "AnimalFarm.Menus.PauseMenu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmPauseMenuTest::RunTest(const FString& Parameters)
{
	UFarmMenuSubsystem* System = MakeTestSystem();
	System->Open(EFarmMenu::PauseMenu);

	UPauseMenuWidget* Menu = NewObject<UPauseMenuWidget>();
	Menu->SetMenuSystem(System);
	Menu->Initialize();
	TSharedRef<SWidget> SlateWidget = Menu->TakeWidget();

	Menu->Activate(EPauseMenuAction::SaveGame);
	TestEqual(TEXT("Save Game opens the slot list for writing"), static_cast<int32>(System->Current()),
		static_cast<int32>(EFarmMenu::SaveSlots));
	System->Back();

	Menu->Activate(EPauseMenuAction::LoadGame);
	TestEqual(TEXT("Load Game opens the slot list for reading"), static_cast<int32>(System->Current()),
		static_cast<int32>(EFarmMenu::LoadSlots));
	System->Back();

	Menu->Activate(EPauseMenuAction::Settings);
	TestEqual(TEXT("Settings opens on top of the pause menu"), static_cast<int32>(System->Current()),
		static_cast<int32>(EFarmMenu::Settings));
	System->Back();
	TestEqual(TEXT("Closing settings comes back to the pause menu"), static_cast<int32>(System->Current()),
		static_cast<int32>(EFarmMenu::PauseMenu));

	// Quitting to the title screen throws away unsaved play, so it asks first.
	Menu->Activate(EPauseMenuAction::QuitToMainMenu);
	TestEqual(TEXT("Quitting asks first"), static_cast<int32>(System->Current()), static_cast<int32>(EFarmMenu::Confirm));
	System->ConfirmAccepted();
	TestTrue(TEXT("Accepting returns to the title screen"), System->LastAction == FName(TEXT("QuitToTitle")));

	System->Open(EFarmMenu::PauseMenu);
	Menu->Activate(EPauseMenuAction::Resume);
	TestFalse(TEXT("Resume closes the menus"), System->IsOpen());

	Menu->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSaveSlotMenuTest, "AnimalFarm.Menus.SaveSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmSaveSlotMenuTest::RunTest(const FString& Parameters)
{
	UFarmMenuSubsystem* System = MakeTestSystem();
	System->Open(EFarmMenu::PauseMenu);
	System->Push(EFarmMenu::SaveSlots);

	USaveSlotWidget* Slots = NewObject<USaveSlotWidget>();
	Slots->SetMenuSystem(System);
	Slots->Configure(true);
	Slots->Initialize();
	TSharedRef<SWidget> SlateWidget = Slots->TakeWidget();

	TestTrue(TEXT("Configured for saving"), Slots->IsSaving());
	TestEqual(TEXT("Saving reports itself as the save screen"), static_cast<int32>(Slots->MenuId()),
		static_cast<int32>(EFarmMenu::SaveSlots));
	// Row text names the slot whether or not a farm is in it, so this holds on a machine with
	// saves as well as a clean one.
	TestTrue(TEXT("First row names slot 1"), Slots->GetSlotText(0).ToString().StartsWith(TEXT("Slot 1")));
	TestTrue(TEXT("Last row names the last slot"),
		Slots->GetSlotText(UFarmSaveGame::NumSlots - 1).ToString().StartsWith(FString::Printf(TEXT("Slot %d"), UFarmSaveGame::NumSlots)));

	// Writing a slot that already holds a farm has to be confirmed; an empty one just saves.
	// Which of the two applies depends on the machine, so check the branch that fits it.
	const bool bFirstSlotTaken = UFarmSaveGame::SlotExists(0);
	Slots->PickSlot(0);
	TestTrue(TEXT("Picking a slot registers"), Slots->bPicked);
	TestEqual(TEXT("Slot 1 is the row picked"), Slots->LastPickedSlot, 0);
	if (bFirstSlotTaken)
	{
		TestEqual(TEXT("Overwriting an occupied slot asks first"), static_cast<int32>(System->Current()),
			static_cast<int32>(EFarmMenu::Confirm));
		TestFalse(TEXT("Nothing is written before the answer"), System->LastAction == FName(TEXT("Save")));
		// Cancel: the player keeps the farm that was in the slot.
		System->Back();
		TestFalse(TEXT("Cancelling writes nothing"), System->LastAction == FName(TEXT("Save")));
	}
	else
	{
		TestTrue(TEXT("An empty slot is written straight away"), System->LastAction == FName(TEXT("Save")));
		TestEqual(TEXT("The chosen slot is written"), System->LastActionSlot, 0);
		TestEqual(TEXT("Saving steps back to the pause menu"), static_cast<int32>(System->Current()),
			static_cast<int32>(EFarmMenu::PauseMenu));
		System->Push(EFarmMenu::SaveSlots);
	}

	Slots->PickSlot(INDEX_NONE);
	TestEqual(TEXT("Back picks no slot"), Slots->LastPickedSlot, static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("Back returns to the pause menu"), static_cast<int32>(System->Current()),
		static_cast<int32>(EFarmMenu::PauseMenu));

	Slots->ReleaseSlateResources(true);

	// Reading a slot that holds nothing does nothing at all: no load, no prompt.
	System->Open(EFarmMenu::MainMenu);
	System->Push(EFarmMenu::LoadSlots);
	USaveSlotWidget* Loading = NewObject<USaveSlotWidget>();
	Loading->SetMenuSystem(System);
	Loading->Configure(false);
	Loading->Initialize();
	TSharedRef<SWidget> LoadingWidget = Loading->TakeWidget();

	TestFalse(TEXT("Configured for loading"), Loading->IsSaving());
	TestEqual(TEXT("Loading reports itself as the load screen"), static_cast<int32>(Loading->MenuId()),
		static_cast<int32>(EFarmMenu::LoadSlots));

	int32 EmptySlot = INDEX_NONE;
	for (int32 Index = 0; Index < UFarmSaveGame::NumSlots; ++Index)
	{
		if (!UFarmSaveGame::SlotExists(Index))
		{
			EmptySlot = Index;
			break;
		}
	}
	if (EmptySlot != INDEX_NONE)
	{
		Loading->PickSlot(EmptySlot);
		TestFalse(TEXT("An empty slot cannot be loaded"), System->LastAction == FName(TEXT("Load")));
		TestEqual(TEXT("And the slot list stays up"), static_cast<int32>(System->Current()),
			static_cast<int32>(EFarmMenu::LoadSlots));
		// Deleting a slot with nothing in it is refused too, so there is nothing to confirm.
		Loading->DeleteSlotAt(EmptySlot);
		TestFalse(TEXT("An empty slot cannot be deleted"), System->LastAction == FName(TEXT("Delete")));
		TestFalse(TEXT("And nothing is asked"), System->Current() == EFarmMenu::Confirm);
	}

	Loading->ReleaseSlateResources(true);
	return true;
}

// Every screen must take the keyboard when it opens, or Enter and Esc do nothing after a click.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmMenuKeyboardTest, "AnimalFarm.Menus.Keyboard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmMenuKeyboardTest::RunTest(const FString& Parameters)
{
	UFarmMenuSubsystem* System = MakeTestSystem();
	auto Check = [this, System](UFarmMenuWidget* Menu, const TCHAR* Name)
	{
		Menu->SetMenuSystem(System);
		Menu->Initialize();
		TSharedRef<SWidget> Slate = Menu->TakeWidget();
		TestTrue(FString::Printf(TEXT("%s takes the keyboard"), Name), Slate->SupportsKeyboardFocus());
		const UWidget* Entry = Menu->GetDesiredFocusWidget();
		TestTrue(FString::Printf(TEXT("%s gives it to an entry that can be chosen"), Name), Entry && Entry->GetIsEnabled());
		Menu->ReleaseSlateResources(true);
	};

	Check(NewObject<UMainMenuWidget>(), TEXT("The title screen"));
	Check(NewObject<UPauseMenuWidget>(), TEXT("The pause menu"));
	USaveSlotWidget* Saving = NewObject<USaveSlotWidget>();
	Saving->Configure(true);
	Check(Saving, TEXT("The save screen"));

	// A prompt that throws work away starts on Cancel; any other starts on its first entry.
	auto EnterAccepts = [this, System](bool bDanger)
	{
		UFarmConfirmWidget* Prompt = NewObject<UFarmConfirmWidget>();
		Prompt->SetMenuSystem(System);
		Prompt->Configure(FText::GetEmpty(), FText::GetEmpty(), FText::GetEmpty(), bDanger);
		Prompt->Initialize();
		TSharedRef<SWidget> Slate = Prompt->TakeWidget();
		if (UFarmMenuEntryButton* Entry = Cast<UFarmMenuEntryButton>(Prompt->GetDesiredFocusWidget())) Entry->OnClicked.Broadcast();
		TestTrue(TEXT("Enter answers the prompt"), Prompt->bAnswered);
		Prompt->ReleaseSlateResources(true);
		return Prompt->bAccepted;
	};
	TestFalse(TEXT("Enter on a costly prompt cancels"), EnterAccepts(true));
	TestTrue(TEXT("Enter on a plain prompt accepts"), EnterAccepts(false));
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
	// Whatever the computer's clock says now is what a save made now should say.
	auto ClockText = []() { return FText::AsDateTime(FDateTime::Now(), EDateTimeStyle::Short, EDateTimeStyle::Short, FText::GetInvariantTimeZone()).ToString(); };
	const FString Before = ClockText();
	Save->SavedAtUtc = FDateTime::UtcNow();
	const FString Shown = Save->DescribeSaveTime().ToString();
	TestTrue(FString::Printf(TEXT("The timestamp '%s' matches the clock '%s'"), *Shown, *Before), Shown == Before || Shown == ClockText());

	// Both directions refuse a missing player instead of crashing.
	TestNull(TEXT("Nothing to capture without a player"), UFarmSaveGame::CaptureFrom(nullptr));
	TestFalse(TEXT("Nothing to apply without a player"), Save->ApplyTo(nullptr));
	return true;
}

// The menu sizes are what keeps a screen from opening as a sliver, so they are worth holding
// to something sane rather than only being eyeballed in the editor.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmMenuSizeTest, "AnimalFarm.Menus.Sizes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmMenuSizeTest::RunTest(const FString& Parameters)
{
	const EFarmMenu Screens[] = {
		EFarmMenu::MainMenu, EFarmMenu::PauseMenu, EFarmMenu::Settings,
		EFarmMenu::SaveSlots, EFarmMenu::LoadSlots, EFarmMenu::Confirm
	};
	for (const EFarmMenu Menu : Screens)
	{
		const FVector2D Size = UFarmMenuSubsystem::MenuSize(Menu);
		TestTrue(TEXT("Wide enough to read"), Size.X >= 300.0f);
		TestTrue(TEXT("Tall enough to read"), Size.Y >= 200.0f);
		// 720p is the smallest window worth supporting, so nothing may exceed it.
		TestTrue(TEXT("Fits a 1280x720 window"), Size.X <= 1280.0f && Size.Y <= 720.0f);
	}
	return true;
}

#endif
