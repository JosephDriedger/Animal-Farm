#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "Components/Button.h"
#include "MainMenuWidget.generated.h"

class UMainMenuWidget;
class UTextBlock;
class UVerticalBox;

UENUM()
enum class EMainMenuAction : uint8
{
	NewGame,
	LoadGame,
	Settings,
	Quit
};

UCLASS()
class ANIMALFARM_API UMainMenuButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(UMainMenuWidget* InOwner, EMainMenuAction InAction, const FText& Label, bool bPrimary);

private:
	UPROPERTY()
	TObjectPtr<UMainMenuWidget> OwnerWidget;
	EMainMenuAction Action = EMainMenuAction::NewGame;

	UFUNCTION()
	void Run();
};

// Title screen: New Game, Load Game, Settings and Quit. The game has a single level, so
// this opens over it with the farm paused behind the backdrop rather than on a menu map.
UCLASS()
class ANIMALFARM_API UMainMenuWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	// Runs a menu entry. Public so tests can drive the menu without clicking Slate.
	void Activate(EMainMenuAction Action);

	// False when no slot has been written yet, which greys out Load Game.
	bool HasAnySave() const;

	// Off: pick the entry and record it without touching the world, pause state or disk.
	bool bLiveMenu = true;

	// The last entry run, for tests.
	EMainMenuAction LastAction = EMainMenuAction::NewGame;
	bool bActivated = false;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<UVerticalBox> Body;

	void AddEntry(EMainMenuAction Action, const FText& Label, const FText& Note, bool bPrimary, bool bEnabled);
	void StartNewGame();
	void OpenSlots(bool bSaving);
	void OpenSettings();
	void QuitGame();
};
