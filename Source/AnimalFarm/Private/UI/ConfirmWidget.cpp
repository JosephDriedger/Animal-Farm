#include "UI/ConfirmWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FarmMenuSubsystem.h"
#include "UI/FarmUIStyle.h"

void UFarmConfirmWidget::Configure(const FText& InTitle, const FText& InQuestion, const FText& InAcceptLabel,
	bool bInDanger)
{
	Title = InTitle;
	Question = InQuestion;
	AcceptLabel = InAcceptLabel;
	bDanger = bInDanger;
}

TSharedRef<SWidget> UFarmConfirmWidget::RebuildWidget()
{
	UVerticalBox* Body = BuildMenuFrame(
		Title.IsEmpty() ? NSLOCTEXT("Confirm", "Title", "Are You Sure?") : Title,
		FText::GetEmpty(), 24.0f);

	if (Body && WidgetTree && !Question.IsEmpty())
	{
		// The warning carries the weight here rather than a red button, so the accent colours
		// keep meaning the same thing across every screen.
		UTextBlock* QuestionText = FarmUI::MakeText(WidgetTree, Question, 13.0f, false,
			bDanger ? FarmUI::Colors::Danger : FarmUI::Colors::Text);
		QuestionText->SetJustification(ETextJustify::Center);
		QuestionText->SetAutoWrapText(true);
		Body->AddChildToVerticalBox(QuestionText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
	}

	AddMenuEntry(Body, AcceptCommand,
		AcceptLabel.IsEmpty() ? NSLOCTEXT("Confirm", "Accept", "Yes") : AcceptLabel,
		FText::GetEmpty(), true);
	UFarmMenuEntryButton* Cancel = AddMenuEntry(Body, CancelCommand, NSLOCTEXT("Confirm", "Cancel", "Cancel"), FText::GetEmpty(), false);
	// Pressing Enter twice must not throw a farm away.
	if (bDanger && Cancel) SetDesiredFocusWidget(Cancel);

	AddHintRow({ { NSLOCTEXT("Confirm", "EscKey", "Esc"), NSLOCTEXT("Confirm", "EscHint", "Cancel") } });

	return Super::RebuildWidget();
}

void UFarmConfirmWidget::OnEntryClicked(int32 Command)
{
	bAnswered = true;
	bAccepted = Command == AcceptCommand;
	UFarmMenuSubsystem* System = Menus();
	if (!System)
	{
		RemoveFromParent();
		return;
	}
	if (bAccepted)
	{
		System->ConfirmAccepted();
		return;
	}
	System->Back();
}
