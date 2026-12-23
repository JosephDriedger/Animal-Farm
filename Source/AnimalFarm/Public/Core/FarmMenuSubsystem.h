#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/FarmMenuTypes.h"
#include "FarmMenuSubsystem.generated.h"

class APlayerController;
class UFarmMenuBackdropWidget;
class UFarmMenuWidget;

// The menu system. It keeps a stack of screens, so Back always returns the player where they
// came from; it owns the shade drawn behind them and the input mode; and it holds the farm
// paused for as long as any menu is up.
//
// Lives on the local player rather than the pawn, so the menus survive respawns and the level
// reload behind "Quit to Main Menu".
UCLASS()
class ANIMALFARM_API UFarmMenuSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	// Opens Menu as the only screen, so Back from it leaves the menus entirely.
	void Open(EFarmMenu Menu);

	// Opens Menu in front of the current screen, so Back returns to that screen.
	void Push(EFarmMenu Menu);

	// One step back, closing the menus when the last screen goes.
	void Back();

	// Drops every screen and hands control back to the player.
	void CloseAll();

	// Esc and P: opens the pause menu, or closes an open stack. Does nothing on the title
	// screen, where there is no farm to go back to yet.
	void TogglePauseMenu();

	bool IsOpen() const { return Stack.Num() > 0; }

	// The screen on top, which is the one on display.
	EFarmMenu Current() const { return Stack.Num() > 0 ? Stack.Last() : EFarmMenu::None; }

	// The screen at the bottom: tells a sub-screen whether it was reached from the title
	// screen or from a game already in progress.
	EFarmMenu Root() const { return Stack.Num() > 0 ? Stack[0] : EFarmMenu::None; }

	int32 Depth() const { return Stack.Num(); }

	// Asks the player to confirm, then runs Accepted if they say yes. Cancel just goes back.
	void AskConfirm(const FText& Title, const FText& Question, const FText& AcceptLabel, bool bDanger,
		TFunction<void()> Accepted);

	// Called by the confirm screen when the player accepts.
	void ConfirmAccepted();

	const FText& ConfirmTitle() const { return PendingTitle; }
	const FText& ConfirmQuestion() const { return PendingQuestion; }
	const FText& ConfirmAcceptLabel() const { return PendingAccept; }
	bool ConfirmIsDanger() const { return bPendingDanger; }

	// The actions that touch the world or the disk. They live here, not on the screens, so a
	// confirm prompt can still run one after the screen that asked for it has gone.
	void StartNewGame();
	void QuitToDesktop();
	void QuitToTitle();
	bool SaveToSlot(int32 SlotIndex);
	// False when there is nothing to load. Otherwise the farm comes back a moment later, behind the
	// loading screen.
	bool LoadSlot(int32 SlotIndex);
	bool DeleteSlot(int32 SlotIndex);

	// The end-of-day autosave (#41). Writes the slot this farm was last saved to or loaded
	// from; a farm that has neither takes the first empty slot, so an autosave never writes
	// over a different farm. Returns the slot written, or INDEX_NONE when there was none free
	// or the write failed.
	int32 Autosave();

	// The slot this farm belongs to, or INDEX_NONE for a new farm that was never saved.
	int32 GetActiveSlot() const { return ActiveSlot; }

	// True from when a load is asked for until its loading screen is gone.
	bool IsLoading() const { return bLoading; }

	virtual void Deinitialize() override;

	// Off: move through the stack without creating widgets, pausing, changing the input mode
	// or touching the disk. Tests set this and then assert on the stack.
	bool bLiveMenus = true;

	// The last world or disk action asked for, recorded whether or not it ran, for tests.
	FName LastAction;
	int32 LastActionSlot = INDEX_NONE;

	// On-screen size for each menu.
	static FVector2D MenuSize(EFarmMenu Menu);

private:
	TArray<EFarmMenu> Stack;

	int32 ActiveSlot = INDEX_NONE;

	UPROPERTY(Transient)
	TObjectPtr<UFarmMenuWidget> Screen;

	UPROPERTY(Transient)
	TObjectPtr<UFarmMenuBackdropWidget> Backdrop;

	UPROPERTY(Transient)
	TObjectPtr<UFarmMenuBackdropWidget> LoadingScreen;

	bool bLoading = false;
	FTSTicker::FDelegateHandle LoadingTicker;

	// Puts the loading screen up, runs Work once it has been drawn, then takes it down. Work may
	// hold up the frame; the screen stays on display meanwhile.
	void RunBehindLoadingScreen(const FText& Caption, TFunction<void()> Work);
	void EndLoading();

	FText PendingTitle;
	FText PendingQuestion;
	FText PendingAccept;
	bool bPendingDanger = false;
	TFunction<void()> PendingAccepted;

	APlayerController* Controller() const;
	void ShowCurrent();
	void TearDown();
	UFarmMenuWidget* CreateScreen(EFarmMenu Menu, APlayerController* PC);
	void SetFarmPaused(bool bPaused);
	void Record(const FName& Action, int32 SlotIndex = INDEX_NONE);
};
