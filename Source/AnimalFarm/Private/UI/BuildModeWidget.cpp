#include "UI/BuildModeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Character/PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"

void UBuildActionButton::Setup(UBuildModeWidget* InOwner, EBuildAction InAction, const FText& Label, FName InOptionID)
{
	OwnerWidget = InOwner;
	Action = InAction;
	OptionID = InOptionID;
	OnClicked.AddUniqueDynamic(this, &UBuildActionButton::Run);
	UTextBlock* Text = NewObject<UTextBlock>(this);
	Text->SetText(Label);
	SetContent(Text);
}

void UBuildActionButton::Run()
{
	if (OwnerWidget) OwnerWidget->RunAction(Action, OptionID);
}

TSharedRef<SWidget> UBuildModeWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.025f, 0.04f, 0.045f, 0.92f));
	Background->SetPadding(FMargin(16.0f));
	Body = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Body);
	WidgetTree->RootWidget = Background;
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
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
	Block->SetText(Text);
	Block->SetAutoWrapText(true);
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = FontSize;
	Block->SetFont(Font);
	Parent->AddChild(Block);
	return Block;
}

UBuildActionButton* UBuildModeWidget::AddButton(UPanelWidget* Parent, EBuildAction Action, const FText& Label, bool bEnabled, FName OptionID)
{
	UBuildActionButton* Button = WidgetTree->ConstructWidget<UBuildActionButton>();
	Button->Setup(this, Action, Label, OptionID);
	Button->SetIsEnabled(bEnabled);
	Parent->AddChild(Button);
	if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(Button->Slot)) VSlot->SetPadding(FMargin(0.0f, 3.0f));
	if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(Button->Slot)) HSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
	return Button;
}

void UBuildModeWidget::Refresh()
{
	if (!Body || !WidgetTree) return;
	Body->ClearChildren();
	AddText(Body, NSLOCTEXT("Build", "Title", "Build mode"), 20);
	if (!BuildMode) return;

	if (BuildMode->GetState() != EBuildModeState::Placing)
	{
		AddText(Body, NSLOCTEXT("Build", "Choose", "Choose something to build. Buy building blueprints at the shop."));
		for (const FBuildOption& Option : BuildMode->GetAvailableOptions())
		{
			const FText Label = FText::Format(Option.bIsPlot ? NSLOCTEXT("Build", "PlotOption", "{0} (resizable)") : NSLOCTEXT("Build", "BuildingOption", "{0} ({1}×{2})"),
				Option.DisplayName, FText::AsNumber(Option.Size.X), FText::AsNumber(Option.Size.Y));
			AddButton(Body, EBuildAction::Select, Label, true, Option.ID);
		}
		AddButton(Body, EBuildAction::Close, NSLOCTEXT("Build", "Close", "Close (B / Esc)"));
		return;
	}

	const FBuildOption Option = BuildMode->GetSelectedOption();
	const FIntPoint Size = BuildMode->GetSize();
	AddText(Body, FText::Format(NSLOCTEXT("Build", "Placing", "Placing: {0}\nSize: {1} × {2} tiles"),
		Option.DisplayName, FText::AsNumber(Size.X), FText::AsNumber(Size.Y)), 15);
	if (Option.bIsPlot)
	{
		UHorizontalBox* WidthRow = WidgetTree->ConstructWidget<UHorizontalBox>();
		AddButton(WidthRow, EBuildAction::Narrower, NSLOCTEXT("Build", "Narrower", "Width −"), Size.X > BuildMode->MinPlotSize.X);
		AddButton(WidthRow, EBuildAction::Wider, NSLOCTEXT("Build", "Wider", "Width +"), Size.X < BuildMode->MaxPlotSize.X);
		Body->AddChildToVerticalBox(WidthRow)->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		UHorizontalBox* LengthRow = WidgetTree->ConstructWidget<UHorizontalBox>();
		AddButton(LengthRow, EBuildAction::Shorter, NSLOCTEXT("Build", "Shorter", "Length −"), Size.Y > BuildMode->MinPlotSize.Y);
		AddButton(LengthRow, EBuildAction::Longer, NSLOCTEXT("Build", "Longer", "Length +"), Size.Y < BuildMode->MaxPlotSize.Y);
		Body->AddChildToVerticalBox(LengthRow)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 6.0f));
	}
	const bool bValid = BuildMode->IsPlacementValid();
	const FText Reason = BuildMode->GetInvalidReason();
	UTextBlock* Status = AddText(Body, bValid ? NSLOCTEXT("Build", "Valid", "This spot is clear.")
		: (Reason.IsEmpty() ? NSLOCTEXT("Build", "Invalid", "Can't build here.") : Reason));
	Status->SetColorAndOpacity(FSlateColor(bValid ? FLinearColor(0.35f, 0.9f, 0.4f) : FLinearColor(0.95f, 0.35f, 0.3f)));
	UHorizontalBox* Actions = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddButton(Actions, EBuildAction::Confirm, NSLOCTEXT("Build", "Confirm", "Confirm (Enter)"), bValid);
	AddButton(Actions, EBuildAction::Cancel, NSLOCTEXT("Build", "Cancel", "Cancel (Esc)"));
	Body->AddChildToVerticalBox(Actions)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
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
