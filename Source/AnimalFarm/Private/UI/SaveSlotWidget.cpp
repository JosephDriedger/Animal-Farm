#include "UI/SaveSlotWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FarmSaveGame.h"
#include "InputCoreTypes.h"
#include "UI/FarmUIStyle.h"

void USaveSlotButton::Setup(USaveSlotWidget* InOwner, int32 InSlotIndex, const FText& Label, bool bPrimary)
{
	OwnerWidget = InOwner;
	SlotIndex = InSlotIndex;
	OnClicked.AddUniqueDynamic(this, &USaveSlotButton::Run);
	FarmUI::StyleButton(this, bPrimary ? FarmUI::EButtonKind::Primary : FarmUI::EButtonKind::Option);
	FarmUI::SetButtonLabel(this, Label, 14.0f);
}

void USaveSlotButton::Run()
{
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	if (OwnerWidget) OwnerWidget->PickSlot(SlotIndex);
}

FText USaveSlotWidget::GetSlotText(int32 SlotIndex) const
{
	const FText Label = FText::Format(NSLOCTEXT("SaveSlots", "SlotNumber", "Slot {0}"), FText::AsNumber(SlotIndex + 1));
	if (const UFarmSaveGame* Save = UFarmSaveGame::Peek(SlotIndex))
	{
		return FText::Format(NSLOCTEXT("SaveSlots", "SlotFilled", "{0}  -  {1}"), Label, Save->DescribeSlot());
	}
	return FText::Format(NSLOCTEXT("SaveSlots", "SlotEmpty", "{0}  -  Empty"), Label);
}

TSharedRef<SWidget> USaveSlotWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = FarmUI::MakePanel(WidgetTree, FMargin(28.0f, 24.0f));
	UVerticalBox* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Layout);
	WidgetTree->RootWidget = Background;

	UTextBlock* Title = FarmUI::MakeText(WidgetTree,
		bSaving ? NSLOCTEXT("SaveSlots", "SaveTitle", "Save Game") : NSLOCTEXT("SaveSlots", "LoadTitle", "Load Game"),
		26.0f, true);
	Layout->AddChildToVerticalBox(Title);
	Layout->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree,
		bSaving
			? NSLOCTEXT("SaveSlots", "SaveNote", "Choose a slot. A slot with a farm in it is overwritten.")
			: NSLOCTEXT("SaveSlots", "LoadNote", "Choose a farm to carry on with."),
		12.0f, false, FarmUI::Colors::Muted))->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	Layout->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 10.0f));

	Body = WidgetTree->ConstructWidget<UVerticalBox>();
	Layout->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	for (int32 Index = 0; Index < UFarmSaveGame::NumSlots; ++Index)
	{
		const UFarmSaveGame* Save = UFarmSaveGame::Peek(Index);
		USaveSlotButton* Button = WidgetTree->ConstructWidget<USaveSlotButton>();
		Button->Setup(this, Index, GetSlotText(Index), false);
		// Reading an empty slot would put the player nowhere, so only saving offers it.
		Button->SetIsEnabled(bSaving || Save != nullptr);
		Body->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));

		const FText When = Save ? Save->DescribeSaveTime() : FText::GetEmpty();
		if (!When.IsEmpty())
		{
			Body->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree,
				FText::Format(NSLOCTEXT("SaveSlots", "SavedAt", "Saved {0}"), When), 11.0f, false, FarmUI::Colors::Muted))
				->SetPadding(FMargin(4.0f, 0.0f, 0.0f, 10.0f));
		}
		else
		{
			Body->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree,
				NSLOCTEXT("SaveSlots", "NeverSaved", "Nothing saved here yet"), 11.0f, false, FarmUI::Colors::Muted))
				->SetPadding(FMargin(4.0f, 0.0f, 0.0f, 10.0f));
		}
	}

	Layout->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 10.0f));
	USaveSlotButton* Back = WidgetTree->ConstructWidget<USaveSlotButton>();
	Back->Setup(this, INDEX_NONE, NSLOCTEXT("SaveSlots", "Back", "Back"), true);
	Layout->AddChildToVerticalBox(Back);
	Layout->AddChildToVerticalBox(FarmUI::MakeHintBar(WidgetTree, {
		{ NSLOCTEXT("SaveSlots", "EscKey", "Esc"), NSLOCTEXT("SaveSlots", "EscAction", "Back") } }))
		->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));

	return Super::RebuildWidget();
}

void USaveSlotWidget::PickSlot(int32 SlotIndex)
{
	LastPickedSlot = SlotIndex;
	bPicked = true;
	if (!bLiveMenu) return;
	if (SlotIndex == INDEX_NONE)
	{
		GoBack();
		return;
	}
	APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn());
	if (!Player) return;
	if (bSaving)
	{
		UFarmSaveGame::SaveToSlot(Player, SlotIndex);
		// Saving leaves the player where they were, so go back to the menu they came from.
		GoBack();
		return;
	}
	if (const UFarmSaveGame* Save = UFarmSaveGame::Peek(SlotIndex))
	{
		Save->ApplyTo(Player);
		Player->CloseMenus();
	}
}

void USaveSlotWidget::GoBack()
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn());
	if (!Player)
	{
		RemoveFromParent();
		return;
	}
	switch (Origin)
	{
	case EFarmMenu::MainMenu: Player->ShowMainMenu(); break;
	case EFarmMenu::PauseMenu: Player->ShowPauseMenu(); break;
	default: Player->CloseMenus(); break;
	}
}

FReply USaveSlotWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape)
	{
		PickSlot(INDEX_NONE);
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}
