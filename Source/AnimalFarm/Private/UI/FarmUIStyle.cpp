#include "UI/FarmUIStyle.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"

namespace FarmUI
{
	namespace Colors
	{
		// Defined in sRGB so the values match what a colour picker shows. The wood, parchment
		// and outline colours are sampled from the Kenney art so code-drawn pieces blend in.
		const FLinearColor Backdrop(FColor(30, 20, 10, 120));
		const FLinearColor Panel(FColor(255, 241, 210));
		const FLinearColor PanelOutline(FColor(109, 75, 39));
		const FLinearColor Card(FColor(247, 228, 190));
		const FLinearColor CardHover(FColor(255, 246, 224));
		const FLinearColor CardPressed(FColor(236, 212, 168));
		const FLinearColor Inset(FColor(234, 211, 166));
		const FLinearColor Accent(FColor(163, 112, 58));
		const FLinearColor AccentHover(FColor(180, 123, 65));
		const FLinearColor AccentPressed(FColor(140, 95, 48));
		const FLinearColor Gold(FColor(176, 106, 16));
		const FLinearColor Text(FColor(74, 50, 29));
		const FLinearColor Muted(FColor(138, 106, 74));
		const FLinearColor Good(FColor(70, 135, 44));
		const FLinearColor Danger(FColor(194, 70, 59));
		const FLinearColor Dark(FColor(42, 29, 20));
		const FLinearColor OnDark(FColor(255, 241, 210));
		const FLinearColor Selected(FColor(114, 184, 78));
	}

	namespace
	{
		UTexture2D* Kit(const TCHAR* Name)
		{
			const FString Path = FString::Printf(TEXT("/Game/_Main/UI/Kit/T_UI_%s.T_UI_%s"), Name, Name);
			return LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		}

		// A 9-slice brush from the Kenney kit. DrawSize is how big the whole image is drawn,
		// which sets how thick the borders look; Margin is the stretch-free edge, as a fraction.
		// Falls back to a rounded box in Fallback when the texture is missing.
		FSlateBrush Sliced(const TCHAR* Name, const FVector2D& DrawSize, const FMargin& Margin, const FLinearColor& Fallback,
			const FLinearColor& Tint = FLinearColor::White)
		{
			UTexture2D* Texture = Kit(Name);
			if (!Texture) return Rounded(Fallback * Tint, CardRadius, Colors::PanelOutline, 2.0f);
			FSlateBrush Brush;
			Brush.SetResourceObject(Texture);
			Brush.ImageSize = DrawSize;
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.Margin = Margin;
			Brush.TintColor = FSlateColor(Tint);
			return Brush;
		}

		// Button art: 96x48 at 2x, a 4px outline and 4px bevel, rounded corners.
		const FMargin ButtonMargin(0.17f, 0.34f);
		// Panel art: 128x128 at 2x, a 16px frame with rounded corners.
		const FMargin PanelMargin(0.25f);

		bool IsDarkKind(EButtonKind Kind)
		{
			return Kind == EButtonKind::Primary || Kind == EButtonKind::TabActive;
		}

		// Remembered per button so a label set later still gets the right colour.
		TMap<TWeakObjectPtr<const UButton>, EButtonKind>& Kinds()
		{
			static TMap<TWeakObjectPtr<const UButton>, EButtonKind> Map;
			return Map;
		}

		TSharedPtr<const FCompositeFont> Fredoka()
		{
			// FStandaloneCompositeFont keeps the font faces from being garbage collected.
			static TSharedPtr<FStandaloneCompositeFont> Composite;
			static bool bTried = false;
			if (!bTried)
			{
				bTried = true;
				UFontFace* Regular = LoadObject<UFontFace>(nullptr, TEXT("/Game/_Main/UI/Fonts/Fredoka_Regular.Fredoka_Regular"), nullptr, LOAD_NoWarn | LOAD_Quiet);
				UFontFace* SemiBold = LoadObject<UFontFace>(nullptr, TEXT("/Game/_Main/UI/Fonts/Fredoka_SemiBold.Fredoka_SemiBold"), nullptr, LOAD_NoWarn | LOAD_Quiet);
				if (Regular && SemiBold)
				{
					Composite = MakeShared<FStandaloneCompositeFont>();
					FTypefaceEntry& RegularEntry = Composite->DefaultTypeface.Fonts.Emplace_GetRef(TEXT("Regular"));
					RegularEntry.Font = FFontData(Regular);
					FTypefaceEntry& BoldEntry = Composite->DefaultTypeface.Fonts.Emplace_GetRef(TEXT("Bold"));
					BoldEntry.Font = FFontData(SemiBold);
				}
			}
			return Composite;
		}
	}

	FSlateBrush Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float OutlineWidth)
	{
		return FSlateRoundedBoxBrush(Fill, Radius, Outline, OutlineWidth);
	}

	FSlateBrush Rounded(const FLinearColor& Fill, const FVector4& Corners)
	{
		return FSlateRoundedBoxBrush(Fill, Corners);
	}

	FSlateFontInfo Font(float Size, bool bBold)
	{
		if (const TSharedPtr<const FCompositeFont> Composite = Fredoka())
		{
			return FSlateFontInfo(Composite, Size, bBold ? TEXT("Bold") : TEXT("Regular"));
		}
		return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
	}

	void SetFont(UTextBlock* Text, float Size, bool bBold, const FLinearColor& Color)
	{
		if (!Text) return;
		Text->SetFont(Font(Size, bBold));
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
		UTextBlock* Block = MakeText(Tree, Value.ToUpper(), 11.0f, true, Colors::Muted);
		FSlateFontInfo Info = Block->GetFont();
		Info.LetterSpacing = 140;
		Block->SetFont(Info);
		return Block;
	}

	UBorder* MakePanel(UWidgetTree* Tree, const FMargin& Padding)
	{
		UBorder* Border = Tree->ConstructWidget<UBorder>();
		// Drawn at 3/4 size: a 12px wooden frame around the parchment.
		Border->SetBrush(Sliced(TEXT("panel_brown"), FVector2D(96.0f), PanelMargin, Colors::Panel));
		// The frame is part of the brush, so pad past it.
		Border->SetPadding(Padding + FMargin(6.0f));
		return Border;
	}

	UWidget* AddTitleRibbon(UWidgetTree* Tree, UBorder* Panel, const FText& Title, float Size)
	{
		// The ribbon art is 512x128 and bows up at both ends like a smile. Measured from the art,
		// the middle of its band sits at row 58.5 in the centre and rises by about 14.3 * u^2
		// rows, with u running from -1 at the left end to 1 at the right. The ribbon is drawn
		// whole (scaled, not stretched) so the bow keeps that shape, and the title's letters
		// follow it.
		constexpr float ArtWidth = 512.0f;
		constexpr float ArtHeight = 128.0f;
		constexpr float ArtBandMiddle = 58.5f;
		constexpr float ArtBow = 14.3f;

		const FSlateFontInfo TitleFont = Font(Size, true);
		const FString Letters = Title.ToString();
		TSharedPtr<FSlateFontMeasure> Measure;
		if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
		{
			Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		}
		TArray<float> Widths;
		float TextWidth = 0.0f;
		for (const TCHAR Letter : Letters)
		{
			const float Width = Measure ? Measure->Measure(FString(1, &Letter), TitleFont).X : Size * 0.6f;
			Widths.Add(Width);
			TextWidth += Width;
		}
		const float LineHeight = Measure ? Measure->Measure(Letters, TitleFont).Y : Size * 1.3f;

		// Wide enough for the title plus the folded ends.
		const float RibbonWidth = FMath::Max(300.0f, TextWidth + 140.0f);
		const float Scale = RibbonWidth / ArtWidth;
		const float RibbonHeight = ArtHeight * Scale;
		const float Bow = ArtBow * Scale;
		const float HalfWidth = RibbonWidth * 0.5f;

		UOverlay* Root = Tree->ConstructWidget<UOverlay>();
		// The panel starts halfway down the ribbon.
		UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel);
		PanelSlot->SetPadding(FMargin(0.0f, RibbonHeight * 0.5f, 0.0f, 0.0f));
		PanelSlot->SetHorizontalAlignment(HAlign_Fill);
		PanelSlot->SetVerticalAlignment(VAlign_Fill);
		// Room under the ribbon's folds (they hang to 84% of its height) before the content.
		Panel->SetPadding(Panel->GetPadding() + FMargin(0.0f, FMath::Max(0.0f, RibbonHeight * 0.34f - 8.0f), 0.0f, 0.0f));

		USizeBox* RibbonSize = Tree->ConstructWidget<USizeBox>();
		RibbonSize->SetWidthOverride(RibbonWidth);
		RibbonSize->SetHeightOverride(RibbonHeight);
		UOverlay* RibbonLayers = Tree->ConstructWidget<UOverlay>();
		UBorder* Ribbon = Tree->ConstructWidget<UBorder>();
		Ribbon->SetBrush(Sliced(TEXT("banner_classic_curtain"), FVector2D(RibbonWidth, RibbonHeight), FMargin(0.0f), Colors::Danger));
		UOverlaySlot* ArtSlot = RibbonLayers->AddChildToOverlay(Ribbon);
		ArtSlot->SetHorizontalAlignment(HAlign_Fill);
		ArtSlot->SetVerticalAlignment(VAlign_Fill);

		// One text block per letter, lifted and tilted to sit along the band's middle.
		UHorizontalBox* Line = Tree->ConstructWidget<UHorizontalBox>();
		float Cursor = -TextWidth * 0.5f;
		for (int32 Index = 0; Index < Letters.Len(); ++Index)
		{
			const float Centre = Cursor + Widths[Index] * 0.5f;
			Cursor += Widths[Index];
			const float U = Centre / HalfWidth;
			UTextBlock* Letter = MakeText(Tree, FText::FromString(Letters.Mid(Index, 1)), Size, true, Colors::OnDark);
			Letter->SetShadowOffset(FVector2D(0.0f, 2.0f));
			Letter->SetShadowColorAndOpacity(FLinearColor(FColor(142, 63, 56)));
			// Height on the curve, and its slope for the tilt (Slate's y points down).
			const float Lift = -Bow * U * U;
			const float Slope = -2.0f * Bow * Centre / (HalfWidth * HalfWidth);
			Letter->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			Letter->SetRenderTransform(FWidgetTransform(FVector2D(0.0f, Lift), FVector2D(1.0f), FVector2D::ZeroVector,
				FMath::RadiansToDegrees(FMath::Atan(Slope))));
			Line->AddChildToHorizontalBox(Letter);
		}
		UOverlaySlot* LineSlot = RibbonLayers->AddChildToOverlay(Line);
		LineSlot->SetHorizontalAlignment(HAlign_Center);
		LineSlot->SetVerticalAlignment(VAlign_Top);
		LineSlot->SetPadding(FMargin(0.0f, ArtBandMiddle * Scale - LineHeight * 0.5f, 0.0f, 0.0f));

		RibbonSize->SetContent(RibbonLayers);
		UOverlaySlot* RibbonSlot = Root->AddChildToOverlay(RibbonSize);
		RibbonSlot->SetHorizontalAlignment(HAlign_Center);
		RibbonSlot->SetVerticalAlignment(VAlign_Top);
		return Root;
	}

	UBorder* MakeCard(UWidgetTree* Tree, const FMargin& Padding, const FLinearColor& Fill)
	{
		UBorder* Border = Tree->ConstructWidget<UBorder>();
		// A soft brown edge so cards read as pieces of paper laid on the parchment.
		Border->SetBrush(Rounded(Fill, CardRadius, Colors::PanelOutline * FLinearColor(1.0f, 1.0f, 1.0f, 0.35f), 1.5f));
		Border->SetPadding(Padding);
		return Border;
	}

	UWidget* MakeDivider(UWidgetTree* Tree)
	{
		USizeBox* Size = Tree->ConstructWidget<USizeBox>();
		Size->SetHeightOverride(2.0f);
		UBorder* Line = Tree->ConstructWidget<UBorder>();
		Line->SetBrush(Rounded(Colors::PanelOutline * FLinearColor(1.0f, 1.0f, 1.0f, 0.3f), 1.0f));
		Size->SetContent(Line);
		return Size;
	}

	UWidget* MakeMoneyPill(UWidgetTree* Tree, UTextBlock*& OutAmount, float Size)
	{
		UBorder* Pill = Tree->ConstructWidget<UBorder>();
		Pill->SetBrush(Rounded(Colors::CardHover, Size + 6.0f, Colors::PanelOutline, 2.0f));
		Pill->SetPadding(FMargin(8.0f, 5.0f, 16.0f, 6.0f));
		UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>();

		USizeBox* CoinSize = Tree->ConstructWidget<USizeBox>();
		CoinSize->SetWidthOverride(Size + 8.0f);
		CoinSize->SetHeightOverride(Size + 8.0f);
		UBorder* Coin = Tree->ConstructWidget<UBorder>();
		Coin->SetBrush(Rounded(FLinearColor(FColor(242, 193, 78)), Size, Colors::PanelOutline, 2.0f));
		// Inner ring gives the coin a stamped rim.
		Coin->SetPadding(FMargin(Size * 0.22f));
		UBorder* Face = Tree->ConstructWidget<UBorder>();
		Face->SetBrush(Rounded(FLinearColor(FColor(250, 214, 110)), Size, FLinearColor(FColor(214, 160, 52)), 1.5f));
		Coin->SetContent(Face);
		CoinSize->SetContent(Coin);
		Row->AddChildToHorizontalBox(CoinSize)->SetVerticalAlignment(VAlign_Center);

		OutAmount = MakeText(Tree, FText::GetEmpty(), Size, true, Colors::Text);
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
		Cap->SetBrush(Rounded(Colors::CardHover, 5.0f, Colors::PanelOutline, 1.5f));
		Cap->SetPadding(FMargin(7.0f, 1.0f, 7.0f, 2.0f));
		Cap->SetContent(MakeText(Tree, Key, 11.0f, true, Colors::Text));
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
		const FLinearColor White = FLinearColor::White;
		// Hover brightens and warms; pressed darkens. Tints multiply the art.
		const FLinearColor HoverTint(1.12f, 1.08f, 1.0f);
		const FLinearColor PressTint(0.86f, 0.84f, 0.82f);
		const FVector2D ButtonSize(72.0f, 36.0f);
		const FVector2D WoodSize(64.0f);

		FSlateBrush Normal, Hover, Pressed;
		FMargin Padding(16.0f, 7.0f, 16.0f, 9.0f);
		switch (Kind)
		{
		case EButtonKind::Primary:
		case EButtonKind::TabActive:
			Normal = Sliced(TEXT("panel_brown_dark"), WoodSize, PanelMargin, Colors::Accent);
			Hover = Sliced(TEXT("panel_brown_dark"), WoodSize, PanelMargin, Colors::Accent, HoverTint);
			Pressed = Sliced(TEXT("panel_brown_dark"), WoodSize, PanelMargin, Colors::Accent, PressTint);
			if (Kind == EButtonKind::TabActive) Padding = FMargin(22.0f, 6.0f, 22.0f, 8.0f);
			break;
		case EButtonKind::Tab:
			// A step darker than the parchment so the selected tab stands out.
			Normal = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card, FLinearColor(0.93f, 0.9f, 0.84f));
			Hover = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card);
			Pressed = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card, PressTint);
			Padding = FMargin(22.0f, 6.0f, 22.0f, 8.0f);
			break;
		case EButtonKind::Slot:
			// Drawn rather than stretched from the button art, whose top tab looks odd on a
			// square; the outline matches the art's.
			Normal = Rounded(Colors::Card, CardRadius, Colors::PanelOutline * FLinearColor(1.0f, 1.0f, 1.0f, 0.75f), 2.0f);
			Hover = Rounded(Colors::CardHover, CardRadius, Colors::PanelOutline, 2.0f);
			Pressed = Rounded(Colors::CardPressed, CardRadius, Colors::PanelOutline, 2.0f);
			Padding = FMargin(7.0f);
			break;
		case EButtonKind::SlotActive:
			// The held slot: washed leaf-green with the kit's dark green edge.
			Normal = Rounded(FLinearColor(FColor(221, 239, 200)), CardRadius, FLinearColor(FColor(82, 135, 56)), 3.0f);
			Hover = Rounded(FLinearColor(FColor(230, 245, 212)), CardRadius, FLinearColor(FColor(82, 135, 56)), 3.0f);
			Pressed = Normal;
			Padding = FMargin(7.0f);
			break;
		case EButtonKind::Icon:
			Normal = Sliced(TEXT("round_brown"), FVector2D(34.0f), FMargin(0.5f), Colors::Card);
			Hover = Sliced(TEXT("round_brown"), FVector2D(34.0f), FMargin(0.5f), Colors::Card, HoverTint);
			Pressed = Sliced(TEXT("round_brown"), FVector2D(34.0f), FMargin(0.5f), Colors::Card, PressTint);
			Padding = FMargin(6.0f, 0.0f, 6.0f, 4.0f);
			break;
		case EButtonKind::Option:
			Normal = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card);
			Hover = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card, HoverTint);
			Pressed = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card, PressTint);
			Padding = FMargin(16.0f, 10.0f, 16.0f, 12.0f);
			break;
		case EButtonKind::Secondary:
		default:
			Normal = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card);
			Hover = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card, HoverTint);
			Pressed = Sliced(TEXT("button_brown"), ButtonSize, ButtonMargin, Colors::Card, PressTint);
			break;
		}

		FButtonStyle Style;
		Style.SetNormal(Normal);
		Style.SetHovered(Hover);
		Style.SetPressed(Pressed);
		// Disabled: the same shape, faded into the parchment.
		FSlateBrush Disabled = Normal;
		Disabled.TintColor = FSlateColor(FLinearColor(0.82f, 0.78f, 0.72f, 0.55f));
		Style.SetDisabled(Disabled);
		Style.SetNormalPadding(Padding);
		// Pressed content nudges down a pixel so clicks feel physical.
		Style.SetPressedPadding(FMargin(Padding.Left, Padding.Top + 1.0f, Padding.Right, Padding.Bottom - 1.0f));
		Button->SetStyle(Style);
		Button->SetBackgroundColor(White);

		Kinds().Add(Button, Kind);
		if (UTextBlock* Label = Cast<UTextBlock>(Button->GetContent()))
		{
			Label->SetColorAndOpacity(FSlateColor(IsDarkKind(Kind) ? Colors::OnDark : Colors::Text));
		}
	}

	UTextBlock* SetButtonLabel(UButton* Button, const FText& Label, float Size, bool bBold, TOptional<FLinearColor> Color)
	{
		UTextBlock* Text = NewObject<UTextBlock>(Button);
		Text->SetText(Label);
		Text->SetJustification(ETextJustify::Center);
		const EButtonKind* Kind = Kinds().Find(Button);
		const FLinearColor Auto = Kind && IsDarkKind(*Kind) ? Colors::OnDark : Colors::Text;
		SetFont(Text, Size, bBold, Color.Get(Auto));
		Button->SetContent(Text);
		return Text;
	}

	void StyleMeter(UProgressBar* Bar, const FLinearColor& Fill)
	{
		if (!Bar) return;
		FProgressBarStyle Style;
		Style.SetBackgroundImage(Rounded(Colors::Inset, 6.0f, Colors::PanelOutline * FLinearColor(1.0f, 1.0f, 1.0f, 0.5f), 1.5f));
		// The default fill is the kit's green bar; other colours are drawn to match its shape.
		FSlateBrush FillBrush = Fill.Equals(Colors::Accent)
			? Sliced(TEXT("progress_green"), FVector2D(12.0f, 24.0f), FMargin(0.4f), Colors::Selected)
			: Rounded(Fill, 6.0f, Colors::PanelOutline, 1.5f);
		Style.SetFillImage(FillBrush);
		Style.SetMarqueeImage(FillBrush);
		Bar->SetWidgetStyle(Style);
		Bar->SetFillColorAndOpacity(FLinearColor::White);
		Bar->SetBorderPadding(FVector2D::ZeroVector);
	}

	void StyleScrollBox(UScrollBox* Scroll)
	{
		if (!Scroll) return;
		FScrollBarStyle Bar = FCoreStyle::Get().GetWidgetStyle<FScrollBarStyle>("ScrollBar");
		const FSlateBrush Track = Rounded(Colors::Inset, 4.0f);
		const FSlateBrush Thumb = Sliced(TEXT("scrollbar_brown"), FVector2D(10.0f, 40.0f), FMargin(0.4f, 0.2f), Colors::Accent);
		FSlateBrush ThumbHover = Thumb;
		ThumbHover.TintColor = FSlateColor(FLinearColor(1.12f, 1.08f, 1.0f));
		Bar.SetVerticalBackgroundImage(Track);
		Bar.SetVerticalTopSlotImage(Track);
		Bar.SetVerticalBottomSlotImage(Track);
		Bar.SetNormalThumbImage(Thumb);
		Bar.SetHoveredThumbImage(ThumbHover);
		Bar.SetDraggedThumbImage(ThumbHover);
		Bar.SetThickness(10.0f);
		Scroll->SetWidgetBarStyle(Bar);
		Scroll->SetScrollbarThickness(FVector2D(10.0f, 10.0f));
		Scroll->SetScrollbarPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
	}
}
