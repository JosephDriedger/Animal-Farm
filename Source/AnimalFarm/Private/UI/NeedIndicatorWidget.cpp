#include "UI/NeedIndicatorWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "UI/FarmUIStyle.h"

const FLinearColor UNeedIndicatorWidget::WaterColor(0.12f, 0.45f, 0.95f, 0.9f);
const FLinearColor UNeedIndicatorWidget::FoodColor(0.95f, 0.55f, 0.1f, 0.9f);
const FLinearColor UNeedIndicatorWidget::CaredForColor(0.2f, 0.7f, 0.3f, 0.9f);
const FLinearColor UNeedIndicatorWidget::ReadyColor(0.85f, 0.65f, 0.05f, 0.95f);

TSharedRef<SWidget> UNeedIndicatorWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	Badge = WidgetTree->ConstructWidget<UBorder>();
	// White pill tinted by Apply(), with a soft dark rim so it reads against bright ground.
	Badge->SetBrush(FarmUI::Rounded(FLinearColor::White, 12.0f, FLinearColor(0.0f, 0.0f, 0.0f, 0.45f), 1.5f));
	Badge->SetPadding(FMargin(10.0f, 3.0f));
	Badge->SetHorizontalAlignment(HAlign_Center);
	Label = WidgetTree->ConstructWidget<UTextBlock>();
	FarmUI::SetFont(Label, 12.0f, true, FLinearColor::White);
	Label->SetShadowOffset(FVector2D(1.0f, 1.0f));
	Label->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f));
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

void UNeedIndicatorWidget::ShowReady(bool bInReady, const FText& InProductName)
{
	bReady = bInReady;
	ProductName = InProductName;
	Apply();
}

FText UNeedIndicatorWidget::GetLabel() const
{
	// Something to collect matters more than a need: say so first.
	if (bReady)
	{
		return ProductName.IsEmpty() ? NSLOCTEXT("Needs", "Ready", "Ready to Collect")
			: FText::Format(NSLOCTEXT("Needs", "ProductReady", "{0} Ready"), ProductName);
	}
	if (bWater && bFood) return NSLOCTEXT("Needs", "Both", "Needs Water + Food");
	if (bWater) return NSLOCTEXT("Needs", "Water", "Needs Water");
	if (bFood) return NSLOCTEXT("Needs", "Food", "Needs Food");
	return NSLOCTEXT("Needs", "CaredFor", "Cared For");
}

FLinearColor UNeedIndicatorWidget::GetBadgeColor() const
{
	if (bReady) return ReadyColor;
	if (bWater) return WaterColor;
	if (bFood) return FoodColor;
	return CaredForColor;
}

void UNeedIndicatorWidget::Apply()
{
	if (Label) Label->SetText(GetLabel());
	if (Badge) Badge->SetBrushColor(GetBadgeColor());
}
