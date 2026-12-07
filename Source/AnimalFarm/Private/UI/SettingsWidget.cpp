#include "UI/SettingsWidget.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FarmGameUserSettings.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/FarmUIStyle.h"

namespace SettingsMenu
{
	const float FrameRates[] = { 30.0f, 60.0f, 120.0f, 144.0f, 0.0f };
	const EWindowMode::Type WindowModes[] = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };
	constexpr int32 QualityLevels = 5;

	bool IsVolume(ESettingRow Row, EFarmSoundChannel& OutChannel)
	{
		switch (Row)
		{
		case ESettingRow::MasterVolume: OutChannel = EFarmSoundChannel::Master; return true;
		case ESettingRow::EffectsVolume: OutChannel = EFarmSoundChannel::Effects; return true;
		case ESettingRow::InterfaceVolume: OutChannel = EFarmSoundChannel::Interface; return true;
		case ESettingRow::AmbientVolume: OutChannel = EFarmSoundChannel::Ambient; return true;
		default: return false;
		}
	}

	template <typename T, int32 N>
	int32 Step(const T (&Options)[N], const T& Current, int32 Delta)
	{
		int32 Index = 0;
		for (int32 I = 0; I < N; ++I)
		{
			if (Options[I] == Current) Index = I;
		}
		return (Index + Delta + N) % N;
	}
}

void USettingsButton::Setup(USettingsWidget* InOwner, ESettingRow InRow, int32 InDelta, const FText& Label)
{
	OwnerWidget = InOwner;
	Row = InRow;
	Delta = InDelta;
	OnClicked.AddUniqueDynamic(this, &USettingsButton::Run);
	const bool bArrow = Delta != 0;
	FarmUI::StyleButton(this, bArrow ? FarmUI::EButtonKind::Icon : (Row == ESettingRow::Close ? FarmUI::EButtonKind::Primary : FarmUI::EButtonKind::Secondary));
	FarmUI::SetButtonLabel(this, Label, bArrow ? 18.0f : 14.0f);
}

void USettingsButton::Run()
{
	UFarmAudioSubsystem::Play(this, EFarmSound::UIClick);
	if (OwnerWidget) OwnerWidget->ChangeSetting(Row, Delta);
}

UFarmGameUserSettings* USettingsWidget::ResolveSettings()
{
	if (!Settings) Settings = UFarmGameUserSettings::GetFarmSettings();
	return Settings;
}

TSharedRef<SWidget> USettingsWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	ValueLabels.Reset();
	Meters.Reset();
	UBorder* Background = FarmUI::MakePanel(WidgetTree);
	UVerticalBox* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Layout);
	WidgetTree->RootWidget = FarmUI::AddTitleRibbon(WidgetTree, Background, NSLOCTEXT("Settings", "Title", "Settings"));

	// Header: a short note and a close button; the title is on the ribbon.
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	UVerticalBox* TitleBlock = WidgetTree->ConstructWidget<UVerticalBox>();
	TitleBlock->AddChildToVerticalBox(FarmUI::MakeText(WidgetTree, NSLOCTEXT("Settings", "Subtitle", "Changes apply right away and are saved when you close."), 13.0f, false, FarmUI::Colors::Muted));
	UHorizontalBoxSlot* TitleSlot = Header->AddChildToHorizontalBox(TitleBlock);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	USizeBox* CloseSize = WidgetTree->ConstructWidget<USizeBox>();
	CloseSize->SetWidthOverride(32.0f);
	CloseSize->SetHeightOverride(32.0f);
	USettingsButton* CloseX = WidgetTree->ConstructWidget<USettingsButton>();
	CloseX->Setup(this, ESettingRow::Close, 0, NSLOCTEXT("Settings", "CloseX", "×"));
	FarmUI::StyleButton(CloseX, FarmUI::EButtonKind::Icon);
	CloseSize->SetContent(CloseX);
	Header->AddChildToHorizontalBox(CloseSize)->SetVerticalAlignment(VAlign_Top);
	Layout->AddChildToVerticalBox(Header);
	Layout->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 4.0f));

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	FarmUI::StyleScrollBox(Scroll);
	Body = WidgetTree->ConstructWidget<UVerticalBox>();
	Scroll->AddChild(Body);
	Layout->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	if (!ResolveSettings())
	{
		UTextBlock* Notice = FarmUI::MakeText(WidgetTree, NSLOCTEXT("Settings", "Unavailable", "Settings are unavailable: GameUserSettingsClassName is not set to FarmGameUserSettings."), 13.0f, false, FarmUI::Colors::Danger);
		Notice->SetAutoWrapText(true);
		Body->AddChildToVerticalBox(Notice)->SetPadding(FMargin(0.0f, 12.0f));
	}
	else
	{
		UPanelWidget* Audio = AddSection(NSLOCTEXT("Settings", "Audio", "Audio"));
		AddStepper(Audio, ESettingRow::MasterVolume, NSLOCTEXT("Settings", "Master", "Master volume"));
		AddStepper(Audio, ESettingRow::EffectsVolume, NSLOCTEXT("Settings", "Effects", "Effects"));
		AddStepper(Audio, ESettingRow::InterfaceVolume, NSLOCTEXT("Settings", "Interface", "Interface"));
		AddStepper(Audio, ESettingRow::AmbientVolume, NSLOCTEXT("Settings", "Ambient", "Ambient farm sounds"));

		UPanelWidget* Graphics = AddSection(NSLOCTEXT("Settings", "Graphics", "Graphics"));
		AddStepper(Graphics, ESettingRow::Quality, NSLOCTEXT("Settings", "Quality", "Quality"));
		AddStepper(Graphics, ESettingRow::WindowMode, NSLOCTEXT("Settings", "WindowMode", "Window mode"));
		AddStepper(Graphics, ESettingRow::Resolution, NSLOCTEXT("Settings", "Resolution", "Resolution"));
		AddStepper(Graphics, ESettingRow::FrameRateLimit, NSLOCTEXT("Settings", "FrameRate", "Frame rate limit"));
		AddStepper(Graphics, ESettingRow::VSync, NSLOCTEXT("Settings", "VSync", "VSync"));
	}
	AddControls();

	// Footer: key hints on the left, actions on the right.
	Layout->AddChildToVerticalBox(FarmUI::MakeDivider(WidgetTree))->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 12.0f));
	UHorizontalBox* Footer = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* HintSlot = Footer->AddChildToHorizontalBox(FarmUI::MakeHintBar(WidgetTree, {
		{ NSLOCTEXT("Settings", "EscKey", "Esc"), NSLOCTEXT("Settings", "EscAction", "Close") } }));
	HintSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	HintSlot->SetVerticalAlignment(VAlign_Center);
	for (const ESettingRow Row : { ESettingRow::ResetDefaults, ESettingRow::Close })
	{
		USettingsButton* Button = WidgetTree->ConstructWidget<USettingsButton>();
		Button->Setup(this, Row, 0, Row == ESettingRow::Close ? NSLOCTEXT("Settings", "Done", "Done") : NSLOCTEXT("Settings", "Reset", "Reset to defaults"));
		Footer->AddChildToHorizontalBox(Button)->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
	}
	Layout->AddChildToVerticalBox(Footer);

	TSharedRef<SWidget> Result = Super::RebuildWidget();
	Refresh();
	return Result;
}

UPanelWidget* USettingsWidget::AddSection(const FText& Title)
{
	Body->AddChildToVerticalBox(FarmUI::MakeSectionLabel(WidgetTree, Title))->SetPadding(FMargin(2.0f, 14.0f, 0.0f, 6.0f));
	UBorder* Card = FarmUI::MakeCard(WidgetTree, FMargin(14.0f, 6.0f));
	UVerticalBox* Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	Card->SetContent(Rows);
	Body->AddChildToVerticalBox(Card);
	return Rows;
}

void USettingsWidget::AddStepper(UPanelWidget* Section, ESettingRow Row, const FText& Label)
{
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* NameSlot = Line->AddChildToHorizontalBox(FarmUI::MakeText(WidgetTree, Label, 14.0f));
	NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	NameSlot->SetVerticalAlignment(VAlign_Center);

	EFarmSoundChannel Channel;
	if (SettingsMenu::IsVolume(Row, Channel))
	{
		USizeBox* MeterBox = WidgetTree->ConstructWidget<USizeBox>();
		MeterBox->SetWidthOverride(120.0f);
		MeterBox->SetHeightOverride(8.0f);
		UProgressBar* Meter = WidgetTree->ConstructWidget<UProgressBar>();
		FarmUI::StyleMeter(Meter, Channel == EFarmSoundChannel::Master ? FarmUI::Colors::Gold : FarmUI::Colors::Accent);
		MeterBox->SetContent(Meter);
		UHorizontalBoxSlot* MeterSlot = Line->AddChildToHorizontalBox(MeterBox);
		MeterSlot->SetVerticalAlignment(VAlign_Center);
		MeterSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
		Meters.Add(Row, Meter);
	}

	auto AddArrow = [this, Line, Row](int32 Delta)
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(32.0f);
		Size->SetHeightOverride(30.0f);
		USettingsButton* Button = WidgetTree->ConstructWidget<USettingsButton>();
		Button->Setup(this, Row, Delta, Delta < 0 ? NSLOCTEXT("Settings", "Prev", "‹") : NSLOCTEXT("Settings", "Next", "›"));
		Size->SetContent(Button);
		Line->AddChildToHorizontalBox(Size)->SetVerticalAlignment(VAlign_Center);
	};
	AddArrow(-1);
	USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>();
	ValueBox->SetWidthOverride(176.0f);
	UTextBlock* Value = FarmUI::MakeText(WidgetTree, FText::GetEmpty(), 14.0f, true);
	Value->SetJustification(ETextJustify::Center);
	ValueBox->SetContent(Value);
	Line->AddChildToHorizontalBox(ValueBox)->SetVerticalAlignment(VAlign_Center);
	AddArrow(1);
	ValueLabels.Add(Row, Value);
	Section->AddChild(Line);
	if (UVerticalBoxSlot* LineSlot = Cast<UVerticalBoxSlot>(Line->Slot)) LineSlot->SetPadding(FMargin(0.0f, 5.0f));
}

void USettingsWidget::AddControls()
{
	UPanelWidget* Section = AddSection(NSLOCTEXT("Settings", "Controls", "Controls"));
	UUniformGridPanel* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Grid->SetSlotPadding(FMargin(0.0f, 5.0f, 12.0f, 5.0f));
	const TPair<FText, FText> Keys[] = {
		{ NSLOCTEXT("Settings", "KeyMove", "W A S D"), NSLOCTEXT("Settings", "ActMove", "Move") },
		{ NSLOCTEXT("Settings", "KeyLook", "Mouse"), NSLOCTEXT("Settings", "ActLook", "Look around") },
		{ NSLOCTEXT("Settings", "KeyJump", "Space"), NSLOCTEXT("Settings", "ActJump", "Jump") },
		{ NSLOCTEXT("Settings", "KeyInv", "I"), NSLOCTEXT("Settings", "ActInv", "Inventory") },
		{ NSLOCTEXT("Settings", "KeyBuild", "B"), NSLOCTEXT("Settings", "ActBuild", "Build mode") },
		{ NSLOCTEXT("Settings", "KeyDrop", "G"), NSLOCTEXT("Settings", "ActDrop", "Drop held item") },
		{ NSLOCTEXT("Settings", "KeySkip", "F1"), NSLOCTEXT("Settings", "ActSkip", "Skip first-day tips") },
		{ NSLOCTEXT("Settings", "KeySettings", "F10"), NSLOCTEXT("Settings", "ActSettings", "Settings") },
		{ NSLOCTEXT("Settings", "KeyEsc", "Esc"), NSLOCTEXT("Settings", "ActEsc", "Close a panel") },
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Keys); ++Index)
	{
		Grid->AddChildToUniformGrid(FarmUI::MakeKeyHint(WidgetTree, Keys[Index].Key, Keys[Index].Value), Index / 2, Index % 2);
	}
	Section->AddChild(Grid);
	if (UVerticalBoxSlot* GridSlot = Cast<UVerticalBoxSlot>(Grid->Slot)) GridSlot->SetPadding(FMargin(0.0f, 4.0f));
	UTextBlock* Note = FarmUI::MakeText(WidgetTree, NSLOCTEXT("Settings", "Rebinding", "Key rebinding is not available yet."), 11.0f, false, FarmUI::Colors::Muted);
	Section->AddChild(Note);
	if (UVerticalBoxSlot* NoteSlot = Cast<UVerticalBoxSlot>(Note->Slot)) NoteSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 6.0f));
}

void USettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	Refresh();
}

void USettingsWidget::NativeDestruct()
{
	// Closing by any route (Esc, F10, another panel opening) keeps what the player chose.
	if (Settings && bLiveSettings) Settings->SaveSettings();
	Super::NativeDestruct();
}

FText USettingsWidget::GetValueText(ESettingRow Row) const
{
	if (!Settings) return FText::GetEmpty();
	EFarmSoundChannel Channel;
	if (SettingsMenu::IsVolume(Row, Channel))
	{
		return FText::Format(NSLOCTEXT("Settings", "Percent", "{0}%"), FText::AsNumber(FMath::RoundToInt(Settings->GetVolume(Channel) * 100.0f)));
	}
	switch (Row)
	{
	case ESettingRow::Quality:
		switch (Settings->GetOverallScalabilityLevel())
		{
		case 0: return NSLOCTEXT("Settings", "Low", "Low");
		case 1: return NSLOCTEXT("Settings", "Medium", "Medium");
		case 2: return NSLOCTEXT("Settings", "High", "High");
		case 3: return NSLOCTEXT("Settings", "Epic", "Epic");
		case 4: return NSLOCTEXT("Settings", "Cinematic", "Cinematic");
		default: return NSLOCTEXT("Settings", "Custom", "Custom");
		}
	case ESettingRow::WindowMode:
		switch (Settings->GetFullscreenMode())
		{
		case EWindowMode::Fullscreen: return NSLOCTEXT("Settings", "Fullscreen", "Fullscreen");
		case EWindowMode::WindowedFullscreen: return NSLOCTEXT("Settings", "Borderless", "Borderless window");
		default: return NSLOCTEXT("Settings", "Windowed", "Windowed");
		}
	case ESettingRow::Resolution:
	{
		const FIntPoint Size = Settings->GetScreenResolution();
		return FText::Format(NSLOCTEXT("Settings", "ResolutionValue", "{0} × {1}"), FText::AsNumber(Size.X, &FNumberFormattingOptions::DefaultNoGrouping()),
			FText::AsNumber(Size.Y, &FNumberFormattingOptions::DefaultNoGrouping()));
	}
	case ESettingRow::FrameRateLimit:
	{
		const float Limit = Settings->GetFrameRateLimit();
		return Limit <= 0.0f ? NSLOCTEXT("Settings", "Unlimited", "Unlimited")
			: FText::Format(NSLOCTEXT("Settings", "Fps", "{0} fps"), FText::AsNumber(FMath::RoundToInt(Limit)));
	}
	case ESettingRow::VSync:
		return Settings->IsVSyncEnabled() ? NSLOCTEXT("Settings", "On", "On") : NSLOCTEXT("Settings", "Off", "Off");
	default:
		return FText::GetEmpty();
	}
}

void USettingsWidget::ChangeSetting(ESettingRow Row, int32 Delta)
{
	if (Row == ESettingRow::Close)
	{
		Close();
		return;
	}
	if (!ResolveSettings()) return;
	const int32 Direction = Delta < 0 ? -1 : 1;
	EFarmSoundChannel Channel;
	if (SettingsMenu::IsVolume(Row, Channel))
	{
		const float Stepped = FMath::RoundToFloat((Settings->GetVolume(Channel) + Direction * VolumeStep) * 10.0f) / 10.0f;
		Settings->SetVolume(Channel, Stepped);
		Settings->ApplyAudio(this);
		Refresh();
		return;
	}
	switch (Row)
	{
	case ESettingRow::Quality:
	{
		const int32 Current = Settings->GetOverallScalabilityLevel();
		// "Custom" (-1) steps to Low going forward and Cinematic going back.
		const int32 Next = Current < 0 ? (Direction > 0 ? 0 : SettingsMenu::QualityLevels - 1)
			: (Current + Direction + SettingsMenu::QualityLevels) % SettingsMenu::QualityLevels;
		Settings->SetOverallScalabilityLevel(Next);
		break;
	}
	case ESettingRow::WindowMode:
		Settings->SetFullscreenMode(SettingsMenu::WindowModes[SettingsMenu::Step(SettingsMenu::WindowModes, Settings->GetFullscreenMode(), Direction)]);
		break;
	case ESettingRow::Resolution:
	{
		if (Resolutions.IsEmpty()) UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
		if (Resolutions.IsEmpty()) break;
		const int32 Current = Resolutions.IndexOfByKey(Settings->GetScreenResolution());
		const int32 Next = Current == INDEX_NONE ? Resolutions.Num() - 1 : (Current + Direction + Resolutions.Num()) % Resolutions.Num();
		Settings->SetScreenResolution(Resolutions[Next]);
		break;
	}
	case ESettingRow::FrameRateLimit:
		Settings->SetFrameRateLimit(SettingsMenu::FrameRates[SettingsMenu::Step(SettingsMenu::FrameRates, Settings->GetFrameRateLimit(), Direction)]);
		break;
	case ESettingRow::VSync:
		Settings->SetVSyncEnabled(!Settings->IsVSyncEnabled());
		break;
	case ESettingRow::ResetDefaults:
		Settings->SetToDefaults();
		Settings->ApplyAudio(this);
		break;
	default:
		break;
	}
	ApplyGraphics();
	Refresh();
}

void USettingsWidget::ApplyGraphics()
{
	if (bLiveSettings && Settings) Settings->ApplySettings(false);
}

void USettingsWidget::Refresh()
{
	for (const TPair<ESettingRow, TObjectPtr<UTextBlock>>& Pair : ValueLabels)
	{
		if (Pair.Value) Pair.Value->SetText(GetValueText(Pair.Key));
	}
	EFarmSoundChannel Channel;
	for (const TPair<ESettingRow, TObjectPtr<UProgressBar>>& Pair : Meters)
	{
		if (Pair.Value && Settings && SettingsMenu::IsVolume(Pair.Key, Channel)) Pair.Value->SetPercent(Settings->GetVolume(Channel));
	}
}

void USettingsWidget::Close()
{
	// One step back up the menu stack: to the pause or title screen when settings was opened
	// from one of them, and out to the farm when F10 opened it during play.
	GoBack();
}

FReply USettingsWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::F10)
	{
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}
