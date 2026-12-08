#include "Components/NeedIndicatorComponent.h"

#include "UI/NeedIndicatorWidget.h"

UNeedIndicatorComponent::UNeedIndicatorComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawAtDesiredSize(true);
	SetWidgetClass(UNeedIndicatorWidget::StaticClass());
	SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	CanCharacterStepUpOn = ECB_No;
}

void UNeedIndicatorComponent::BeginPlay()
{
	Super::BeginPlay();
	Refresh();
}

UNeedIndicatorWidget* UNeedIndicatorComponent::GetIndicatorWidget() const
{
	return Cast<UNeedIndicatorWidget>(GetUserWidgetObject());
}

void UNeedIndicatorComponent::SetNeeds(bool bInNeedsWater, bool bInNeedsFood)
{
	const bool bWater = bInNeedsWater && bTracksWater;
	const bool bWasWater = NeedsWater();
	const bool bWasFood = NeedsFood();
	const bool bFood = bInNeedsFood && bTracksFood;
	if (bWater == bWasWater && bFood == bWasFood) return;
	bNeedsWater = bWater;
	bNeedsFood = bFood;
	Refresh();
	OnNeedsChanged.Broadcast(NeedsWater(), NeedsFood());
}

void UNeedIndicatorComponent::SetProductReady(bool bInReady, const FText& InProductName)
{
	if (bProductReady == bInReady && ProductName.EqualTo(InProductName)) return;
	bProductReady = bInReady;
	ProductName = InProductName;
	Refresh();
}

void UNeedIndicatorComponent::Refresh()
{
	if (UNeedIndicatorWidget* Badge = GetIndicatorWidget())
	{
		Badge->ShowNeeds(NeedsWater(), NeedsFood());
		Badge->ShowReady(bProductReady, ProductName);
	}
	SetVisibility(bProductReady || !(bHideWhenCaredFor && IsCaredFor()));
}
