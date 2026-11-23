#pragma once

#include "CoreMinimal.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UProgressBar;
class UTextBlock;
class UWidget;
class UWidgetTree;

// Shared look for every in-game panel: warm wood panels, cream text, green actions and gold
// money. Panels are built in C++, so they call these helpers instead of Widget Blueprints.
namespace FarmUI
{
	namespace Colors
	{
		ANIMALFARM_API extern const FLinearColor Backdrop;
		ANIMALFARM_API extern const FLinearColor Panel;
		ANIMALFARM_API extern const FLinearColor PanelOutline;
		ANIMALFARM_API extern const FLinearColor Card;
		ANIMALFARM_API extern const FLinearColor CardHover;
		ANIMALFARM_API extern const FLinearColor CardPressed;
		ANIMALFARM_API extern const FLinearColor Inset;
		ANIMALFARM_API extern const FLinearColor Accent;
		ANIMALFARM_API extern const FLinearColor AccentHover;
		ANIMALFARM_API extern const FLinearColor AccentPressed;
		ANIMALFARM_API extern const FLinearColor Gold;
		ANIMALFARM_API extern const FLinearColor Text;
		ANIMALFARM_API extern const FLinearColor Muted;
		ANIMALFARM_API extern const FLinearColor Good;
		ANIMALFARM_API extern const FLinearColor Danger;
		ANIMALFARM_API extern const FLinearColor Dark;
	}

	enum class EButtonKind : uint8
	{
		Primary,	// Green: the main action (buy, confirm, done)
		Secondary,	// Wood: everything else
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

	ANIMALFARM_API void SetFont(UTextBlock* Text, float Size, bool bBold = false, const FLinearColor& Color = Colors::Text);
	ANIMALFARM_API UTextBlock* MakeText(UWidgetTree* Tree, const FText& Value, float Size = 14.0f, bool bBold = false, const FLinearColor& Color = Colors::Text);
	// Small spaced-out capitals for section headings.
	ANIMALFARM_API UTextBlock* MakeSectionLabel(UWidgetTree* Tree, const FText& Value);

	// The outer panel: rounded wood with a brass outline.
	ANIMALFARM_API UBorder* MakePanel(UWidgetTree* Tree, const FMargin& Padding = FMargin(24.0f, 20.0f));
	ANIMALFARM_API UBorder* MakeCard(UWidgetTree* Tree, const FMargin& Padding = FMargin(12.0f, 10.0f), const FLinearColor& Fill = Colors::Card);
	ANIMALFARM_API UWidget* MakeDivider(UWidgetTree* Tree);
	// Round gold coin next to an amount. Returns the pill; OutAmount is the number label.
	ANIMALFARM_API UWidget* MakeMoneyPill(UWidgetTree* Tree, UTextBlock*& OutAmount, float Size = 18.0f);

	// A key cap ("Esc") followed by what it does ("Close").
	ANIMALFARM_API UWidget* MakeKeyHint(UWidgetTree* Tree, const FText& Key, const FText& Action);
	ANIMALFARM_API UHorizontalBox* MakeHintBar(UWidgetTree* Tree, std::initializer_list<TPair<FText, FText>> Hints);

	ANIMALFARM_API void StyleButton(UButton* Button, EButtonKind Kind);
	// Replaces the button's content with a styled label and returns it.
	ANIMALFARM_API UTextBlock* SetButtonLabel(UButton* Button, const FText& Label, float Size = 14.0f, bool bBold = true, const FLinearColor& Color = Colors::Text);

	ANIMALFARM_API void StyleMeter(UProgressBar* Bar, const FLinearColor& Fill = Colors::Accent);
}
