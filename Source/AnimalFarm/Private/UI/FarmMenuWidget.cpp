#include "UI/FarmMenuWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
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

UFarmMenuWidget::UFarmMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Without this a screen opened by a click leaves the keyboard on nothing, and Enter and Esc
	// do nothing.
	SetIsFocusable(true);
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

FReply UFarmMenuWidget::NativeOnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event)
{
	if (UWidget* Entry = GetDesiredFocusWidget())
	{
		// As if navigated to: the outline is only drawn for focus that came from the keyboard.
		return FReply::Handled().SetUserFocus(Entry->TakeWidget(), EFocusCause::Navigation);
	}
	return Super::NativeOnFocusReceived(Geometry, Event);
}

UVerticalBox* UFarmMenuWidget::BuildMenuFrame(const FText& Title, const FText& Subtitle, float TitleSize)
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	UBorder* Background = FarmUI::MakePanel(WidgetTree, FMargin(28.0f, 24.0f));
	FrameLayout = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(FrameLayout);
	// The title rides on the ribbon. Large titles (the game's name) get a little more room.
	WidgetTree->RootWidget = FarmUI::AddTitleRibbon(WidgetTree, Background, Title, FMath::Clamp(TitleSize * 0.6f, 20.0f, 24.0f));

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
	// Only once it is in the tree: the widget is looked up there by name.
	if (bEnabled && !GetDesiredFocusWidget()) SetDesiredFocusWidget(Button);

	if (!Note.IsEmpty())
	{
		UTextBlock* NoteText = FarmUI::MakeText(WidgetTree, Note, 11.0f, false, FarmUI::Colors::Muted);
		NoteText->SetJustification(ETextJustify::Center);
		NoteText->SetAutoWrapText(true);
		Body->AddChildToVerticalBox(NoteText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	}
	return Button;
}

namespace
{
	// The boot fade from black, played once per run of the game, the first time the title
	// screen comes up.
	bool GBootFadePlayed = false;
	constexpr float BootFadeSeconds = 1.4f;
}

UTexture2D* UFarmMenuBackdropWidget::LoadSplashArt()
{
	return LoadObject<UTexture2D>(nullptr, TEXT("/Game/_Main/UI/Branding/T_AnimalFarm_Splash.T_AnimalFarm_Splash"), nullptr, LOAD_NoWarn | LOAD_Quiet);
}

void UFarmMenuBackdropWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!BootCover || BootFade >= 1.0f) return;
	BootFade = FMath::Min(BootFade + InDeltaTime / BootFadeSeconds, 1.0f);
	BootCover->SetRenderOpacity(1.0f - FMath::InterpEaseInOut(0.0f, 1.0f, BootFade, 2.0f));
	if (BootFade >= 1.0f) BootCover->SetVisibility(ESlateVisibility::Collapsed);
}

TSharedRef<SWidget> UFarmMenuBackdropWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	IntroSlide = 0.0f;
	bShowingTitleArt = false;
	BootCover = nullptr;

	// What the loading screen says, on a panel along the bottom.
	auto AddCaption = [this](UOverlay* Layers)
	{
		if (Caption.IsEmpty()) return;
		UBorder* Panel = FarmUI::MakePanel(WidgetTree, FMargin(32.0f, 16.0f));
		Panel->SetContent(FarmUI::MakeText(WidgetTree, Caption, 20.0f, true, FarmUI::Colors::Text));
		UOverlaySlot* PanelSlot = Layers->AddChildToOverlay(Panel);
		PanelSlot->SetHorizontalAlignment(HAlign_Center);
		PanelSlot->SetVerticalAlignment(VAlign_Bottom);
		PanelSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 64.0f));
	};

	// The splash painting has the logo on its left, so the menus stand on the right.
	UTexture2D* Splash = bTitleArt ? LoadSplashArt() : nullptr;
	if (Splash)
	{
		bShowingTitleArt = true;
		UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>();

		// The farm painting, scaled to cover the screen whatever its shape.
		UScaleBox* Cover = WidgetTree->ConstructWidget<UScaleBox>();
		Cover->SetStretch(EStretch::ScaleToFill);
		UImage* Art = WidgetTree->ConstructWidget<UImage>();
		Art->SetBrushFromTexture(Splash, true);
		Cover->SetContent(Art);
		UOverlaySlot* ArtSlot = Layers->AddChildToOverlay(Cover);
		ArtSlot->SetHorizontalAlignment(HAlign_Fill);
		ArtSlot->SetVerticalAlignment(VAlign_Fill);

		// A light shade so the menu panel stands off the painting.
		UBorder* Tint = WidgetTree->ConstructWidget<UBorder>();
		FLinearColor TintColor = FarmUI::Colors::Dark;
		TintColor.A = 0.18f;
		Tint->SetBrushColor(TintColor);
		UOverlaySlot* TintSlot = Layers->AddChildToOverlay(Tint);
		TintSlot->SetHorizontalAlignment(HAlign_Fill);
		TintSlot->SetVerticalAlignment(VAlign_Fill);

		// The first time the game boots, the title fades up out of black.
		if (!GBootFadePlayed && GetWorld())
		{
			GBootFadePlayed = true;
			UBorder* Black = WidgetTree->ConstructWidget<UBorder>();
			Black->SetBrushColor(FLinearColor::Black);
			Black->SetVisibility(ESlateVisibility::HitTestInvisible);
			UOverlaySlot* BlackSlot = Layers->AddChildToOverlay(Black);
			BlackSlot->SetHorizontalAlignment(HAlign_Fill);
			BlackSlot->SetVerticalAlignment(VAlign_Fill);
			BootCover = Black;
			BootFade = 0.0f;
		}

		AddCaption(Layers);
		WidgetTree->RootWidget = Layers;
		SetVisibility(ESlateVisibility::Visible);
		return Super::RebuildWidget();
	}

	UBorder* ShadeBorder = WidgetTree->ConstructWidget<UBorder>();
	FLinearColor Fill = FarmUI::Colors::Dark;
	Fill.A = Shade;
	ShadeBorder->SetBrushColor(Fill);
	UOverlay* ShadeLayers = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* ShadeSlot = ShadeLayers->AddChildToOverlay(ShadeBorder);
	ShadeSlot->SetHorizontalAlignment(HAlign_Fill);
	ShadeSlot->SetVerticalAlignment(VAlign_Fill);
	AddCaption(ShadeLayers);
	WidgetTree->RootWidget = ShadeLayers;
	// Visible rather than HitTestInvisible: the shade eats clicks that miss the menu, so the
	// farm behind it cannot be interacted with.
	SetVisibility(ESlateVisibility::Visible);
	return Super::RebuildWidget();
}
