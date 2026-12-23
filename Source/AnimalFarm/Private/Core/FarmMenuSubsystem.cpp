#include "Core/FarmMenuSubsystem.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Character/PlayerCharacter.h"
#include "Core/FarmSaveGame.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/ConfirmWidget.h"
#include "UI/FarmMenuWidget.h"
#include "UI/MainMenuWidget.h"
#include "UI/PauseMenuWidget.h"
#include "UI/SaveSlotWidget.h"
#include "UI/SettingsWidget.h"
#include "UObject/StrongObjectPtr.h"

FVector2D UFarmMenuSubsystem::MenuSize(EFarmMenu Menu)
{
	switch (Menu)
	{
	case EFarmMenu::MainMenu: return FVector2D(470.0f, 600.0f);
	case EFarmMenu::PauseMenu: return FVector2D(430.0f, 600.0f);
	case EFarmMenu::Settings: return FVector2D(660.0f, 680.0f);
	case EFarmMenu::SaveSlots:
	case EFarmMenu::LoadSlots: return FVector2D(560.0f, 620.0f);
	case EFarmMenu::Confirm: return FVector2D(470.0f, 340.0f);
	default: return FVector2D(470.0f, 560.0f);
	}
}

APlayerController* UFarmMenuSubsystem::Controller() const
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer<ULocalPlayer>();
	return LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
}

void UFarmMenuSubsystem::Record(const FName& Action, int32 SlotIndex)
{
	LastAction = Action;
	LastActionSlot = SlotIndex;
}

void UFarmMenuSubsystem::Open(EFarmMenu Menu)
{
	if (Menu == EFarmMenu::None)
	{
		CloseAll();
		return;
	}
	const bool bWasOpen = IsOpen();
	Stack.Reset();
	Stack.Add(Menu);
	if (!bWasOpen && bLiveMenus)
	{
		if (APlayerController* PC = Controller()) UFarmAudioSubsystem::Play(PC, EFarmSound::UIOpen);
	}
	ShowCurrent();
}

void UFarmMenuSubsystem::Push(EFarmMenu Menu)
{
	if (Menu == EFarmMenu::None || bLoading) return;
	Stack.Add(Menu);
	ShowCurrent();
}

void UFarmMenuSubsystem::Back()
{
	if (Stack.Num() == 0 || bLoading) return;
	Stack.Pop();
	if (Stack.Num() == 0)
	{
		CloseAll();
		return;
	}
	ShowCurrent();
}

void UFarmMenuSubsystem::CloseAll()
{
	const bool bWasOpen = IsOpen();
	Stack.Reset();
	PendingAccepted = nullptr;
	if (!bLiveMenus) return;
	if (bWasOpen)
	{
		if (APlayerController* PC = Controller()) UFarmAudioSubsystem::Play(PC, EFarmSound::UIClose);
	}
	TearDown();
}

void UFarmMenuSubsystem::TogglePauseMenu()
{
	// The title screen has no farm behind it to go back to, so Esc there does nothing.
	if (Root() == EFarmMenu::MainMenu || bLoading) return;
	if (IsOpen())
	{
		CloseAll();
		return;
	}
	Open(EFarmMenu::PauseMenu);
}

void UFarmMenuSubsystem::AskConfirm(const FText& Title, const FText& Question, const FText& AcceptLabel,
	bool bDanger, TFunction<void()> Accepted)
{
	PendingTitle = Title;
	PendingQuestion = Question;
	PendingAccept = AcceptLabel;
	bPendingDanger = bDanger;
	PendingAccepted = MoveTemp(Accepted);
	Push(EFarmMenu::Confirm);
}

void UFarmMenuSubsystem::ConfirmAccepted()
{
	// Take the callback off the subsystem first: Back() may close the stack, which clears it.
	TFunction<void()> Accepted = MoveTemp(PendingAccepted);
	PendingAccepted = nullptr;
	// Leave the prompt before acting, so the action lands on the screen underneath it.
	Back();
	if (Accepted) Accepted();
}

void UFarmMenuSubsystem::ShowCurrent()
{
	if (!bLiveMenus) return;
	APlayerController* PC = Controller();
	if (!PC) return;

	const EFarmMenu Menu = Current();
	if (Menu == EFarmMenu::None)
	{
		TearDown();
		return;
	}

	// The gameplay panels (inventory, shop, build mode) are not part of the stack, so drop
	// whichever one is up before a menu takes the screen.
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(PC->GetPawn()))
	{
		Player->CloseGameplayPanel();
	}

	if (Screen)
	{
		Screen->RemoveFromParent();
		Screen = nullptr;
	}

	UGameViewportSubsystem* Viewport = UGameViewportSubsystem::Get();
	if (!Backdrop && Viewport)
	{
		Backdrop = CreateWidget<UFarmMenuBackdropWidget>(PC, UFarmMenuBackdropWidget::StaticClass());
		if (Backdrop)
		{
			// The title screen shows the splash art and logo, so it reads as a title screen
			// rather than a panel floating over gameplay (without the art it all but hides
			// the farm). In-game menus only dim it.
			Backdrop->SetShade(Root() == EFarmMenu::MainMenu ? 0.93f : 0.6f);
			Backdrop->SetTitleArt(Root() == EFarmMenu::MainMenu);
			FGameViewportWidgetSlot BackdropSlot;
			BackdropSlot.Anchors = FAnchors(0.0f, 0.0f, 1.0f, 1.0f);
			BackdropSlot.Offsets = FMargin(0.0f);
			// Above the HUD and the gameplay panels, which sit at 9 and 10.
			BackdropSlot.ZOrder = 50;
			Viewport->AddWidget(Backdrop, BackdropSlot);
		}
	}

	Screen = CreateScreen(Menu, PC);
	if (!Screen) return;

	const FVector2D Size = MenuSize(Menu);
	FGameViewportWidgetSlot ScreenSlot;
	// Over the title art the menus stand to the right, clear of the logo on the left.
	ScreenSlot.Anchors = Backdrop && Backdrop->IsShowingTitleArt() ? FAnchors(0.72f, 0.5f) : FAnchors(0.5f, 0.5f);
	ScreenSlot.Alignment = FVector2D(0.5f, 0.5f);
	ScreenSlot.Offsets = FMargin(0.0f, 0.0f, Size.X, Size.Y);
	ScreenSlot.ZOrder = 51;
	if (Viewport)
	{
		Viewport->AddWidget(Screen, ScreenSlot);
	}
	else
	{
		Screen->AddToViewport(51);
	}

	FInputModeGameAndUI Mode;
	Mode.SetWidgetToFocus(Screen->TakeWidget());
	Mode.SetHideCursorDuringCapture(false);
	PC->SetInputMode(Mode);
	PC->bShowMouseCursor = true;
	SetFarmPaused(true);
}

void UFarmMenuSubsystem::TearDown()
{
	if (Screen)
	{
		Screen->RemoveFromParent();
		Screen = nullptr;
	}
	if (Backdrop)
	{
		Backdrop->RemoveFromParent();
		Backdrop = nullptr;
	}
	if (APlayerController* PC = Controller())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
	SetFarmPaused(false);
}

void UFarmMenuSubsystem::RunBehindLoadingScreen(const FText& Caption, TFunction<void()> Work)
{
	if (bLoading) return;
	bLoading = true;
	// Nothing left to click or press a second time.
	if (Screen)
	{
		Screen->RemoveFromParent();
		Screen = nullptr;
	}
	APlayerController* PC = Controller();
	UGameViewportSubsystem* Viewport = UGameViewportSubsystem::Get();
	if (PC && Viewport)
	{
		LoadingScreen = CreateWidget<UFarmMenuBackdropWidget>(PC, UFarmMenuBackdropWidget::StaticClass());
		if (LoadingScreen)
		{
			LoadingScreen->SetShade(1.0f);
			LoadingScreen->SetTitleArt(true);
			LoadingScreen->SetCaption(Caption);
			// Fully there on its first frame, since there may be no second one for a while.
			LoadingScreen->IntroSeconds = 0.0f;
			FGameViewportWidgetSlot LoadingSlot;
			LoadingSlot.Anchors = FAnchors(0.0f, 0.0f, 1.0f, 1.0f);
			LoadingSlot.Offsets = FMargin(0.0f);
			LoadingSlot.ZOrder = 60;
			Viewport->AddWidget(LoadingScreen, LoadingSlot);
		}
	}

	// The core ticker rather than a timer: the farm is paused, and world timers stop with it.
	LoadingTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,
		[this, Work = MoveTemp(Work), Frame = 0](float) mutable
		{
			++Frame;
			// A few frames for the screen to be drawn and shown, then a few for the farm to settle.
			if (Frame == 3) Work();
			if (Frame < 8) return true;
			EndLoading();
			return false;
		}));
}

void UFarmMenuSubsystem::EndLoading()
{
	bLoading = false;
	if (LoadingScreen)
	{
		LoadingScreen->RemoveFromParent();
		LoadingScreen = nullptr;
	}
}

void UFarmMenuSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(LoadingTicker);
	EndLoading();
	Super::Deinitialize();
}

UFarmMenuWidget* UFarmMenuSubsystem::CreateScreen(EFarmMenu Menu, APlayerController* PC)
{
	switch (Menu)
	{
	case EFarmMenu::MainMenu:
		return CreateWidget<UMainMenuWidget>(PC, UMainMenuWidget::StaticClass());
	case EFarmMenu::PauseMenu:
		return CreateWidget<UPauseMenuWidget>(PC, UPauseMenuWidget::StaticClass());
	case EFarmMenu::Settings:
		return CreateWidget<USettingsWidget>(PC, USettingsWidget::StaticClass());
	case EFarmMenu::SaveSlots:
	case EFarmMenu::LoadSlots:
	{
		USaveSlotWidget* Slots = CreateWidget<USaveSlotWidget>(PC, USaveSlotWidget::StaticClass());
		// The rows are built when the widget takes its Slate widget, so the mode has to be
		// set before it reaches the viewport.
		if (Slots) Slots->Configure(Menu == EFarmMenu::SaveSlots);
		return Slots;
	}
	case EFarmMenu::Confirm:
	{
		UFarmConfirmWidget* Prompt = CreateWidget<UFarmConfirmWidget>(PC, UFarmConfirmWidget::StaticClass());
		if (Prompt) Prompt->Configure(PendingTitle, PendingQuestion, PendingAccept, bPendingDanger);
		return Prompt;
	}
	default:
		return nullptr;
	}
}

void UFarmMenuSubsystem::SetFarmPaused(bool bPaused)
{
	if (APlayerController* PC = Controller()) PC->SetPause(bPaused);
}

void UFarmMenuSubsystem::StartNewGame()
{
	Record(TEXT("NewGame"));
	ActiveSlot = INDEX_NONE;
	CloseAll();
}

void UFarmMenuSubsystem::QuitToDesktop()
{
	Record(TEXT("QuitToDesktop"));
	if (!bLiveMenus) return;
	APlayerController* PC = Controller();
	if (!PC) return;
	UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
}

void UFarmMenuSubsystem::QuitToTitle()
{
	Record(TEXT("QuitToTitle"));
	ActiveSlot = INDEX_NONE;
	if (!bLiveMenus) return;
	APlayerController* PC = Controller();
	if (!PC || !PC->GetWorld()) return;
	// Reload the level rather than just swapping the screen, so the farm behind the title is a
	// clean one and New Game really does start over. BeginPlay puts the title screen back up
	// once the level has loaded.
	RunBehindLoadingScreen(NSLOCTEXT("Menus", "Leaving", "Loading..."), [this]()
	{
		CloseAll();
		APlayerController* Player = Controller();
		UWorld* World = Player ? Player->GetWorld() : nullptr;
		if (World) UGameplayStatics::OpenLevel(World, FName(*World->GetName()));
	});
}

bool UFarmMenuSubsystem::SaveToSlot(int32 SlotIndex)
{
	Record(TEXT("Save"), SlotIndex);
	if (!bLiveMenus)
	{
		ActiveSlot = SlotIndex;
		return true;
	}
	APlayerController* PC = Controller();
	APlayerCharacter* Player = PC ? Cast<APlayerCharacter>(PC->GetPawn()) : nullptr;
	if (!Player) return false;
	const bool bSaved = UFarmSaveGame::SaveToSlot(Player, SlotIndex);
	if (bSaved) ActiveSlot = SlotIndex;
	return bSaved;
}

int32 UFarmMenuSubsystem::Autosave()
{
	int32 Slot = ActiveSlot;
	if (Slot == INDEX_NONE)
	{
		for (int32 Index = 0; Index < UFarmSaveGame::NumSlots; ++Index)
		{
			if (!UFarmSaveGame::SlotExists(Index))
			{
				Slot = Index;
				break;
			}
		}
	}
	Record(TEXT("Autosave"), Slot);
	if (Slot == INDEX_NONE) return INDEX_NONE;
	if (!bLiveMenus)
	{
		ActiveSlot = Slot;
		return Slot;
	}
	return SaveToSlot(Slot) ? Slot : INDEX_NONE;
}

bool UFarmMenuSubsystem::LoadSlot(int32 SlotIndex)
{
	Record(TEXT("Load"), SlotIndex);
	if (!bLiveMenus)
	{
		ActiveSlot = SlotIndex;
		return true;
	}
	APlayerController* PC = Controller();
	APlayerCharacter* Player = PC ? Cast<APlayerCharacter>(PC->GetPawn()) : nullptr;
	const UFarmSaveGame* Save = UFarmSaveGame::Peek(SlotIndex);
	if (!Player || !Save || bLoading) return false;
	RunBehindLoadingScreen(NSLOCTEXT("Menus", "Loading", "Loading Your Farm..."),
		[this, SlotIndex, Kept = TStrongObjectPtr<const UFarmSaveGame>(Save)]()
		{
			APlayerController* Owner = Controller();
			APlayerCharacter* Farmer = Owner ? Cast<APlayerCharacter>(Owner->GetPawn()) : nullptr;
			if (Farmer) Kept->ApplyTo(Farmer);
			ActiveSlot = SlotIndex;
			// Hand the player their farm back whether or not every value restored, so a partial load
			// cannot leave them stuck behind a menu.
			CloseAll();
		});
	return true;
}

bool UFarmMenuSubsystem::DeleteSlot(int32 SlotIndex)
{
	Record(TEXT("Delete"), SlotIndex);
	if (!bLiveMenus) return true;
	const bool bDeleted = UFarmSaveGame::DeleteSlot(SlotIndex);
	// The farm in play no longer has a slot; its next autosave finds a free one.
	if (bDeleted && SlotIndex == ActiveSlot) ActiveSlot = INDEX_NONE;
	// Rebuild the list so the row reads as empty straight away.
	ShowCurrent();
	return bDeleted;
}
