#pragma once

#include "CoreMinimal.h"
#include "UI/FarmMenuWidget.h"
#include "PauseMenuWidget.generated.h"

class UVerticalBox;

UENUM()
enum class EPauseMenuAction : uint8
{
	Resume,
	SaveGame,
	LoadGame,
	Settings,
	QuitToMainMenu
};

// Pause menu: resume, save, load, settings and quit back to the title screen. Esc and P open
// and close it, and the farm stays paused for as long as it is up.
UCLASS()
class ANIMALFARM_API UPauseMenuWidget : public UFarmMenuWidget
{
	GENERATED_BODY()

public:
	virtual EFarmMenu MenuId() const override { return EFarmMenu::PauseMenu; }

	void Activate(EPauseMenuAction Action);

	virtual void OnEntryClicked(int32 Command) override;

	// True when at least one slot has been written, which greys out Load Game when not.
	bool HasAnySave() const;

	EPauseMenuAction LastAction = EPauseMenuAction::Resume;
	bool bActivated = false;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};
