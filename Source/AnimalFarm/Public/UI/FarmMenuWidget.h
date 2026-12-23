#pragma once

#include "CoreMinimal.h"
#include "UI/FarmPanelWidget.h"
#include "UI/FarmMenuTypes.h"
#include "UI/FarmUIStyle.h"
#include "Components/Button.h"
#include "FarmMenuWidget.generated.h"

class UFarmMenuSubsystem;
class UFarmMenuWidget;
class UVerticalBox;

// One row in a menu. Every screen shares this instead of writing its own button class: the
// command is that screen's own action enum cast to an int, which it reads back in
// OnEntryClicked.
UCLASS()
class ANIMALFARM_API UFarmMenuEntryButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(UFarmMenuWidget* InOwner, int32 InCommand, const FText& Label, FarmUI::EButtonKind Kind,
		float FontSize = 15.0f);

private:
	UPROPERTY()
	TObjectPtr<UFarmMenuWidget> OwnerWidget;

	int32 Command = 0;

	UFUNCTION()
	void Run();
};

// Base for every menu screen. Gives them all the same frame (wood panel, centred title,
// divider, body, hint bar), routes Esc to Back, and hands the screen the menu system so
// entries navigate the stack instead of reaching into the pawn.
UCLASS(Abstract)
class ANIMALFARM_API UFarmMenuWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	UFarmMenuWidget(const FObjectInitializer& ObjectInitializer);

	// Which screen this is, so the system can tell what sits on top of the stack.
	virtual EFarmMenu MenuId() const { return EFarmMenu::None; }

	// Runs the entry behind Command. Public so tests can drive a menu without Slate.
	virtual void OnEntryClicked(int32 Command) {}

	// The system this screen navigates with: whatever a test injected, otherwise the one on
	// the owning local player.
	UFarmMenuSubsystem* Menus() const;

	// Test seam: use this system instead of the local player's.
	void SetMenuSystem(UFarmMenuSubsystem* InMenus) { InjectedMenus = InMenus; }

	// Esc, and every Back entry: one step up the stack.
	virtual void GoBack();

protected:
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	// Hands the keyboard on to the entry Enter should run, with its outline showing.
	virtual FReply NativeOnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event) override;

	// Builds the shared chrome and returns the empty body box to fill with entries.
	UVerticalBox* BuildMenuFrame(const FText& Title, const FText& Subtitle, float TitleSize = 28.0f);

	// Adds the key hints under the body. Call once, after the body is filled.
	void AddHintRow(std::initializer_list<TPair<FText, FText>> Hints);

	// A full-width entry with a muted note under it. The first one that can be chosen takes the
	// keyboard when the screen opens, unless the screen picks another with SetDesiredFocusWidget.
	UFarmMenuEntryButton* AddMenuEntry(UVerticalBox* Body, int32 Command, const FText& Label,
		const FText& Note, bool bPrimary, bool bEnabled = true);

private:
	UPROPERTY(Transient)
	TObjectPtr<UFarmMenuSubsystem> InjectedMenus;

	UPROPERTY()
	TObjectPtr<UVerticalBox> FrameLayout;
};

// Full-screen shade behind the menus. Unlike the panel backdrop this one swallows clicks, so
// a click that misses the menu cannot reach the farm, and it can go nearly opaque to stand in
// for a title-screen background.
UCLASS()
class ANIMALFARM_API UFarmMenuBackdropWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

public:
	// 0 leaves the farm fully visible, 1 hides it. Set before the widget is built.
	void SetShade(float InShade) { Shade = FMath::Clamp(InShade, 0.0f, 1.0f); }

	// On: the title screen's look, the splash art (with the game's logo on its left) filling
	// the screen, faded in from black the first time the game boots. Falls back to the shade
	// when the splash texture is missing. Set before the widget is built.
	void SetTitleArt(bool bInTitleArt) { bTitleArt = bInTitleArt; }

	// Text on a panel along the bottom: makes this the loading screen. Set before the widget is built.
	void SetCaption(const FText& InCaption) { Caption = InCaption; }

	// The splash texture, or null when it is not in the project.
	static UTexture2D* LoadSplashArt();

	// Whether the title art is up, for tests.
	bool IsShowingTitleArt() const { return bShowingTitleArt; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	float Shade = 0.6f;
	bool bTitleArt = false;
	bool bShowingTitleArt = false;
	FText Caption;

	// The black cover the boot fade lifts, and how far it has got.
	UPROPERTY(Transient)
	TObjectPtr<UWidget> BootCover;
	float BootFade = 0.0f;
};
