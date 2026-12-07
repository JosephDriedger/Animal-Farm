#pragma once

#include "CoreMinimal.h"
#include "UI/FarmMenuWidget.h"
#include "MainMenuWidget.generated.h"

class UVerticalBox;

UENUM()
enum class EMainMenuAction : uint8
{
	NewGame,
	LoadGame,
	Settings,
	Quit
};

// Title screen: New Game, Load Game, Settings and Quit. The game has a single level, so this
// opens over it with the farm paused and the menu backdrop turned up almost opaque, rather
// than on a separate menu map.
UCLASS()
class ANIMALFARM_API UMainMenuWidget : public UFarmMenuWidget
{
	GENERATED_BODY()

public:
	virtual EFarmMenu MenuId() const override { return EFarmMenu::MainMenu; }

	// Runs a menu entry. Public so tests can drive the menu without clicking Slate.
	void Activate(EMainMenuAction Action);

	virtual void OnEntryClicked(int32 Command) override;

	// The title screen is the bottom of the stack, so Esc stays put: letting it fall through
	// would drop the player into the farm behind the menu, which is New Game without having
	// chosen it.
	virtual void GoBack() override {}

	// False when no slot has been written yet, which greys out Load Game.
	bool HasAnySave() const;

	// The last entry run, for tests.
	EMainMenuAction LastAction = EMainMenuAction::NewGame;
	bool bActivated = false;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};
