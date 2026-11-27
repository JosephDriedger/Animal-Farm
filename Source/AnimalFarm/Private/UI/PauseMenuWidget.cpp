#include "UI/PauseMenuWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "UI/FarmMenuTypes.h"
#include "UI/FarmUIStyle.h"

void UPauseMenuButton::Setup(UPauseMenuWidget* InOwner, EPauseMenuAction InAction, const FText& Label, bool bPrimary)
{
	OwnerWidget = InOwner;
	Action = InAction;
	OnClicked.AddUniqueDynamic(this, &UPauseMenuButton::Run);
	FarmUI::StyleButton(this, bPrimary ? FarmUI::EButtonKind::Primary : FarmUI::EButtonKind::Option);
	FarmUI::SetButtonLabel(this, Label, 15.0f);
}

void UPauseMenuButton::Run()
{
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	if (OwnerWidget) OwnerWidget->Activate(Action);
}

TSharedRef<SWidget> UPauseMenuWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = FarmUI::MakePanel(WidgetTree, FMargin(28.0f, 24.0f));
	UVerticalBox* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Layout);
	WidgetTree->RootWidget = Background;

	UTextBlock* Title = FarmUI::MakeText(WidgetTree, NSLOCTEXT("Pause", "Title", "Paused"), 28.0f, true);
	Title->SetJustification(ETextJustify::Center);
	Layout->AddChildToVerticalBox(Title);
	UTextBlock* Note = FarmUI::MakeText(WidgetTree, NSLOCTEXT("Pause", "Subtitle", "The farm is on hold."), 12.0f, false, FarmUI::Colors::Muted);
	Note->SetJustification(ETextJustify::Center);
	Layout->AddChildToVerticalBox(Note)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	Layout->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 12.0f));

	Body = WidgetTree->ConstructWidget<UVerticalBox>();
	Layout->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	AddEntry(EPauseMenuAction::Resume, NSLOCTEXT("Pause", "Resume", "Resume"),
		NSLOCTEXT("Pause", "ResumeNote", "Back to the farm."), true);
	AddEntry(EPauseMenuAction::SaveGame, NSLOCTEXT("Pause", "Save", "Save Game"),
		NSLOCTEXT("Pause", "SaveNote", "Write this farm to a slot."), false);
	AddEntry(EPauseMenuAction::Settings, NSLOCTEXT("Pause", "Settings", "Settings"),
		NSLOCTEXT("Pause", "SettingsNote", "Audio, graphics and controls."), false);
	AddEntry(EPauseMenuAction::QuitToMainMenu, NSLOCTEXT("Pause", "Quit", "Quit to Main Menu"),
		NSLOCTEXT("Pause", "QuitNote", "Unsaved progress is lost."), false);

	Layout->AddChildToVerticalBox(FarmUI::MakeHintBar(WidgetTree, {
		{ NSLOCTEXT("Pause", "EscKey", "Esc"), NSLOCTEXT("Pause", "EscAction", "Resume") } }))
		->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));

	return Super::RebuildWidget();
}

void UPauseMenuWidget::AddEntry(EPauseMenuAction Action, const FText& Label, const FText& Note, bool bPrimary)
{
	if (!Body) return;
	UPauseMenuButton* Button = WidgetTree->ConstructWidget<UPauseMenuButton>();
	Button->Setup(this, Action, Label, bPrimary);
	Body->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));

	UTextBlock* NoteText = FarmUI::MakeText(WidgetTree, Note, 11.0f, false, FarmUI::Colors::Muted);
	NoteText->SetJustification(ETextJustify::Center);
	Body->AddChildToVerticalBox(NoteText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
}

void UPauseMenuWidget::Activate(EPauseMenuAction Action)
{
	LastAction = Action;
	bActivated = true;
	if (!bLiveMenu) return;
	APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn());
	switch (Action)
	{
	case EPauseMenuAction::Resume:
		Resume();
		break;
	case EPauseMenuAction::SaveGame:
		if (Player) Player->OpenSaveSlots(true, EFarmMenu::PauseMenu);
		break;
	case EPauseMenuAction::Settings:
		if (Player) Player->OpenSettingsFrom(EFarmMenu::PauseMenu);
		break;
	case EPauseMenuAction::QuitToMainMenu:
		// Reload the level rather than just swapping the panel, so the farm behind the
		// title screen is a clean one and New Game really does start over. BeginPlay puts
		// the main menu back up once the level has loaded.
		if (Player)
		{
			Player->CloseMenus();
			UGameplayStatics::OpenLevel(Player, FName(*Player->GetWorld()->GetName()));
		}
		break;
	}
}

void UPauseMenuWidget::Resume()
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		Player->CloseMenus();
		return;
	}
	RemoveFromParent();
}

FReply UPauseMenuWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape)
	{
		Activate(EPauseMenuAction::Resume);
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}
