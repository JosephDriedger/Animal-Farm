#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/FirstDayGuideComponent.h"
#include "UI/GuidePromptWidget.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFirstDayGuideOrderTest, "AnimalFarm.Guide.Order",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFirstDayGuideOrderTest::RunTest(const FString& Parameters)
{
	UFirstDayGuideComponent* Guide = NewObject<UFirstDayGuideComponent>();
	TestFalse(TEXT("Inactive until started"), Guide->IsGuiding());
	TestFalse(TEXT("Reports ignored before start"), Guide->ReportAction(EGuideStep::ClearTile));

	Guide->Restart();
	TestTrue(TEXT("Active after start"), Guide->IsGuiding());
	TestEqual(TEXT("Starts at clearing a tile"), (uint8)Guide->GetCurrentStep(), (uint8)EGuideStep::ClearTile);
	TestFalse(TEXT("Out-of-order action ignored"), Guide->ReportAction(EGuideStep::Sell));
	TestEqual(TEXT("Still on first step"), Guide->GetStepNumber(), 1);

	const EGuideStep Loop[] = { EGuideStep::ClearTile, EGuideStep::PickUpMaterials, EGuideStep::PlacePlot, EGuideStep::BuySeeds,
		EGuideStep::Plant, EGuideStep::Water, EGuideStep::WaitForGrowth, EGuideStep::Sell };
	TestEqual(TEXT("Eight prompts"), UFirstDayGuideComponent::GetStepCount(), 8);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Loop); ++Index)
	{
		TestEqual(TEXT("Step number"), Guide->GetStepNumber(), Index + 1);
		TestFalse(TEXT("Every step has a prompt"), UFirstDayGuideComponent::GetPromptText(Loop[Index]).IsEmpty());
		TestTrue(TEXT("Current step advances"), Guide->ReportAction(Loop[Index]));
		TestFalse(TEXT("Repeating a finished step does nothing"), Guide->ReportAction(Loop[Index]));
	}
	TestFalse(TEXT("Done after selling"), Guide->IsGuiding());
	TestEqual(TEXT("Finished"), (uint8)Guide->GetCurrentStep(), (uint8)EGuideStep::Finished);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFirstDayGuideSkipTest, "AnimalFarm.Guide.Skip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFirstDayGuideSkipTest::RunTest(const FString& Parameters)
{
	UFirstDayGuideComponent* Guide = NewObject<UFirstDayGuideComponent>();
	Guide->Restart();
	Guide->ReportAction(EGuideStep::ClearTile);
	Guide->Skip();
	TestFalse(TEXT("Skip ends the prompts"), Guide->IsGuiding());
	TestFalse(TEXT("No progress after skipping"), Guide->ReportAction(EGuideStep::PickUpMaterials));
	Guide->Restart();
	TestEqual(TEXT("Restart goes back to the first step"), (uint8)Guide->GetCurrentStep(), (uint8)EGuideStep::ClearTile);
	TestFalse(TEXT("Report on a null actor is safe"), UFirstDayGuideComponent::Report(nullptr, EGuideStep::ClearTile));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFirstDayGuideRestoreTest, "AnimalFarm.Guide.Restore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFirstDayGuideRestoreTest::RunTest(const FString& Parameters)
{
	// The player begins play, which starts the prompts, before a save is put back onto it.
	UFirstDayGuideComponent* Guide = NewObject<UFirstDayGuideComponent>();
	Guide->Restart();
	Guide->RestoreStep(EGuideStep::Water);
	TestTrue(TEXT("Still guiding"), Guide->IsGuiding());
	TestEqual(TEXT("At the saved step"), (uint8)Guide->GetCurrentStep(), (uint8)EGuideStep::Water);
	TestTrue(TEXT("And it goes on from there"), Guide->ReportAction(EGuideStep::Water));

	Guide->RestoreStep(EGuideStep::Finished);
	TestFalse(TEXT("Finished prompts stay finished"), Guide->IsGuiding());
	Guide->RestoreStep(static_cast<EGuideStep>(200));
	TestEqual(TEXT("A step this game doesn't know counts as finished"), (uint8)Guide->GetCurrentStep(), (uint8)EGuideStep::Finished);
	Guide->RestoreStep(EGuideStep::Plant);
	TestTrue(TEXT("Loading an earlier save brings them back"), Guide->IsGuiding());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFirstDayGuideSeedsTest, "AnimalFarm.Guide.StartingSeeds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFirstDayGuideSeedsTest::RunTest(const FString& Parameters)
{
	UWorld::InitializationValues Values;
	Values.AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

	AActor* Player = World->SpawnActor<AActor>();
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Player);
	Inventory->RegisterComponent();
	UFirstDayGuideComponent* Guide = NewObject<UFirstDayGuideComponent>(Player);
	Guide->bShowOnStart = false;
	Guide->RegisterComponent();

	UItemDataAsset* Seed = NewObject<UItemDataAsset>();
	Seed->ItemData.ItemID = TEXT("WheatSeed");
	Seed->ItemData.ItemType = EItemType::Seed;
	Seed->ItemData.MaxStackSize = 10;
	Inventory->AddItems(Seed, 3);

	Guide->Restart();
	Guide->ReportAction(EGuideStep::ClearTile);
	Guide->ReportAction(EGuideStep::PickUpMaterials);
	Guide->ReportAction(EGuideStep::PlacePlot);
	TestEqual(TEXT("Holding seeds skips the shop prompt"), (uint8)Guide->GetCurrentStep(), (uint8)EGuideStep::Plant);

	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuidePromptWidgetTest, "AnimalFarm.Guide.Banner",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGuidePromptWidgetTest::RunTest(const FString& Parameters)
{
	UGuidePromptWidget* Widget = NewObject<UGuidePromptWidget>();
	Widget->Initialize();
	TSharedRef<SWidget> SlateWidget = Widget->TakeWidget();
	Widget->ShowStep(EGuideStep::PlacePlot);
	TestEqual(TEXT("Step counter"), Widget->GetHeading().ToString(), FString(TEXT("First day · Step 3 of 8")));
	TestTrue(TEXT("Mentions build mode key"), Widget->GetPrompt().ToString().Contains(TEXT("Press B")));
	Widget->ShowStep(EGuideStep::Finished);
	TestEqual(TEXT("Closing heading"), Widget->GetHeading().ToString(), FString(TEXT("First Day Complete")));
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
