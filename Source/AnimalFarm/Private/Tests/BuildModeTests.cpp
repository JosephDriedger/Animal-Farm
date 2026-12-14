#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BuildModeComponent.h"
#include "Components/InventoryComponent.h"
#include "Data/BuildCostData.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/DataTable.h"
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
	Build->CostTable = nullptr; // Prices are covered by AnimalFarm.Build.Costs.

	// Plots, roads and decorations, and the Move and Remove tools are always there.
	const int32 Always = 4 + Build->DecorOptions.Num();
	TestEqual(TEXT("Only plots, decorations and tools without blueprints"), Build->GetAvailableOptions().Num(), Always);
	Inventory->AddItem(MakeItem(TEXT("BarnBlueprint"), EItemType::BuildingBlueprint));
	Inventory->AddItem(MakeItem(TEXT("Hoe"), EItemType::Tool));
	const TArray<FBuildOption> Options = Build->GetAvailableOptions();
	TestEqual(TEXT("Owned blueprint unlocks a building"), Options.Num(), Always + 1);
	if (Options.Num() == Always + 1)
	{
		TestEqual(TEXT("Building uses its footprint"), Options[2].Size, FIntPoint(4, 3));
		TestFalse(TEXT("Building isn't a plot"), Options[2].bIsPlot);
		TestTrue(TEXT("Decorations follow the buildings"), Options[3].bDecoration);
		TestEqual(TEXT("Tools come last"), Options.Last().Tool, EBuildTool::Remove);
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
	TestEqual(TEXT("It's named"), Build->GetSelectedOption().DisplayName.ToString(), FString(TEXT("Farmland Plot")));

	Build->SetPlacementValidity(true, FText::GetEmpty());
	TestTrue(TEXT("Set it down"), Build->Confirm());
	TestFalse(TEXT("No longer carrying"), Build->IsCarrying());
	TestEqual(TEXT("Back to the menu"), Build->GetState(), EBuildModeState::Selecting);

	TestEqual(TEXT("A blueprint not held still gets a name"), Build->FindOption(TEXT("BarnBlueprint")).DisplayName.ToString(), FString(TEXT("Barn")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBuildCostTest, "AnimalFarm.Build.Costs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBuildCostTest::RunTest(const FString& Parameters)
{
	using namespace BuildModeTests;
	// Size scaling: per tile, per edge tile, and rounding up.
	FBuildCostRow Row;
	Row.WoodPerTile = 0.5f;
	TestEqual(TEXT("Half a wood a tile, rounded up"), Row.CostFor(FIntPoint(3, 3)).Wood, 5);
	Row = FBuildCostRow();
	Row.WoodPerEdgeTile = 1.0f;
	TestEqual(TEXT("A 4 x 4 pen has 12 fence tiles"), Row.CostFor(FIntPoint(4, 4)).Wood, 12);
	TestEqual(TEXT("A 2 x 5 pen is all fence"), Row.CostFor(FIntPoint(2, 5)).Wood, 10);
	Row = FBuildCostRow();
	Row.Wood = 20.0f;
	Row.Stone = 15.0f;
	TestEqual(TEXT("Flat price ignores size"), Row.CostFor(FIntPoint(4, 3)).Stone, 15);

	// The shipped table has a price for every option that can be built.
	UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
	TestNotNull(TEXT("DT_BuildCosts loads"), Build->CostTable.Get());
	TestNotNull(TEXT("DA_ItemCatalog loads"), Build->ItemCatalog.Get());
	for (const FName ID : { FName(TEXT("Farmland")), FName(TEXT("AnimalPen")), FName(TEXT("BarnBlueprint")), FName(TEXT("FeedTroughBlueprint")),
		FName(TEXT("SprinklerBlueprint")), FName(TEXT("FarmhandWorkstationBlueprint")) })
	{
		TestFalse(*FString::Printf(TEXT("%s has a price"), *ID.ToString()), Build->GetCostFor(ID, FIntPoint(3, 3)).IsFree());
	}
	TestTrue(TEXT("Moving is free"), Build->GetCost(Build->FindOption(TEXT("Move")), FIntPoint(3, 3)).IsFree());

	// Paying and refunding against an inventory.
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	Build->Inventory = Inventory;
	UItemDataAsset* Wood = Build->FindMaterial(TEXT("Wood"));
	TestNotNull(TEXT("Wood in the catalog"), Wood);
	if (!Wood) return false;
	const FBuildOption Farmland = Build->FindOption(TEXT("Farmland"));
	const FIntPoint Size(3, 3);
	const int32 Price = Build->GetCost(Farmland, Size).Wood;
	FText Reason;
	TestFalse(TEXT("Empty inventory can't afford farmland"), Build->CanAfford(Farmland, Size, Reason));
	TestTrue(TEXT("Says what's missing"), Reason.ToString().Contains(TEXT("wood")));
	Build->Enter();
	Build->SelectOption(TEXT("Farmland"));
	Build->SetPlotSize(Size);
	Build->SetPlacementValidity(true, FText::GetEmpty());
	TestFalse(TEXT("Can't confirm without the materials"), Build->Confirm());
	Inventory->AddItems(Wood, Price);
	TestTrue(TEXT("Affordable once the wood is there"), Build->CanAfford(Farmland, Size, Reason));
	TestTrue(TEXT("Pay"), Build->Pay(Farmland, Size));
	TestEqual(TEXT("Wood spent"), Inventory->GetQuantity(Wood), 0);
	TestFalse(TEXT("Can't pay twice"), Build->Pay(Farmland, Size));
	const FBuildCost Left = Build->Refund(TEXT("Farmland"), Size);
	TestTrue(TEXT("Refund fits"), Left.IsFree());
	TestEqual(TEXT("Wood back"), Inventory->GetQuantity(Wood), Price);
	TestEqual(TEXT("Describe"), UBuildModeComponent::DescribeCost(Build->GetCostFor(TEXT("BarnBlueprint"), FIntPoint(4, 3))).ToString(), FString(TEXT("20 wood, 15 stone")));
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
	Build->CostTable = nullptr; // Prices are covered by AnimalFarm.Build.Costs.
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
	UBuildActionButton* Pen = FindButton(Widget, EBuildAction::Select, TEXT("AnimalPen"));
	if (!TestNotNull(TEXT("Menu shown again"), Pen)) { Widget->RemoveFromRoot(); return false; }
	Pen->OnClicked.Broadcast();
	UBuildActionButton* Cancel = FindButton(Widget, EBuildAction::Cancel);
	if (TestNotNull(TEXT("Cancel shown"), Cancel)) Cancel->OnClicked.Broadcast();
	TestEqual(TEXT("Cancel returns to menu"), Build->GetState(), EBuildModeState::Selecting);

	Widget->RemoveFromRoot();
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
