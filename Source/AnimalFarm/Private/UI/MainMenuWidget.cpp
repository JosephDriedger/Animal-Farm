#include "UI/MainMenuWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FarmSaveGame.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/FarmMenuTypes.h"
#include "UI/FarmUIStyle.h"

void UMainMenuButton::Setup(UMainMenuWidget* InOwner, EMainMenuAction InAction, const FText& Label, bool bPrimary)
{
	OwnerWidget = InOwner;
	Action = InAction;
	OnClicked.AddUniqueDynamic(this, &UMainMenuButton::Run);
	FarmUI::StyleButton(this, bPrimary ? FarmUI::EButtonKind::Primary : FarmUI::EButtonKind::Option);
	FarmUI::SetButtonLabel(this, Label, 16.0f);
}

void UMainMenuButton::Run()
{
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	if (OwnerWidget) OwnerWidget->Activate(Action);
}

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
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = FarmUI::MakePanel(WidgetTree, FMargin(32.0f, 28.0f));
	UVerticalBox* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Layout);
	WidgetTree->RootWidget = Background;

	// Title block, centred so it reads as a title screen rather than a settings panel.
	UTextBlock* Title = FarmUI::MakeText(WidgetTree, NSLOCTEXT("MainMenu", "Title", "Animal Farm"), 40.0f, true);
	Title->SetJustification(ETextJustify::Center);
	Layout->AddChildToVerticalBox(Title);
	UTextBlock* Tagline = FarmUI::MakeText(WidgetTree, NSLOCTEXT("MainMenu", "Tagline", "Raise crops, keep sheep, make a living."), 13.0f, false, FarmUI::Colors::Muted);
	Tagline->SetJustification(ETextJustify::Center);
	Layout->AddChildToVerticalBox(Tagline)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	Layout->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 20.0f, 0.0f, 14.0f));

	Body = WidgetTree->ConstructWidget<UVerticalBox>();
	Layout->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	const bool bHasSave = HasAnySave();
	AddEntry(EMainMenuAction::NewGame, NSLOCTEXT("MainMenu", "NewGame", "New Game"),
		NSLOCTEXT("MainMenu", "NewGameNote", "Start a fresh farm."), true, true);
	AddEntry(EMainMenuAction::LoadGame, NSLOCTEXT("MainMenu", "LoadGame", "Load Game"),
		bHasSave
			? NSLOCTEXT("MainMenu", "LoadGameNote", "Pick up a saved farm.")
			: NSLOCTEXT("MainMenu", "LoadGameEmpty", "No saves yet."),
		false, bHasSave);
	AddEntry(EMainMenuAction::Settings, NSLOCTEXT("MainMenu", "Settings", "Settings"),
		NSLOCTEXT("MainMenu", "SettingsNote", "Audio, graphics and controls."), false, true);
	AddEntry(EMainMenuAction::Quit, NSLOCTEXT("MainMenu", "Quit", "Quit"),
		NSLOCTEXT("MainMenu", "QuitNote", "Close the game."), false, true);

	Layout->AddChildToVerticalBox(FarmUI::MakeHintBar(WidgetTree, {
		{ NSLOCTEXT("MainMenu", "EnterKey", "Enter"), NSLOCTEXT("MainMenu", "EnterHint", "Choose") },
		{ NSLOCTEXT("MainMenu", "F10Key", "F10"), NSLOCTEXT("MainMenu", "F10Hint", "Settings") }
	}))->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));

	return Super::RebuildWidget();
}

void UMainMenuWidget::AddEntry(EMainMenuAction Action, const FText& Label, const FText& Note, bool bPrimary, bool bEnabled)
{
	if (!Body) return;
	UMainMenuButton* Button = WidgetTree->ConstructWidget<UMainMenuButton>();
	Button->Setup(this, Action, Label, bPrimary);
	Button->SetIsEnabled(bEnabled);
	Body->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));

	UTextBlock* NoteText = FarmUI::MakeText(WidgetTree, Note, 11.0f, false, FarmUI::Colors::Muted);
	NoteText->SetJustification(ETextJustify::Center);
	Body->AddChildToVerticalBox(NoteText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
}

void UMainMenuWidget::Activate(EMainMenuAction Action)
{
	LastAction = Action;
	bActivated = true;
	if (!bLiveMenu) return;
	switch (Action)
	{
	case EMainMenuAction::NewGame: StartNewGame(); break;
	case EMainMenuAction::LoadGame: OpenSlots(false); break;
	case EMainMenuAction::Settings: OpenSettings(); break;
	case EMainMenuAction::Quit: QuitGame(); break;
	}
}

void UMainMenuWidget::StartNewGame()
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		Player->CloseMenus();
		return;
	}
	RemoveFromParent();
}

void UMainMenuWidget::OpenSlots(bool bSaving)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		Player->OpenSaveSlots(bSaving, EFarmMenu::MainMenu);
	}
}

void UMainMenuWidget::OpenSettings()
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		Player->OpenSettingsFrom(EFarmMenu::MainMenu);
	}
}

void UMainMenuWidget::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
