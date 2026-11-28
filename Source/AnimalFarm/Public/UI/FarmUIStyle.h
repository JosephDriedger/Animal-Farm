#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UProgressBar;
class UScrollBox;
class UTextBlock;
class UWidget;
class UWidgetTree;

// Shared look for every in-game panel: parchment windows in wooden frames with a red ribbon
// for the title, wood buttons for the main action, and the rounded Fredoka font. It matches the
// item icons (cream, brown outlines) and the cubic low-poly farm.
//
// Art: Kenney "UI Pack - Adventure" (CC0) in /Game/_Main/UI/Kit, Fredoka (OFL) in
// /Game/_Main/UI/Fonts. See Art/ThirdParty for sources and licences. Panels are built in C++,
// so they call these helpers instead of Widget Blueprints.
namespace FarmUI
{
	namespace Colors
	{
		// Dims the farm behind a panel.
		ANIMALFARM_API extern const FLinearColor Backdrop;
		// Parchment, the window background.
		ANIMALFARM_API extern const FLinearColor Panel;
		// The dark brown outline every piece of art shares.
		ANIMALFARM_API extern const FLinearColor PanelOutline;
		// Rows and cards sitting on the parchment.
		ANIMALFARM_API extern const FLinearColor Card;
		ANIMALFARM_API extern const FLinearColor CardHover;
		ANIMALFARM_API extern const FLinearColor CardPressed;
		// Wells and tracks pressed into the parchment.
		ANIMALFARM_API extern const FLinearColor Inset;
		// Wood: the main action.
		ANIMALFARM_API extern const FLinearColor Accent;
		ANIMALFARM_API extern const FLinearColor AccentHover;
		ANIMALFARM_API extern const FLinearColor AccentPressed;
		// Money and prices: a dark amber that reads on parchment.
		ANIMALFARM_API extern const FLinearColor Gold;
		// Body text on parchment.
		ANIMALFARM_API extern const FLinearColor Text;
		ANIMALFARM_API extern const FLinearColor Muted;
		ANIMALFARM_API extern const FLinearColor Good;
		ANIMALFARM_API extern const FLinearColor Danger;
		// Deep brown: shades and key-cap text.
		ANIMALFARM_API extern const FLinearColor Dark;
		// Text on wood, red and green: cream.
		ANIMALFARM_API extern const FLinearColor OnDark;
		// The selected inventory slot.
		ANIMALFARM_API extern const FLinearColor Selected;
	}

	enum class EButtonKind : uint8
	{
		Primary,	// Wood: the main action (buy, confirm, done)
		Secondary,	// Parchment with a brown edge: everything else
		Tab,		// Unselected tab or segmented option
		TabActive,	// Selected tab
		Slot,		// Inventory slot
		SlotActive,	// Held inventory slot
		Icon,		// Small round stepper and close buttons
		Option		// Full-width list entry
	};

	constexpr float PanelRadius = 14.0f;
	constexpr float CardRadius = 9.0f;

	ANIMALFARM_API FSlateBrush Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.0f);
	// Per-corner radii: top-left, top-right, bottom-right, bottom-left.
	ANIMALFARM_API FSlateBrush Rounded(const FLinearColor& Fill, const FVector4& Corners);

	// Fredoka at Size: SemiBold when bBold, otherwise Regular. Falls back to the engine font if
	// the font assets are missing.
	ANIMALFARM_API FSlateFontInfo Font(float Size, bool bBold = false);

	ANIMALFARM_API void SetFont(UTextBlock* Text, float Size, bool bBold = false, const FLinearColor& Color = Colors::Text);
	ANIMALFARM_API UTextBlock* MakeText(UWidgetTree* Tree, const FText& Value, float Size = 14.0f, bool bBold = false, const FLinearColor& Color = Colors::Text);
	// Small spaced-out capitals for section headings.
	ANIMALFARM_API UTextBlock* MakeSectionLabel(UWidgetTree* Tree, const FText& Value);

	// The outer window: parchment in a wooden frame.
	ANIMALFARM_API UBorder* MakePanel(UWidgetTree* Tree, const FMargin& Padding = FMargin(24.0f, 20.0f));
	// Puts a red ribbon with Title across the top of Panel and returns the new root to use in
	// place of Panel. Panel keeps its content; it moves down to make room for the ribbon.
	ANIMALFARM_API UWidget* AddTitleRibbon(UWidgetTree* Tree, UBorder* Panel, const FText& Title, float Size = 22.0f);
	ANIMALFARM_API UBorder* MakeCard(UWidgetTree* Tree, const FMargin& Padding = FMargin(12.0f, 10.0f), const FLinearColor& Fill = Colors::Card);
	ANIMALFARM_API UWidget* MakeDivider(UWidgetTree* Tree);
	// Round gold coin next to an amount. Returns the pill; OutAmount is the number label.
	ANIMALFARM_API UWidget* MakeMoneyPill(UWidgetTree* Tree, UTextBlock*& OutAmount, float Size = 18.0f);

	// A key cap ("Esc") followed by what it does ("Close").
	ANIMALFARM_API UWidget* MakeKeyHint(UWidgetTree* Tree, const FText& Key, const FText& Action);
	ANIMALFARM_API UHorizontalBox* MakeHintBar(UWidgetTree* Tree, std::initializer_list<TPair<FText, FText>> Hints);

	// Also recolours the button's label, if it has one, to suit the new background.
	ANIMALFARM_API void StyleButton(UButton* Button, EButtonKind Kind);
	// Replaces the button's content with a styled label and returns it. With no Color the label
	// is cream on wood buttons and brown on parchment ones.
	ANIMALFARM_API UTextBlock* SetButtonLabel(UButton* Button, const FText& Label, float Size = 14.0f, bool bBold = true, TOptional<FLinearColor> Color = {});

	ANIMALFARM_API void StyleMeter(UProgressBar* Bar, const FLinearColor& Fill = Colors::Accent);
	// A wooden scroll thumb on a parchment track.
	ANIMALFARM_API void StyleScrollBox(UScrollBox* Scroll);
}
