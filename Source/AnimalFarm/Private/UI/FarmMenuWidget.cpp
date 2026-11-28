#include "UI/FarmMenuWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FarmMenuSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"
#include "UI/FarmUIStyle.h"

void UFarmMenuEntryButton::Setup(UFarmMenuWidget* InOwner, int32 InCommand, const FText& Label,
	FarmUI::EButtonKind Kind, float FontSize)
{
	OwnerWidget = InOwner;
	Command = InCommand;
	OnClicked.AddUniqueDynamic(this, &UFarmMenuEntryButton::Run);
	FarmUI::StyleButton(this, Kind);
	FarmUI::SetButtonLabel(this, Label, FontSize);
}

void UFarmMenuEntryButton::Run()
{
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	if (OwnerWidget) OwnerWidget->OnEntryClicked(Command);
}

UFarmMenuSubsystem* UFarmMenuWidget::Menus() const
{
	if (InjectedMenus) return InjectedMenus;
	if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		return LocalPlayer->GetSubsystem<UFarmMenuSubsystem>();
	}
	return nullptr;
}

void UFarmMenuWidget::GoBack()
{
	if (UFarmMenuSubsystem* System = Menus())
	{
		System->Back();
		return;
	}
	// No system to fall back on (a bare widget in a test): at least take the screen down.
	RemoveFromParent();
}

FReply UFarmMenuWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape)
	{
		GoBack();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

UVerticalBox* UFarmMenuWidget::BuildMenuFrame(const FText& Title, const FText& Subtitle, float TitleSize)
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = FarmUI::MakePanel(WidgetTree, FMargin(28.0f, 24.0f));
	FrameLayout = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(FrameLayout);
	// The title rides on the ribbon. Large titles (the game's name) get a little more room.
	WidgetTree->RootWidget = FarmUI::AddTitleRibbon(WidgetTree, Background, Title, FMath::Clamp(TitleSize * 0.85f, 20.0f, 28.0f));

	if (!Subtitle.IsEmpty())
	{
		UTextBlock* SubtitleText = FarmUI::MakeText(WidgetTree, Subtitle, 13.0f, false, FarmUI::Colors::Muted);
		SubtitleText->SetJustification(ETextJustify::Center);
		SubtitleText->SetAutoWrapText(true);
		FrameLayout->AddChildToVerticalBox(SubtitleText)->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
	}

	FrameLayout->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))
		->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 12.0f));

	UVerticalBox* Body = WidgetTree->ConstructWidget<UVerticalBox>();
	FrameLayout->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	return Body;
}

void UFarmMenuWidget::AddHintRow(std::initializer_list<TPair<FText, FText>> Hints)
{
	if (!FrameLayout || !WidgetTree) return;
	FrameLayout->AddChildToVerticalBox(FarmUI::MakeHintBar(WidgetTree, Hints))
		->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));
}

UFarmMenuEntryButton* UFarmMenuWidget::AddMenuEntry(UVerticalBox* Body, int32 Command, const FText& Label,
	const FText& Note, bool bPrimary, bool bEnabled)
{
	if (!Body || !WidgetTree) return nullptr;
	UFarmMenuEntryButton* Button = WidgetTree->ConstructWidget<UFarmMenuEntryButton>();
	Button->Setup(this, Command, Label, bPrimary ? FarmUI::EButtonKind::Primary : FarmUI::EButtonKind::Option);
	Button->SetIsEnabled(bEnabled);
	Body->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));

	if (!Note.IsEmpty())
	{
		UTextBlock* NoteText = FarmUI::MakeText(WidgetTree, Note, 11.0f, false, FarmUI::Colors::Muted);
		NoteText->SetJustification(ETextJustify::Center);
		NoteText->SetAutoWrapText(true);
		Body->AddChildToVerticalBox(NoteText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	}
	return Button;
}

TSharedRef<SWidget> UFarmMenuBackdropWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	IntroSlide = 0.0f;
	UBorder* ShadeBorder = WidgetTree->ConstructWidget<UBorder>();
	FLinearColor Fill = FarmUI::Colors::Dark;
	Fill.A = Shade;
	ShadeBorder->SetBrushColor(Fill);
	WidgetTree->RootWidget = ShadeBorder;
	// Visible rather than HitTestInvisible: the shade eats clicks that miss the menu, so the
	// farm behind it cannot be interacted with.
	SetVisibility(ESlateVisibility::Visible);
	return Super::RebuildWidget();
}
