#include "UI/NeedIndicatorWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

const FLinearColor UNeedIndicatorWidget::WaterColor(0.12f, 0.45f, 0.95f, 0.9f);
const FLinearColor UNeedIndicatorWidget::FoodColor(0.95f, 0.55f, 0.1f, 0.9f);
const FLinearColor UNeedIndicatorWidget::CaredForColor(0.2f, 0.7f, 0.3f, 0.9f);

TSharedRef<SWidget> UNeedIndicatorWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	Badge = WidgetTree->ConstructWidget<UBorder>();
	Badge->SetPadding(FMargin(8.0f, 3.0f));
	Badge->SetHorizontalAlignment(HAlign_Center);
	Label = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = 12;
	Label->SetFont(Font);
	Label->SetJustification(ETextJustify::Center);
	Badge->SetContent(Label);
	WidgetTree->RootWidget = Badge;
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	Apply();
	return Result;
}

void UNeedIndicatorWidget::ShowNeeds(bool bNeedsWater, bool bNeedsFood)
{
	bWater = bNeedsWater;
	bFood = bNeedsFood;
	Apply();
}

FText UNeedIndicatorWidget::GetLabel() const
{
	if (bWater && bFood) return NSLOCTEXT("Needs", "Both", "Needs water + food");
	if (bWater) return NSLOCTEXT("Needs", "Water", "Needs water");
	if (bFood) return NSLOCTEXT("Needs", "Food", "Needs food");
	return NSLOCTEXT("Needs", "CaredFor", "Cared for");
}

FLinearColor UNeedIndicatorWidget::GetBadgeColor() const
{
	if (bWater) return WaterColor;
	if (bFood) return FoodColor;
	return CaredForColor;
}

void UNeedIndicatorWidget::Apply()
{
	if (Label) Label->SetText(GetLabel());
	if (Badge) Badge->SetBrushColor(GetBadgeColor());
}
