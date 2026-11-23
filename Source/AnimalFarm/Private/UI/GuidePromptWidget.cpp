#include "UI/GuidePromptWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UI/FarmUIStyle.h"

TSharedRef<SWidget> UGuidePromptWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	Dots.Reset();
	IntroSlide = -14.0f; // Drops in from the top edge.

	// The root only holds the banner at the top, so the banner keeps its own height.
	UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>();
	UBorder* Background = FarmUI::MakePanel(WidgetTree, FMargin(0.0f));
	Root->AddChildToVerticalBox(Background);

	// A green stripe down the left edge marks this as guidance rather than a menu.
	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>();
	USizeBox* StripeSize = WidgetTree->ConstructWidget<USizeBox>();
	StripeSize->SetWidthOverride(8.0f);
	UBorder* Stripe = WidgetTree->ConstructWidget<UBorder>();
	Stripe->SetBrush(FarmUI::Rounded(FarmUI::Colors::Accent, FVector4(FarmUI::PanelRadius, 0.0f, 0.0f, FarmUI::PanelRadius)));
	StripeSize->SetContent(Stripe);
	Columns->AddChildToHorizontalBox(StripeSize)->SetVerticalAlignment(VAlign_Fill);

	UVerticalBox* Body = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBox* Top = WidgetTree->ConstructWidget<UHorizontalBox>();
	HeadingText = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 12.0f, true, FarmUI::Colors::Gold);
	Top->AddChildToHorizontalBox(HeadingText)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	HintRow = FarmUI::MakeKeyHint(WidgetTree, NSLOCTEXT("Guide", "SkipKey", "F1"), NSLOCTEXT("Guide", "SkipHint", "Skip tips"));
	Top->AddChildToHorizontalBox(HintRow)->SetVerticalAlignment(VAlign_Center);
	Body->AddChildToVerticalBox(Top);

	PromptText = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 17.0f, false, FarmUI::Colors::Text);
	PromptText->SetAutoWrapText(true);
	Body->AddChildToVerticalBox(PromptText)->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 10.0f));

	// One dot per step: done steps filled, the current one wider.
	UHorizontalBox* Progress = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (int32 Index = 0; Index < UFirstDayGuideComponent::GetStepCount(); ++Index)
	{
		UBorder* Dot = WidgetTree->ConstructWidget<UBorder>();
		USizeBox* DotSize = WidgetTree->ConstructWidget<USizeBox>();
		DotSize->SetHeightOverride(6.0f);
		DotSize->SetContent(Dot);
		Progress->AddChildToHorizontalBox(DotSize)->SetPadding(FMargin(0.0f, 0.0f, 5.0f, 0.0f));
		Dots.Add(Dot);
	}
	Body->AddChildToVerticalBox(Progress);

	Columns->AddChildToHorizontalBox(Body)->SetPadding(FMargin(16.0f, 12.0f, 18.0f, 14.0f));
	Cast<UHorizontalBoxSlot>(Body->Slot)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Background->SetContent(Columns);
	WidgetTree->RootWidget = Root;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	Refresh();
	return Result;
}

void UGuidePromptWidget::ShowStep(EGuideStep InStep)
{
	Step = InStep;
	Refresh();
}

FText UGuidePromptWidget::GetHeading() const
{
	if (Step == EGuideStep::Finished) return NSLOCTEXT("Guide", "DoneHeading", "First day complete");
	return FText::Format(NSLOCTEXT("Guide", "Heading", "First day · Step {0} of {1}"),
		FText::AsNumber(static_cast<int32>(Step) + 1), FText::AsNumber(UFirstDayGuideComponent::GetStepCount()));
}

FText UGuidePromptWidget::GetPrompt() const
{
	return UFirstDayGuideComponent::GetPromptText(Step);
}

void UGuidePromptWidget::Refresh()
{
	const bool bDone = Step == EGuideStep::Finished;
	if (HeadingText)
	{
		HeadingText->SetText(GetHeading().ToUpper());
		HeadingText->SetColorAndOpacity(FSlateColor(bDone ? FarmUI::Colors::Good : FarmUI::Colors::Gold));
	}
	if (PromptText) PromptText->SetText(GetPrompt());
	if (HintRow) HintRow->SetVisibility(bDone ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	const int32 Current = static_cast<int32>(Step);
	for (int32 Index = 0; Index < Dots.Num(); ++Index)
	{
		const bool bComplete = bDone || Index < Current;
		const bool bActive = !bDone && Index == Current;
		const FLinearColor Fill = bComplete ? FarmUI::Colors::Accent : (bActive ? FarmUI::Colors::Gold : FarmUI::Colors::Inset);
		Dots[Index]->SetBrush(FarmUI::Rounded(Fill, 3.0f));
		if (USizeBox* DotSize = Cast<USizeBox>(Dots[Index]->GetParent())) DotSize->SetWidthOverride(bActive ? 26.0f : 14.0f);
	}
}

void UGuidePromptWidget::DismissAfter(float Seconds)
{
	UWorld* World = GetWorld();
	if (!World || Seconds <= 0.0f)
	{
		RemoveFromParent();
		return;
	}
	World->GetTimerManager().SetTimer(DismissTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { RemoveFromParent(); }), Seconds, false);
}
