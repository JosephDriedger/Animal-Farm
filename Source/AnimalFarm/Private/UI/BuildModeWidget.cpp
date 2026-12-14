#include "UI/BuildModeWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"
#include "UI/FarmUIStyle.h"

void UBuildActionButton::Setup(UBuildModeWidget* InOwner, EBuildAction InAction, const FText& Label, FName InOptionID, const FText& Detail)
{
	OwnerWidget = InOwner;
	Action = InAction;
	OptionID = InOptionID;
	OnClicked.AddUniqueDynamic(this, &UBuildActionButton::Run);
	switch (Action)
	{
	case EBuildAction::Select: FarmUI::StyleButton(this, FarmUI::EButtonKind::Option); break;
	case EBuildAction::Confirm: FarmUI::StyleButton(this, FarmUI::EButtonKind::Primary); break;
	case EBuildAction::Wider:
	case EBuildAction::Narrower:
	case EBuildAction::Longer:
	case EBuildAction::Shorter: FarmUI::StyleButton(this, FarmUI::EButtonKind::Icon); break;
	default: FarmUI::StyleButton(this, FarmUI::EButtonKind::Secondary); break;
	}
	if (Detail.IsEmpty())
	{
		FarmUI::SetButtonLabel(this, Label, Action == EBuildAction::Select ? 15.0f : 14.0f);
		return;
	}
	// List entries: name on the left, size on the right.
	UHorizontalBox* Row = NewObject<UHorizontalBox>(this);
	UTextBlock* Name = NewObject<UTextBlock>(this);
	Name->SetText(Label);
	FarmUI::SetFont(Name, 15.0f, true);
	// A long name ends in "..." instead of running under the size.
	Name->SetClipping(EWidgetClipping::ClipToBounds);
	Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	Row->AddChildToHorizontalBox(Name)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UTextBlock* Extra = NewObject<UTextBlock>(this);
	Extra->SetText(Detail);
	FarmUI::SetFont(Extra, 12.0f, false, FarmUI::Colors::Muted);
	UHorizontalBoxSlot* ExtraSlot = Row->AddChildToHorizontalBox(Extra);
	ExtraSlot->SetVerticalAlignment(VAlign_Center);
	ExtraSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
	SetContent(Row);
	if (UButtonSlot* RowSlot = Cast<UButtonSlot>(GetContentSlot())) RowSlot->SetHorizontalAlignment(HAlign_Fill);
}

void UBuildActionButton::Run()
{
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	if (OwnerWidget) OwnerWidget->RunAction(Action, OptionID);
}

TSharedRef<SWidget> UBuildModeWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = FarmUI::MakePanel(WidgetTree, FMargin(20.0f, 18.0f));
	Body = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Body);
	WidgetTree->RootWidget = FarmUI::AddTitleRibbon(WidgetTree, Background, NSLOCTEXT("Build", "Title", "Build"), 20.0f);
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	Refresh();
	return Result;
}

void UBuildModeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	if (BuildMode)
	{
		BuildMode->OnStateChanged.AddUniqueDynamic(this, &UBuildModeWidget::OnStateChanged);
		BuildMode->OnPreviewChanged.AddUniqueDynamic(this, &UBuildModeWidget::OnPreviewChanged);
	}
	Refresh();
}

void UBuildModeWidget::NativeDestruct()
{
	if (BuildMode)
	{
		BuildMode->OnStateChanged.RemoveDynamic(this, &UBuildModeWidget::OnStateChanged);
		BuildMode->OnPreviewChanged.RemoveDynamic(this, &UBuildModeWidget::OnPreviewChanged);
	}
	Super::NativeDestruct();
}

void UBuildModeWidget::OnStateChanged(EBuildModeState NewState)
{
	Refresh();
}

void UBuildModeWidget::OnPreviewChanged(const FBuildOption& Option, FIntPoint Size)
{
	Refresh();
}

UTextBlock* UBuildModeWidget::AddText(UPanelWidget* Parent, const FText& Text, int32 FontSize)
{
	UTextBlock* Block = FarmUI::MakeText(WidgetTree, Text, FontSize);
	Block->SetAutoWrapText(true);
	Parent->AddChild(Block);
	return Block;
}

UBuildActionButton* UBuildModeWidget::AddButton(UPanelWidget* Parent, EBuildAction Action, const FText& Label, bool bEnabled, FName OptionID, const FText& Detail)
{
	UBuildActionButton* Button = WidgetTree->ConstructWidget<UBuildActionButton>();
	Button->Setup(this, Action, Label, OptionID, Detail);
	Button->SetIsEnabled(bEnabled);
	Parent->AddChild(Button);
	if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(Button->Slot)) VSlot->SetPadding(FMargin(0.0f, 3.0f));
	if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(Button->Slot)) HSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	return Button;
}

void UBuildModeWidget::AddSizeStepper(const FText& Label, int32 Value, EBuildAction Less, EBuildAction More, bool bCanLess, bool bCanMore)
{
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* NameSlot = Line->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, Label, 14.0f));
	NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	NameSlot->SetVerticalAlignment(VAlign_Center);
	auto AddStep = [&](EBuildAction Action, const FText& Glyph, bool bEnabled)
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(32.0f);
		Size->SetHeightOverride(30.0f);
		UBuildActionButton* Button = WidgetTree->ConstructWidget<UBuildActionButton>();
		Button->Setup(this, Action, Glyph);
		Button->SetIsEnabled(bEnabled);
		Size->SetContent(Button);
		Line->AddChildToHorizontalBox(Size)->SetVerticalAlignment(VAlign_Center);
	};
	AddStep(Less, NSLOCTEXT("Build", "Less", "−"), bCanLess);
	USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>();
	ValueBox->SetWidthOverride(44.0f);
	UTextBlock* ValueText = FarmUI::MakeText(WidgetTree, FText::AsNumber(Value), 16.0f, true);
	ValueText->SetJustification(ETextJustify::Center);
	ValueBox->SetContent(ValueText);
	Line->AddChildToHorizontalBox(ValueBox)->SetVerticalAlignment(VAlign_Center);
	AddStep(More, NSLOCTEXT("Build", "More", "+"), bCanMore);
	Body->AddChildToVerticalBox(Line)->SetPadding(FMargin(0.0f, 4.0f));
}

void UBuildModeWidget::Refresh()
{
	if (!Body || !WidgetTree) return;
	Body->ClearChildren();
	const bool bPlacing = BuildMode && BuildMode->GetState() == EBuildModeState::Placing;
	UTextBlock* Subtitle = FarmUI::MakeText(WidgetTree, bPlacing
		? NSLOCTEXT("Build", "PlaceHint", "Walk the preview into place, then confirm.")
		: NSLOCTEXT("Build", "Choose", "Choose something to build. Buy building blueprints at the shop."), 13.0f, false, FarmUI::Colors::Muted);
	Subtitle->SetAutoWrapText(true);
	Body->AddChildToVerticalBox(Subtitle);
	Body->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 8.0f));
	if (!BuildMode) return;

	if (!bPlacing)
	{
		// The list scrolls once roads, decorations and blueprints outgrow the panel.
		UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
		FarmUI::StyleScrollBox(Scroll);
		UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>();
		Scroll->AddChild(List);
		Body->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		List->AddChildToVerticalBox(FarmUI::MakeSectionLabel(WidgetTree, NSLOCTEXT("Build", "Options", "Available")))->SetPadding(FMargin(2.0f, 0.0f, 0.0f, 4.0f));
		bool bToolsLabelled = false;
		bool bDecorLabelled = false;
		for (const FBuildOption& Option : BuildMode->GetAvailableOptions())
		{
			if (Option.Tool != EBuildTool::Build)
			{
				if (!bToolsLabelled)
				{
					List->AddChildToVerticalBox(FarmUI::MakeSectionLabel(WidgetTree, NSLOCTEXT("Build", "Tools", "Change What's Built")))->SetPadding(FMargin(2.0f, 10.0f, 0.0f, 4.0f));
					bToolsLabelled = true;
				}
				AddButton(List, EBuildAction::Select, Option.DisplayName, true, Option.ID);
				continue;
			}
			if (Option.bDecoration && !bDecorLabelled)
			{
				List->AddChildToVerticalBox(FarmUI::MakeSectionLabel(WidgetTree, NSLOCTEXT("Build", "Decor", "Roads & Decorations")))->SetPadding(FMargin(2.0f, 10.0f, 0.0f, 4.0f));
				bDecorLabelled = true;
			}
			// Buildings show their size and price; a plot's price depends on the size picked next.
			const FBuildCost Cost = BuildMode->GetCost(Option, Option.Size);
			const FText Detail = Option.bIsPlot ? NSLOCTEXT("Build", "PlotOption", "Resizable")
				: Cost.IsFree() ? FText::Format(NSLOCTEXT("Build", "BuildingOption", "{0} × {1}"), FText::AsNumber(Option.Size.X), FText::AsNumber(Option.Size.Y))
				: FText::Format(NSLOCTEXT("Build", "BuildingOptionCost", "{0} × {1} · {2}"), FText::AsNumber(Option.Size.X), FText::AsNumber(Option.Size.Y), UBuildModeComponent::DescribeCost(Cost));
			AddButton(List, EBuildAction::Select, Option.DisplayName, true, Option.ID, Detail);
		}
		Body->AddChildToVerticalBox(WidgetTree->ConstructWidget<USizeBox>())->SetPadding(FMargin(0.0f, 4.0f));
		AddButton(Body, EBuildAction::Close, NSLOCTEXT("Build", "Close", "Close Build Mode"));
		Body->AddChildToVerticalBox(FarmUI::MakeHintBar(WidgetTree, {
			{ NSLOCTEXT("Build", "CloseKey", "B / Esc"), NSLOCTEXT("Build", "CloseAction", "Close") } }))->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
		return;
	}

	const FBuildOption Option = BuildMode->GetSelectedOption();
	const FIntPoint Size = BuildMode->GetSize();
	const bool bCarrying = BuildMode->IsCarrying();
	const bool bPicking = Option.Tool != EBuildTool::Build && !bCarrying;
	UBorder* Card = FarmUI::MakeCard(WidgetTree, FMargin(14.0f, 10.0f));
	UVerticalBox* CardBody = WidgetTree->ConstructWidget<UVerticalBox>();
	const FText Heading = bCarrying ? NSLOCTEXT("Build", "Moving", "Moving")
		: Option.Tool == EBuildTool::Remove ? NSLOCTEXT("Build", "Removing", "Removing")
		: Option.Tool == EBuildTool::Move ? NSLOCTEXT("Build", "PickingUp", "Picking Up")
		: NSLOCTEXT("Build", "Placing", "Placing");
	CardBody->AddChildToVerticalBox(FarmUI::MakeSectionLabel(WidgetTree, Heading));
	if (bPicking)
	{
		UTextBlock* ToolHint = FarmUI::MakeText(WidgetTree, Option.Tool == EBuildTool::Remove
			? NSLOCTEXT("Build", "RemoveHint", "Face a plot or building and confirm to take it down. Empty it first.")
			: NSLOCTEXT("Build", "MoveHint", "Face a plot or building and confirm to pick it up."), 13.0f, false, FarmUI::Colors::Muted);
		ToolHint->SetAutoWrapText(true);
		CardBody->AddChildToVerticalBox(ToolHint)->SetPadding(FMargin(0.0f, 2.0f));
	}
	else
	{
		CardBody->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, Option.DisplayName, 18.0f, true))->SetPadding(FMargin(0.0f, 2.0f));
		CardBody->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, FText::Format(NSLOCTEXT("Build", "Size", "{0} × {1} tiles"),
			FText::AsNumber(Size.X), FText::AsNumber(Size.Y)), 13.0f, false, FarmUI::Colors::Muted));
		if (!bCarrying)
		{
			// Moving is free; placing shows what it takes out of the inventory.
			CardBody->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, FText::Format(NSLOCTEXT("Build", "Costs", "Costs: {0}"),
				UBuildModeComponent::DescribeCost(BuildMode->GetCost(Option, Size))), 13.0f, true, FarmUI::Colors::Gold))->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
		}
	}
	Card->SetContent(CardBody);
	Body->AddChildToVerticalBox(Card);

	if (Option.bIsPlot && !bCarrying)
	{
		Body->AddChildToVerticalBox(FarmUI::MakeSectionLabel(WidgetTree, NSLOCTEXT("Build", "PlotSize", "Plot Size")))->SetPadding(FMargin(2.0f, 12.0f, 0.0f, 2.0f));
		AddSizeStepper(NSLOCTEXT("Build", "Width", "Width"), Size.X, EBuildAction::Narrower, EBuildAction::Wider,
			Size.X > BuildMode->MinPlotSize.X, Size.X < BuildMode->MaxPlotSize.X);
		AddSizeStepper(NSLOCTEXT("Build", "Length", "Length"), Size.Y, EBuildAction::Shorter, EBuildAction::Longer,
			Size.Y > BuildMode->MinPlotSize.Y, Size.Y < BuildMode->MaxPlotSize.Y);
	}

	// Placement status as a coloured chip.
	const bool bValid = BuildMode->IsPlacementValid();
	const FText Reason = BuildMode->GetInvalidReason();
	const FLinearColor StatusColor = bValid ? FarmUI::Colors::Good : FarmUI::Colors::Danger;
	UBorder* Chip = WidgetTree->ConstructWidget<UBorder>();
	Chip->SetBrush(FarmUI::Rounded(StatusColor * FLinearColor(1.0f, 1.0f, 1.0f, 0.16f), FarmUI::CardRadius, StatusColor * FLinearColor(1.0f, 1.0f, 1.0f, 0.6f), 1.0f));
	Chip->SetPadding(FMargin(12.0f, 8.0f));
	const FText ValidText = Option.Tool == EBuildTool::Remove ? NSLOCTEXT("Build", "ValidRemove", "Ready to take down.")
		: bPicking ? NSLOCTEXT("Build", "ValidPick", "Ready to pick up.")
		: NSLOCTEXT("Build", "Valid", "This spot is clear.");
	UTextBlock* Status = FarmUI::MakeText(WidgetTree, bValid ? ValidText
		: (Reason.IsEmpty() ? NSLOCTEXT("Build", "Invalid", "Can't build here.") : Reason), 13.0f, true, StatusColor);
	Status->SetAutoWrapText(true);
	Chip->SetContent(Status);
	Body->AddChildToVerticalBox(Chip)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));

	Body->AddChildToVerticalBox(WidgetTree->ConstructWidget<USizeBox>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>();
	const FText ConfirmLabel = Option.Tool == EBuildTool::Remove ? NSLOCTEXT("Build", "ConfirmRemove", "Remove")
		: bPicking ? NSLOCTEXT("Build", "ConfirmPick", "Pick Up")
		: bCarrying ? NSLOCTEXT("Build", "ConfirmDrop", "Set Down")
		: NSLOCTEXT("Build", "Confirm", "Confirm");
	UBuildActionButton* Confirm = AddButton(Actions, EBuildAction::Confirm, ConfirmLabel, bValid);
	Cast<UHorizontalBoxSlot>(Confirm->Slot)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UBuildActionButton* Cancel = AddButton(Actions, EBuildAction::Cancel, NSLOCTEXT("Build", "Cancel", "Cancel"));
	Cast<UHorizontalBoxSlot>(Cancel->Slot)->SetPadding(FMargin(0.0f));
	Body->AddChildToVerticalBox(Actions)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));
	Body->AddChildToVerticalBox(FarmUI::MakeHintBar(WidgetTree, {
		{ NSLOCTEXT("Build", "EnterKey", "Enter"), NSLOCTEXT("Build", "EnterAction", "Confirm") },
		{ NSLOCTEXT("Build", "EscKey", "Esc"), NSLOCTEXT("Build", "EscAction", "Cancel") } }))->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
}

void UBuildModeWidget::RunAction(EBuildAction Action, FName OptionID)
{
	if (!BuildMode) return;
	const FIntPoint Size = BuildMode->GetSize();
	switch (Action)
	{
	case EBuildAction::Select: BuildMode->SelectOption(OptionID); break;
	case EBuildAction::Wider: BuildMode->SetPlotSize(Size + FIntPoint(1, 0)); break;
	case EBuildAction::Narrower: BuildMode->SetPlotSize(Size - FIntPoint(1, 0)); break;
	case EBuildAction::Longer: BuildMode->SetPlotSize(Size + FIntPoint(0, 1)); break;
	case EBuildAction::Shorter: BuildMode->SetPlotSize(Size - FIntPoint(0, 1)); break;
	case EBuildAction::Confirm: BuildMode->Confirm(); break;
	case EBuildAction::Cancel: BuildMode->Cancel(); break;
	case EBuildAction::Close:
		if (APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn())) Player->ToggleBuildMode();
		else BuildMode->Exit();
		break;
	}
	Refresh();
}

FReply UBuildModeWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!BuildMode) return Super::NativeOnKeyDown(Geometry, Event);
	const FKey Key = Event.GetKey();
	const bool bPlacing = BuildMode->GetState() == EBuildModeState::Placing;
	if (Key == EKeys::Enter && bPlacing)
	{
		RunAction(EBuildAction::Confirm, NAME_None);
		return FReply::Handled();
	}
	if (Key == EKeys::Escape && bPlacing)
	{
		RunAction(EBuildAction::Cancel, NAME_None);
		return FReply::Handled();
	}
	if (Key == EKeys::Escape || Key == EKeys::B)
	{
		RunAction(EBuildAction::Close, NAME_None);
		return FReply::Handled();
	}
	// Leave everything else (movement, look) to gameplay input.
	return Super::NativeOnKeyDown(Geometry, Event);
}
