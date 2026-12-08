#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/NeedIndicatorComponent.h"
#include "UI/NeedIndicatorWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeedIndicatorStateTest, "AnimalFarm.Needs.State",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNeedIndicatorStateTest::RunTest(const FString& Parameters)
{
	UNeedIndicatorComponent* Crop = NewObject<UNeedIndicatorComponent>();
	TestTrue(TEXT("Uses the native badge widget"), Crop->GetWidgetClass() == UNeedIndicatorWidget::StaticClass());
	TestTrue(TEXT("New crop needs water"), Crop->NeedsWater());
	TestFalse(TEXT("Crops don't track food"), Crop->NeedsFood());
	Crop->SetNeedsWater(false);
	TestTrue(TEXT("Watered crop is cared for"), Crop->IsCaredFor());
	Crop->SetNeedsFood(true);
	TestTrue(TEXT("Untracked need ignored"), Crop->IsCaredFor());
	Crop->SetNeedsWater(true);
	TestFalse(TEXT("Needs water again next day"), Crop->IsCaredFor());

	UNeedIndicatorComponent* Animal = NewObject<UNeedIndicatorComponent>();
	Animal->bTracksWater = false;
	Animal->bTracksFood = true;
	TestTrue(TEXT("New animal needs food"), Animal->NeedsFood());
	TestFalse(TEXT("Animals don't track water"), Animal->NeedsWater());
	Animal->SetNeeds(true, false);
	TestTrue(TEXT("Fed animal is cared for"), Animal->IsCaredFor());

	UNeedIndicatorComponent* Both = NewObject<UNeedIndicatorComponent>();
	Both->bTracksFood = true;
	Both->bHideWhenCaredFor = true;
	Both->SetNeeds(false, false);
	TestFalse(TEXT("Hidden once cared for"), Both->IsVisible());
	Both->SetNeedsFood(true);
	TestTrue(TEXT("Shown again when a need returns"), Both->IsVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeedIndicatorWidgetTest, "AnimalFarm.Needs.Badge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNeedIndicatorWidgetTest::RunTest(const FString& Parameters)
{
	UNeedIndicatorWidget* Widget = NewObject<UNeedIndicatorWidget>();
	Widget->Initialize();
	TSharedRef<SWidget> SlateWidget = Widget->TakeWidget();
	Widget->ShowNeeds(true, false);
	TestEqual(TEXT("Water label"), Widget->GetLabel().ToString(), FString(TEXT("Needs Water")));
	TestEqual(TEXT("Water color"), Widget->GetBadgeColor(), UNeedIndicatorWidget::WaterColor);
	Widget->ShowNeeds(false, true);
	TestEqual(TEXT("Food label"), Widget->GetLabel().ToString(), FString(TEXT("Needs Food")));
	TestEqual(TEXT("Food color"), Widget->GetBadgeColor(), UNeedIndicatorWidget::FoodColor);
	Widget->ShowNeeds(true, true);
	TestEqual(TEXT("Both label"), Widget->GetLabel().ToString(), FString(TEXT("Needs Water + Food")));
	Widget->ShowNeeds(false, false);
	TestEqual(TEXT("Cared-for label"), Widget->GetLabel().ToString(), FString(TEXT("Cared For")));
	TestEqual(TEXT("Cared-for color"), Widget->GetBadgeColor(), UNeedIndicatorWidget::CaredForColor);

	// Something to collect shows over a need.
	Widget->ShowNeeds(false, true);
	Widget->ShowReady(true, FText::FromString(TEXT("Wool")));
	TestEqual(TEXT("Ready beats hungry"), Widget->GetLabel().ToString(), FString(TEXT("Wool Ready")));
	TestEqual(TEXT("Ready color"), Widget->GetBadgeColor(), UNeedIndicatorWidget::ReadyColor);
	Widget->ShowReady(false, FText::FromString(TEXT("Wool")));
	TestEqual(TEXT("Collected: back to the need"), Widget->GetLabel().ToString(), FString(TEXT("Needs Food")));
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
