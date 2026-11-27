#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "Components/Button.h"
#include "PauseMenuWidget.generated.h"

class UPauseMenuWidget;
class UVerticalBox;

UENUM()
enum class EPauseMenuAction : uint8
{
	Resume,
	SaveGame,
	Settings,
	QuitToMainMenu
};

UCLASS()
class ANIMALFARM_API UPauseMenuButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(UPauseMenuWidget* InOwner, EPauseMenuAction InAction, const FText& Label, bool bPrimary);

private:
	UPROPERTY()
	TObjectPtr<UPauseMenuWidget> OwnerWidget;
	EPauseMenuAction Action = EPauseMenuAction::Resume;

	UFUNCTION()
	void Run();
};

// Pause menu: resume, save, settings and quit back to the title screen. Esc opens and
// closes it, and the farm is paused for as long as it is up.
UCLASS()
class ANIMALFARM_API UPauseMenuWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	void Activate(EPauseMenuAction Action);

	// Off: record the entry without touching the world, pause state or disk.
	bool bLiveMenu = true;

	EPauseMenuAction LastAction = EPauseMenuAction::Resume;
	bool bActivated = false;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UPROPERTY()
	TObjectPtr<UVerticalBox> Body;

	void AddEntry(EPauseMenuAction Action, const FText& Label, const FText& Note, bool bPrimary);
	void Resume();
};
