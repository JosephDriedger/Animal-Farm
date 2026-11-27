#include "UI/FarmUIStyle.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"

namespace FarmUI
{
	namespace Colors
	{
		// Defined in sRGB so the values match what a colour picker shows.
		const FLinearColor Backdrop(FColor(12, 9, 6, 150));
		const FLinearColor Panel(FColor(42, 31, 24, 246));
		const FLinearColor PanelOutline(FColor(140, 106, 63));
		const FLinearColor Card(FColor(60, 46, 36));
		const FLinearColor CardHover(FColor(78, 61, 47));
		const FLinearColor CardPressed(FColor(48, 37, 29));
		const FLinearColor Inset(FColor(32, 24, 19));
		const FLinearColor Accent(FColor(111, 168, 74));
		const FLinearColor AccentHover(FColor(131, 189, 92));
		const FLinearColor AccentPressed(FColor(90, 140, 59));
		const FLinearColor Gold(FColor(242, 193, 78));
		const FLinearColor Text(FColor(245, 236, 217));
		const FLinearColor Muted(FColor(191, 174, 147));
		const FLinearColor Good(FColor(143, 209, 106));
		const FLinearColor Danger(FColor(224, 100, 79));
		const FLinearColor Dark(FColor(42, 31, 24));
	}

	FSlateBrush Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float OutlineWidth)
	{
		return FSlateRoundedBoxBrush(Fill, Radius, Outline, OutlineWidth);
	}

	FSlateBrush Rounded(const FLinearColor& Fill, const FVector4& Corners)
	{
		return FSlateRoundedBoxBrush(Fill, Corners);
	}

	void SetFont(UTextBlock* Text, float Size, bool bBold, const FLinearColor& Color)
	{
		if (!Text) return;
		Text->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size));
		Text->SetColorAndOpacity(FSlateColor(Color));
	}

	UTextBlock* MakeText(UWidgetTree* Tree, const FText& Value, float Size, bool bBold, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>();
		Block->SetText(Value);
		SetFont(Block, Size, bBold, Color);
		return Block;
	}

	UTextBlock* MakeSectionLabel(UWidgetTree* Tree, const FText& Value)
	{
		UTextBlock* Block = MakeText(Tree, Value.ToUpper(), 11.0f, true, Colors::Gold);
		FSlateFontInfo Font = Block->GetFont();
		Font.LetterSpacing = 160;
		Block->SetFont(Font);
		return Block;
	}

	UBorder* MakePanel(UWidgetTree* Tree, const FMargin& Padding)
	{
		UBorder* Border = Tree->ConstructWidget<UBorder>();
		Border->SetBrush(Rounded(Colors::Panel, PanelRadius, Colors::PanelOutline, 2.0f));
		Border->SetPadding(Padding);
		return Border;
	}

	UBorder* MakeCard(UWidgetTree* Tree, const FMargin& Padding, const FLinearColor& Fill)
	{
		UBorder* Border = Tree->ConstructWidget<UBorder>();
		Border->SetBrush(Rounded(Fill, CardRadius));
		Border->SetPadding(Padding);
		return Border;
	}

	UWidget* MakeDivider(UWidgetTree* Tree)
	{
		USizeBox* Size = Tree->ConstructWidget<USizeBox>();
		Size->SetHeightOverride(2.0f);
		UBorder* Line = Tree->ConstructWidget<UBorder>();
		Line->SetBrush(Rounded(Colors::PanelOutline * FLinearColor(1.0f, 1.0f, 1.0f, 0.55f), 1.0f));
		Size->SetContent(Line);
		return Size;
	}

	UWidget* MakeMoneyPill(UWidgetTree* Tree, UTextBlock*& OutAmount, float Size)
	{
		UBorder* Pill = Tree->ConstructWidget<UBorder>();
		Pill->SetBrush(Rounded(Colors::Inset, Size, Colors::Gold * FLinearColor(1.0f, 1.0f, 1.0f, 0.6f), 1.5f));
		Pill->SetPadding(FMargin(6.0f, 4.0f, 14.0f, 4.0f));
		UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>();

		USizeBox* CoinSize = Tree->ConstructWidget<USizeBox>();
		CoinSize->SetWidthOverride(Size + 8.0f);
		CoinSize->SetHeightOverride(Size + 8.0f);
		UBorder* Coin = Tree->ConstructWidget<UBorder>();
		Coin->SetBrush(Rounded(Colors::Gold, Size, FLinearColor(FColor(196, 140, 40)), 2.0f));
		// Inner ring gives the coin a stamped rim.
		Coin->SetPadding(FMargin(Size * 0.22f));
		UBorder* Face = Tree->ConstructWidget<UBorder>();
		Face->SetBrush(Rounded(FLinearColor(FColor(250, 214, 110)), Size, FLinearColor(FColor(214, 160, 52)), 1.5f));
		Coin->SetContent(Face);
		CoinSize->SetContent(Coin);
		Row->AddChildToHorizontalBox(CoinSize)->SetVerticalAlignment(VAlign_Center);

		OutAmount = MakeText(Tree, FText::GetEmpty(), Size, true, Colors::Gold);
		UHorizontalBoxSlot* AmountSlot = Row->AddChildToHorizontalBox(OutAmount);
		AmountSlot->SetVerticalAlignment(VAlign_Center);
		AmountSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
		Pill->SetContent(Row);
		return Pill;
	}

	UWidget* MakeKeyHint(UWidgetTree* Tree, const FText& Key, const FText& Action)
	{
		UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>();
		UBorder* Cap = Tree->ConstructWidget<UBorder>();
		Cap->SetBrush(Rounded(Colors::Text, 5.0f, FLinearColor(FColor(160, 140, 110)), 1.0f));
		Cap->SetPadding(FMargin(7.0f, 1.0f));
		Cap->SetContent(MakeText(Tree, Key, 11.0f, true, Colors::Dark));
		Row->AddChildToHorizontalBox(Cap)->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(MakeText(Tree, Action, 12.0f, false, Colors::Muted));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		LabelSlot->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
		return Row;
	}

	UHorizontalBox* MakeHintBar(UWidgetTree* Tree, std::initializer_list<TPair<FText, FText>> Hints)
	{
		UHorizontalBox* Bar = Tree->ConstructWidget<UHorizontalBox>();
		for (const TPair<FText, FText>& Hint : Hints)
		{
			Bar->AddChildToHorizontalBox(MakeKeyHint(Tree, Hint.Key, Hint.Value))->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));
		}
		return Bar;
	}

	void StyleButton(UButton* Button, EButtonKind Kind)
	{
		if (!Button) return;
		FLinearColor Normal = Colors::Card, Hover = Colors::CardHover, Pressed = Colors::CardPressed;
		FLinearColor Outline = FLinearColor::Transparent;
		float Radius = CardRadius, OutlineWidth = 0.0f;
		FMargin Padding(14.0f, 7.0f);
		switch (Kind)
		{
		case EButtonKind::Primary:
			Normal = Colors::Accent; Hover = Colors::AccentHover; Pressed = Colors::AccentPressed;
			break;
		case EButtonKind::Tab:
			Normal = Colors::Inset; Hover = Colors::Card; Pressed = Colors::CardPressed;
			Radius = 16.0f; Padding = FMargin(20.0f, 6.0f);
			break;
		case EButtonKind::TabActive:
			Normal = Colors::Accent; Hover = Colors::AccentHover; Pressed = Colors::AccentPressed;
			Radius = 16.0f; Padding = FMargin(20.0f, 6.0f);
			break;
		case EButtonKind::Slot:
			Normal = Colors::Card; Hover = Colors::CardHover; Pressed = Colors::CardPressed;
			Outline = Colors::PanelOutline * FLinearColor(1.0f, 1.0f, 1.0f, 0.35f); OutlineWidth = 1.0f;
			Padding = FMargin(6.0f);
			break;
		case EButtonKind::SlotActive:
			Normal = FLinearColor(FColor(58, 74, 40)); Hover = FLinearColor(FColor(68, 88, 46)); Pressed = Normal;
			Outline = Colors::Accent; OutlineWidth = 2.5f;
			Padding = FMargin(6.0f);
			break;
		case EButtonKind::Icon:
			Radius = 15.0f; Padding = FMargin(4.0f, 1.0f);
			break;
		case EButtonKind::Option:
			Padding = FMargin(14.0f, 10.0f);
			Outline = Colors::PanelOutline * FLinearColor(1.0f, 1.0f, 1.0f, 0.3f); OutlineWidth = 1.0f;
			break;
		case EButtonKind::Secondary:
		default:
			break;
		}

		FButtonStyle Style;
		Style.SetNormal(Rounded(Normal, Radius, Outline, OutlineWidth));
		Style.SetHovered(Rounded(Hover, Radius, Kind == EButtonKind::SlotActive ? Outline : Colors::Gold * FLinearColor(1.0f, 1.0f, 1.0f, 0.7f), FMath::Max(OutlineWidth, 1.5f)));
		Style.SetPressed(Rounded(Pressed, Radius, Outline, OutlineWidth));
		Style.SetDisabled(Rounded(Colors::Inset * FLinearColor(1.0f, 1.0f, 1.0f, 0.7f), Radius));
		Style.SetNormalPadding(Padding);
		// Pressed content nudges down a pixel so clicks feel physical.
		Style.SetPressedPadding(FMargin(Padding.Left, Padding.Top + 1.0f, Padding.Right, Padding.Bottom - 1.0f));
		Button->SetStyle(Style);
		Button->SetBackgroundColor(FLinearColor::White);
	}

	UTextBlock* SetButtonLabel(UButton* Button, const FText& Label, float Size, bool bBold, const FLinearColor& Color)
	{
		UTextBlock* Text = NewObject<UTextBlock>(Button);
		Text->SetText(Label);
		Text->SetJustification(ETextJustify::Center);
		SetFont(Text, Size, bBold, Color);
		Button->SetContent(Text);
		return Text;
	}

	void StyleMeter(UProgressBar* Bar, const FLinearColor& Fill)
	{
		if (!Bar) return;
		FProgressBarStyle Style;
		Style.SetBackgroundImage(Rounded(Colors::Inset, 5.0f));
		Style.SetFillImage(Rounded(Fill, 5.0f));
		Style.SetMarqueeImage(Rounded(Fill, 5.0f));
		Bar->SetWidgetStyle(Style);
		Bar->SetFillColorAndOpacity(FLinearColor::White);
		Bar->SetBorderPadding(FVector2D::ZeroVector);
	}
}
