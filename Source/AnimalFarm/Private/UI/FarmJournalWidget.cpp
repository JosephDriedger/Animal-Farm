#include "UI/FarmJournalWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"
#include "UI/FarmUIStyle.h"

#define LOCTEXT_NAMESPACE "Journal"

namespace FarmJournal
{
	// Medal colours by how far up its ladder a row is: none, bronze, silver, gold, then done.
	FLinearColor MedalColor(int32 Reached, int32 Total)
	{
		if (Reached <= 0) return FarmUI::Colors::Inset;
		if (Reached >= Total) return FarmUI::Colors::Good;
		static const FLinearColor Tiers[] = {
			FLinearColor(0.50f, 0.25f, 0.09f),	// Bronze
			FLinearColor(0.26f, 0.28f, 0.33f),	// Silver
			FLinearColor(0.85f, 0.56f, 0.05f),	// Gold
		};
		return Tiers[FMath::Clamp(Reached - 1, 0, 2)];
	}
}

void UFarmJournalWidget::SetMilestones(UFarmMilestonesComponent* InMilestones)
{
	Milestones = InMilestones;
}

TSharedRef<SWidget> UFarmJournalWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = FarmUI::MakePanel(WidgetTree);
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();

	// The rank: its title, a meter toward the next one, and the count of milestones reached.
	UBorder* RankCard = FarmUI::MakeCard(WidgetTree, FMargin(16.0f, 12.0f), FarmUI::Colors::Inset);
	UVerticalBox* RankBox = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBox* RankTop = WidgetTree->ConstructWidget<UHorizontalBox>();
	UVerticalBox* RankText = WidgetTree->ConstructWidget<UVerticalBox>();
	RankText->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, LOCTEXT("RankHeading", "YOUR RANK"), 11.0f, true, FarmUI::Colors::Muted));
	RankLabel = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 24.0f, true);
	RankText->AddChildToVerticalBox(RankLabel);
	UHorizontalBoxSlot* RankTextSlot = RankTop->AddChildToHorizontalBox(RankText);
	RankTextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	RankTextSlot->SetVerticalAlignment(VAlign_Center);
	CountLabel = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 14.0f, true, FarmUI::Colors::Gold);
	RankTop->AddChildToHorizontalBox(CountLabel)->SetVerticalAlignment(VAlign_Center);
	RankBox->AddChildToVerticalBox(RankTop);
	USizeBox* MeterSize = WidgetTree->ConstructWidget<USizeBox>();
	MeterSize->SetHeightOverride(12.0f);
	RankMeter = WidgetTree->ConstructWidget<UProgressBar>();
	FarmUI::StyleMeter(RankMeter, FarmUI::Colors::Gold);
	MeterSize->SetContent(RankMeter);
	RankBox->AddChildToVerticalBox(MeterSize)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 4.0f));
	RankDetail = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 12.0f, false, FarmUI::Colors::Muted);
	RankBox->AddChildToVerticalBox(RankDetail);
	RankCard->SetContent(RankBox);
	Content->AddChildToVerticalBox(RankCard)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	FarmUI::StyleScrollBox(Scroll);
	Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	Scroll->AddChild(Rows);
	Content->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	Content->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 10.0f));
	UHorizontalBox* Footer = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Tip = FarmUI::MakeText(WidgetTree, LOCTEXT("Tip", "Every milestone pays a reward. Reach enough of them to earn the next rank."),
		12.0f, false, FarmUI::Colors::Muted);
	Tip->SetAutoWrapText(true);
	UHorizontalBoxSlot* TipSlot = Footer->AddChildToHorizontalBox(Tip);
	TipSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TipSlot->SetVerticalAlignment(VAlign_Center);
	TipSlot->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));
	Footer->AddChildToHorizontalBox(FarmUI::MakeHintBar(WidgetTree, {
		{ LOCTEXT("JKey", "J / Esc"), LOCTEXT("JAction", "Close") } }))->SetVerticalAlignment(VAlign_Center);
	Content->AddChildToVerticalBox(Footer);

	Background->SetContent(Content);
	WidgetTree->RootWidget = FarmUI::AddTitleRibbon(WidgetTree, Background, LOCTEXT("Title", "Farm Journal"));
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	Refresh();
	return Result;
}

void UFarmJournalWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	if (Milestones) Milestones->OnMilestonesChanged.AddUniqueDynamic(this, &UFarmJournalWidget::Refresh);
}

void UFarmJournalWidget::NativeDestruct()
{
	if (Milestones) Milestones->OnMilestonesChanged.RemoveDynamic(this, &UFarmJournalWidget::Refresh);
	Super::NativeDestruct();
}

void UFarmJournalWidget::Refresh()
{
	if (!Rows || !WidgetTree || !Milestones) return;
	const int32 Rank = Milestones->GetRank();
	const int32 ReachedCount = Milestones->GetReachedCount();
	const TArray<FFarmRank>& Ranks = Milestones->Ranks;
	if (RankLabel && Ranks.IsValidIndex(Rank)) RankLabel->SetText(Ranks[Rank].Title);
	if (CountLabel)
	{
		CountLabel->SetText(FText::Format(LOCTEXT("Count", "{0} of {1} milestones"),
			FText::AsNumber(ReachedCount), FText::AsNumber(Milestones->Milestones.Num())));
	}
	const bool bTop = !Ranks.IsValidIndex(Rank + 1);
	if (RankMeter)
	{
		// Toward the next rank's whole count, so it never sits empty just after a rank-up.
		const int32 To = bTop ? ReachedCount : Ranks[Rank + 1].MilestonesNeeded;
		RankMeter->SetPercent(bTop ? 1.0f : static_cast<float>(ReachedCount) / FMath::Max(To, 1));
	}
	if (RankDetail)
	{
		const int32 Needed = Milestones->GetMilestonesToNextRank();
		RankDetail->SetText(bTop ? LOCTEXT("TopRank", "The highest rank there is. The whole valley knows your farm.")
			: FText::Format(LOCTEXT("NextRank", "{0} more {0}|plural(one=milestone,other=milestones) to become {1}"),
				FText::AsNumber(Needed), Ranks[Rank + 1].Title));
	}

	Rows->ClearChildren();
	for (const EFarmStat Stat : UFarmMilestonesComponent::AllStats()) AddRow(Stat);
}

void UFarmJournalWidget::AddRow(EFarmStat Stat)
{
	const TArray<int32> Ladder = Milestones->GetLadder(Stat);
	if (Ladder.IsEmpty()) return;
	int32 ReachedOnLadder = 0;
	for (const int32 Index : Ladder) ReachedOnLadder += Milestones->IsReached(Index) ? 1 : 0;
	const int32 Next = Milestones->GetNextMilestone(Stat);
	const bool bDone = Next == INDEX_NONE;
	const FFarmMilestone& Goal = Milestones->Milestones[bDone ? Ladder.Last() : Next];
	const int64 Have = Milestones->GetStat(Stat);

	UBorder* RowBorder = FarmUI::MakeCard(WidgetTree, FMargin(10.0f, 6.0f, 14.0f, 6.0f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	// The medal: how many of this row's milestones are reached, coloured by how far up it is.
	USizeBox* MedalSize = WidgetTree->ConstructWidget<USizeBox>();
	MedalSize->SetWidthOverride(42.0f);
	MedalSize->SetHeightOverride(42.0f);
	UBorder* Medal = WidgetTree->ConstructWidget<UBorder>();
	Medal->SetBrush(FarmUI::Rounded(FarmJournal::MedalColor(ReachedOnLadder, Ladder.Num()), 21.0f, FarmUI::Colors::PanelOutline, 2.0f));
	Medal->SetHorizontalAlignment(HAlign_Center);
	Medal->SetVerticalAlignment(VAlign_Center);
	Medal->SetContent(FarmUI::MakeText(WidgetTree, FText::Format(LOCTEXT("Medal", "{0}/{1}"),
		FText::AsNumber(ReachedOnLadder), FText::AsNumber(Ladder.Num())), 13.0f, true,
		ReachedOnLadder > 0 ? FarmUI::Colors::OnDark : FarmUI::Colors::Muted));
	MedalSize->SetContent(Medal);
	UHorizontalBoxSlot* MedalSlot = Row->AddChildToHorizontalBox(MedalSize);
	MedalSlot->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
	MedalSlot->SetVerticalAlignment(VAlign_Center);

	UVerticalBox* Info = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBox* Heading = WidgetTree->ConstructWidget<UHorizontalBox>();
	Heading->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, UFarmMilestonesComponent::StatName(Stat), 15.0f, true));
	Heading->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, bDone ? LOCTEXT("AllDone", "   ·   All reached")
		: FText::Format(LOCTEXT("NextTitle", "   ·   Next: {0}"), Goal.Title), 13.0f, true, bDone ? FarmUI::Colors::Good : FarmUI::Colors::Muted))
		->SetVerticalAlignment(VAlign_Center);
	Info->AddChildToVerticalBox(Heading);

	// The goal, then a meter toward it, on one line.
	UHorizontalBox* MeterRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	USizeBox* GoalSize = WidgetTree->ConstructWidget<USizeBox>();
	GoalSize->SetWidthOverride(230.0f);
	GoalSize->SetContent(FarmUI::MakeText(WidgetTree, bDone
		? FText::Format(LOCTEXT("Last", "Last one: {0}"), Goal.Title)
		: UFarmMilestonesComponent::DescribeGoal(Stat, Goal.Target), 12.0f, false, FarmUI::Colors::Muted));
	MeterRow->AddChildToHorizontalBox(GoalSize)->SetVerticalAlignment(VAlign_Center);
	USizeBox* MeterSize = WidgetTree->ConstructWidget<USizeBox>();
	MeterSize->SetHeightOverride(10.0f);
	UProgressBar* Meter = WidgetTree->ConstructWidget<UProgressBar>();
	FarmUI::StyleMeter(Meter, bDone ? FarmUI::Colors::Good : FarmUI::Colors::Accent);
	Meter->SetPercent(bDone ? 1.0f : FMath::Clamp(static_cast<float>(Have) / FMath::Max<int64>(Goal.Target, 1), 0.0f, 1.0f));
	MeterSize->SetContent(Meter);
	UHorizontalBoxSlot* MeterSlot = MeterRow->AddChildToHorizontalBox(MeterSize);
	MeterSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MeterSlot->SetVerticalAlignment(VAlign_Center);
	const bool bMoney = Stat == EFarmStat::MoneyEarned;
	const FText HaveText = bDone ? FText::AsNumber(Have)
		: FText::Format(bMoney ? LOCTEXT("ProgressMoney", "${0} / ${1}") : LOCTEXT("Progress", "{0} / {1}"),
			FText::AsNumber(FMath::Min(Have, Goal.Target)), FText::AsNumber(Goal.Target));
	MeterRow->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, HaveText, 12.0f, true))
		->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 0.0f));
	Info->AddChildToVerticalBox(MeterRow)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	UHorizontalBoxSlot* InfoSlot = Row->AddChildToHorizontalBox(Info);
	InfoSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	InfoSlot->SetVerticalAlignment(VAlign_Center);

	// What the next one pays.
	USizeBox* RewardSize = WidgetTree->ConstructWidget<USizeBox>();
	RewardSize->SetWidthOverride(90.0f);
	UTextBlock* Reward = FarmUI::MakeText(WidgetTree, bDone ? FText::GetEmpty()
		: FText::Format(LOCTEXT("Reward", "+${0}"), FText::AsNumber(Goal.Reward)), 16.0f, true, FarmUI::Colors::Gold);
	Reward->SetJustification(ETextJustify::Right);
	RewardSize->SetContent(Reward);
	Row->AddChildToHorizontalBox(RewardSize)->SetVerticalAlignment(VAlign_Center);

	RowBorder->SetContent(Row);
	Rows->AddChildToVerticalBox(RowBorder)->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 5.0f));
}

int32 UFarmJournalWidget::GetRowCount() const
{
	return Rows ? Rows->GetChildrenCount() : 0;
}

FText UFarmJournalWidget::GetRankText() const
{
	return RankLabel ? RankLabel->GetText() : FText::GetEmpty();
}

FReply UFarmJournalWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::J || Event.GetKey() == EKeys::I)
	{
		if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn())) Player->ToggleInventory();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

#undef LOCTEXT_NAMESPACE
