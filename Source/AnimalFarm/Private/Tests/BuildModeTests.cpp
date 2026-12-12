#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BuildModeComponent.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemDataAsset.h"
#include "UI/BuildModeWidget.h"

namespace BuildModeTests
{
	UItemDataAsset* MakeItem(FName ID, EItemType Type)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.DisplayName = FText::FromName(ID);
		Item->ItemData.MaxStackSize = 1;
		Item->ItemData.ItemType = Type;
		return Item;
	}

	UBuildActionButton* FindButton(UUserWidget* Widget, EBuildAction Action, FName OptionID = NAME_None)
	{
		TArray<UWidget*> All;
		Widget->WidgetTree->GetAllWidgets(All);
		for (UWidget* Child : All)
		{
			UBuildActionButton* Button = Cast<UBuildActionButton>(Child);
			if (Button && Button->GetAction() == Action && (OptionID.IsNone() || Button->GetOptionID() == OptionID)) return Button;
		}
		return nullptr;
	}

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBuildModeFlowTest, "AnimalFarm.Build.SelectSizeConfirmCancel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBuildModeFlowTest::RunTest(const FString& Parameters)
{
	using namespace BuildModeTests;
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	Build->Inventory = Inventory;

	// Plots and the Move and Remove tools are always there.
	TestEqual(TEXT("Only plots and tools without blueprints"), Build->GetAvailableOptions().Num(), 4);
	Inventory->AddItem(MakeItem(TEXT("BarnBlueprint"), EItemType::BuildingBlueprint));
	Inventory->AddItem(MakeItem(TEXT("Hoe"), EItemType::Tool));
	const TArray<FBuildOption> Options = Build->GetAvailableOptions();
	TestEqual(TEXT("Owned blueprint unlocks a building"), Options.Num(), 5);
	if (Options.Num() == 5)
	{
		TestEqual(TEXT("Building uses its footprint"), Options[2].Size, FIntPoint(4, 3));
		TestFalse(TEXT("Building isn't a plot"), Options[2].bIsPlot);
		TestEqual(TEXT("Tools come last"), Options[4].Tool, EBuildTool::Remove);
	}

	TestFalse(TEXT("Can't select while inactive"), Build->SelectOption(TEXT("Farmland")));
	Build->Enter();
	TestEqual(TEXT("Enter shows menu"), Build->GetState(), EBuildModeState::Selecting);
	TestFalse(TEXT("Locked building rejected"), Build->SelectOption(TEXT("SprinklerBlueprint")));
	TestTrue(TEXT("Select farmland"), Build->SelectOption(TEXT("Farmland")));
	TestEqual(TEXT("Placing"), Build->GetState(), EBuildModeState::Placing);
	TestEqual(TEXT("Plot starts at default size"), Build->GetSize(), FIntPoint(3, 3));
	TestTrue(TEXT("Resize plot"), Build->SetPlotSize(FIntPoint(5, 2)));
	TestEqual(TEXT("New size"), Build->GetSize(), FIntPoint(5, 2));
	Build->SetPlotSize(FIntPoint(0, 99));
	TestEqual(TEXT("Size clamped"), Build->GetSize(), FIntPoint(1, 12));
	TestFalse(TEXT("Unchecked spot can't be confirmed"), Build->Confirm());
	Build->SetPlacementValidity(false, FText::FromString(TEXT("Tiles are overgrown")));
	TestFalse(TEXT("Invalid spot can't be confirmed"), Build->Confirm());
	TestEqual(TEXT("Reason kept"), Build->GetInvalidReason().ToString(), FString(TEXT("Tiles are overgrown")));
	Build->SetPlacementValidity(true, FText::GetEmpty());
	Build->SetPlotSize(FIntPoint(2, 2));
	TestFalse(TEXT("Resizing needs a fresh validity check"), Build->IsPlacementValid());
	Build->SetPlacementValidity(true, FText::GetEmpty());
	TestTrue(TEXT("Valid spot confirms"), Build->Confirm());
	TestEqual(TEXT("Back to menu after placing"), Build->GetState(), EBuildModeState::Selecting);

	TestTrue(TEXT("Select barn"), Build->SelectOption(TEXT("BarnBlueprint")));
	TestFalse(TEXT("Buildings can't be resized"), Build->SetPlotSize(FIntPoint(9, 9)));
	TestEqual(TEXT("Barn keeps footprint"), Build->GetSize(), FIntPoint(4, 3));
	Build->Cancel();
	TestEqual(TEXT("Cancel returns to menu"), Build->GetState(), EBuildModeState::Selecting);
	Build->SelectOption(TEXT("AnimalPen"));
	Build->Exit();
	TestEqual(TEXT("Exit from placing"), Build->GetState(), EBuildModeState::Inactive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBuildModeToolsTest, "AnimalFarm.Build.MoveRemoveTools",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBuildModeToolsTest::RunTest(const FString& Parameters)
{
	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	Build->Inventory = NewObject<UInventoryComponent>();
	Build->Enter();

	TestTrue(TEXT("Select the Remove tool"), Build->SelectOption(TEXT("Remove")));
	TestFalse(TEXT("Tools can't be resized"), Build->SetPlotSize(FIntPoint(3, 3)));
	Build->SetPlacementValidity(true, FText::GetEmpty());
	TestTrue(TEXT("Removing confirms"), Build->Confirm());
	TestEqual(TEXT("The Remove tool stays chosen"), Build->GetState(), EBuildModeState::Placing);
	TestFalse(TEXT("The next thing needs a fresh check"), Build->IsPlacementValid());

	TestFalse(TEXT("Only the Move tool picks things up"), Build->StartCarrying(Build->FindOption(TEXT("Farmland")), FIntPoint(2, 2), FIntPoint(5, 5)));
	Build->Cancel();
	TestTrue(TEXT("Select the Move tool"), Build->SelectOption(TEXT("Move")));
	TestTrue(TEXT("Pick up farmland"), Build->StartCarrying(Build->FindOption(TEXT("Farmland")), FIntPoint(2, 3), FIntPoint(5, 5)));
	TestTrue(TEXT("Carrying"), Build->IsCarrying());
	TestEqual(TEXT("Carried from its spot"), Build->GetCarryFrom(), FIntPoint(5, 5));
	TestEqual(TEXT("Keeps its size"), Build->GetSize(), FIntPoint(2, 3));
	TestFalse(TEXT("A carried plot can't be resized"), Build->SetPlotSize(FIntPoint(4, 4)));
	TestEqual(TEXT("It's named"), Build->GetSelectedOption().DisplayName.ToString(), FString(TEXT("Farmland plot")));

	Build->SetPlacementValidity(true, FText::GetEmpty());
	TestTrue(TEXT("Set it down"), Build->Confirm());
	TestFalse(TEXT("No longer carrying"), Build->IsCarrying());
	TestEqual(TEXT("Back to the menu"), Build->GetState(), EBuildModeState::Selecting);

	TestEqual(TEXT("A blueprint not held still gets a name"), Build->FindOption(TEXT("BarnBlueprint")).DisplayName.ToString(), FString(TEXT("Barn")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBuildModeWidgetTest, "AnimalFarm.Build.Panel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBuildModeWidgetTest::RunTest(const FString& Parameters)
{
	using namespace BuildModeTests;
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	Build->Inventory = Inventory;
	Build->Enter();
	UBuildModeWidget* Widget = NewObject<UBuildModeWidget>();
	Widget->Initialize();
	Widget->SetBuildMode(Build);
	TSharedRef<SWidget> SlateWidget = Widget->TakeWidget();
	Widget->AddToRoot();

	UBuildActionButton* Farmland = FindButton(Widget, EBuildAction::Select, TEXT("Farmland"));
	if (!TestNotNull(TEXT("Plot listed"), Farmland)) { Widget->RemoveFromRoot(); return false; }
	TestNull(TEXT("Locked building not listed"), FindButton(Widget, EBuildAction::Select, TEXT("BarnBlueprint")));
	Farmland->OnClicked.Broadcast();
	TestEqual(TEXT("Click selects plot"), Build->GetState(), EBuildModeState::Placing);
	UBuildActionButton* Wider = FindButton(Widget, EBuildAction::Wider);
	if (TestNotNull(TEXT("Size controls shown for plots"), Wider)) Wider->OnClicked.Broadcast();
	TestEqual(TEXT("Width + grows plot"), Build->GetSize(), FIntPoint(4, 3));
	UBuildActionButton* Confirm = FindButton(Widget, EBuildAction::Confirm);
	if (TestNotNull(TEXT("Confirm shown"), Confirm)) TestFalse(TEXT("Confirm disabled until valid"), Confirm->GetIsEnabled());
	Build->SetPlacementValidity(true, FText::GetEmpty());
	Confirm = FindButton(Widget, EBuildAction::Confirm);
	if (TestNotNull(TEXT("Confirm rebuilt"), Confirm))
	{
		TestTrue(TEXT("Confirm enabled when valid"), Confirm->GetIsEnabled());
		Confirm->OnClicked.Broadcast();
	}
	TestEqual(TEXT("Confirm returns to menu"), Build->GetState(), EBuildModeState::Selecting);
	TestNotNull(TEXT("Menu shown again"), FindButton(Widget, EBuildAction::Select, TEXT("AnimalPen")));
	FindButton(Widget, EBuildAction::Select, TEXT("AnimalPen"))->OnClicked.Broadcast();
	UBuildActionButton* Cancel = FindButton(Widget, EBuildAction::Cancel);
	if (TestNotNull(TEXT("Cancel shown"), Cancel)) Cancel->OnClicked.Broadcast();
	TestEqual(TEXT("Cancel returns to menu"), Build->GetState(), EBuildModeState::Selecting);

	Widget->RemoveFromRoot();
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
