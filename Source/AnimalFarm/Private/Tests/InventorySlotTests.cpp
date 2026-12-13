#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/InventoryComponent.h"
#include "Core/FarmSaveGame.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "UI/InventoryWidget.h"

// Arranging the inventory: moving, stacking, splitting and swapping stacks between slots, the
// hotbar shortcuts, and the layout surviving a save.

namespace InventorySlotTests
{
	struct FItems
	{
		UItemDataAsset* Seeds = nullptr;	// Stacks to 99.
		UItemDataAsset* Wood = nullptr;
		UItemDataAsset* Hoe = nullptr;	// One per slot.
	};

	bool Load(FAutomationTestBase& Test, FItems& Out)
	{
		UItemCatalog* Catalog = LoadObject<UItemCatalog>(nullptr, TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
		if (!Test.TestNotNull(TEXT("Saved catalog loads"), Catalog)) return false;
		Out.Seeds = Catalog->FindItem(TEXT("WheatSeed"));
		Out.Wood = Catalog->FindItem(TEXT("Wood"));
		Out.Hoe = Catalog->FindItem(TEXT("Hoe"));
		return Test.TestNotNull(TEXT("Seeds"), Out.Seeds) && Test.TestNotNull(TEXT("Wood"), Out.Wood) && Test.TestNotNull(TEXT("Hoe"), Out.Hoe);
	}

	UInventoryComponent* MakeInventory()
	{
		UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
		Inventory->SetCapacity(UInventoryComponent::HotbarSize * 3);
		return Inventory;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryMoveSlotTest, "AnimalFarm.Inventory.MoveSlot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryMoveSlotTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotTests;
	FItems Items;
	if (!Load(*this, Items)) return false;
	UInventoryComponent* Inventory = MakeInventory();
	TestEqual(TEXT("Twenty-four slots"), Inventory->GetCapacity(), 24);
	Inventory->AddItems(Items.Seeds, 40);	// Slot 0
	Inventory->AddItems(Items.Wood, 5);	// Slot 1
	Inventory->AddItems(Items.Hoe, 1);	// Slot 2

	TestEqual(TEXT("A whole stack moves to an empty slot"), Inventory->MoveSlot(1, 10, 5), 5);
	TestTrue(TEXT("It is there"), Inventory->GetSlot(10).Item == Items.Wood && Inventory->GetSlot(10).Quantity == 5);
	TestTrue(TEXT("And gone from where it was"), Inventory->GetSlot(1).Item == nullptr);

	TestEqual(TEXT("Part of a stack splits off"), Inventory->MoveSlot(0, 11, 15), 15);
	TestEqual(TEXT("The rest stays"), Inventory->GetSlot(0).Quantity, 25);
	TestEqual(TEXT("The split is in its own slot"), Inventory->GetSlot(11).Quantity, 15);

	TestEqual(TEXT("The same item stacks together"), Inventory->MoveSlot(11, 0, 15), 15);
	TestEqual(TEXT("All forty back in one stack"), Inventory->GetSlot(0).Quantity, 40);

	Inventory->AddItemsToSlot(5, Items.Seeds, 90);
	TestEqual(TEXT("A full stack only takes what fits"), Inventory->MoveSlot(0, 5, 40), 9);
	TestEqual(TEXT("It tops out at 99"), Inventory->GetSlot(5).Quantity, 99);
	TestEqual(TEXT("The rest stays behind"), Inventory->GetSlot(0).Quantity, 31);

	TestEqual(TEXT("A whole stack onto another item swaps them"), Inventory->MoveSlot(2, 10, 1), 1);
	TestTrue(TEXT("The hoe is where the wood was"), Inventory->GetSlot(10).Item == Items.Hoe);
	TestTrue(TEXT("The wood is where the hoe was"), Inventory->GetSlot(2).Item == Items.Wood && Inventory->GetSlot(2).Quantity == 5);
	TestEqual(TEXT("Part of a stack can't swap"), Inventory->MoveSlot(0, 2, 10), 0);
	TestEqual(TEXT("Nothing moved"), Inventory->GetSlot(0).Quantity, 31);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryHeldFollowsTest, "AnimalFarm.Inventory.HeldItemFollows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryHeldFollowsTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotTests;
	FItems Items;
	if (!Load(*this, Items)) return false;
	UInventoryComponent* Inventory = MakeInventory();
	Inventory->AddItems(Items.Hoe, 1);	// Slot 0
	Inventory->AddItems(Items.Wood, 5);	// Slot 1
	Inventory->SelectSlot(0);

	Inventory->MoveSlot(0, 3, 1);
	TestEqual(TEXT("The hoe stays in hand when it moves"), Inventory->GetSelectedSlot(), 3);
	TestTrue(TEXT("Still holding the hoe"), Inventory->GetHeldItem() == Items.Hoe);

	Inventory->MoveSlot(1, 3, 5);
	TestEqual(TEXT("Swapped away, the hand follows the hoe"), Inventory->GetSelectedSlot(), 1);
	TestTrue(TEXT("Still the hoe"), Inventory->GetHeldItem() == Items.Hoe);

	TestTrue(TEXT("A number key swaps with the hotbar"), Inventory->SwapWithHotbar(1, 6));
	TestTrue(TEXT("The hoe is on slot 7"), Inventory->GetSlot(6).Item == Items.Hoe);
	TestTrue(TEXT("And still held"), Inventory->GetHeldItem() == Items.Hoe);
	TestFalse(TEXT("Only hotbar slots take number keys"), Inventory->SwapWithHotbar(1, UInventoryComponent::HotbarSize));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryQuickMoveTest, "AnimalFarm.Inventory.QuickMove",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryQuickMoveTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotTests;
	FItems Items;
	if (!Load(*this, Items)) return false;
	UInventoryComponent* Inventory = MakeInventory();
	Inventory->AddItems(Items.Wood, 5);	// Slot 0, on the hotbar
	Inventory->AddItemsToSlot(12, Items.Wood, 10);

	TestEqual(TEXT("Shift-click sends a hotbar stack to the bag"), Inventory->QuickMove(0), 5);
	TestEqual(TEXT("It tops up the wood already there"), Inventory->GetSlot(12).Quantity, 15);
	TestTrue(TEXT("The hotbar slot is free"), Inventory->GetSlot(0).Item == nullptr);

	TestEqual(TEXT("And from the bag to the hotbar"), Inventory->QuickMove(12), 15);
	TestTrue(TEXT("Into the first free hotbar slot"), Inventory->GetSlot(0).Item == Items.Wood && Inventory->GetSlot(0).Quantity == 15);

	for (int32 Slot = 1; Slot < UInventoryComponent::HotbarSize; ++Slot) Inventory->AddItemsToSlot(Slot, Items.Hoe, 1);
	Inventory->AddItemsToSlot(20, Items.Seeds, 3);
	TestEqual(TEXT("A full hotbar takes nothing"), Inventory->QuickMove(20), 0);
	TestEqual(TEXT("The seeds stay put"), Inventory->GetSlot(20).Quantity, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCarryTest, "AnimalFarm.Inventory.PickUpAndPutDown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryCarryTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotTests;
	FItems Items;
	if (!Load(*this, Items)) return false;
	UInventoryComponent* Inventory = MakeInventory();
	Inventory->AddItems(Items.Seeds, 9);	// Slot 0
	Inventory->AddItems(Items.Hoe, 1);	// Slot 1
	UInventoryWidget* Panel = NewObject<UInventoryWidget>();
	Panel->Initialize();
	Panel->SetInventory(Inventory);
	Panel->TakeWidget();

	Panel->ClickSlot(0, true, false);
	TestEqual(TEXT("Right-click picks up the bigger half"), Panel->GetCarryQuantity(), 5);
	TestEqual(TEXT("Nothing has left the slot yet"), Inventory->GetSlot(0).Quantity, 9);
	Panel->ClickSlot(10, true, false);
	TestEqual(TEXT("Right-click puts one down"), Inventory->GetSlot(10).Quantity, 1);
	TestEqual(TEXT("Four still carried"), Panel->GetCarryQuantity(), 4);
	Panel->ClickSlot(11, false, false);
	TestEqual(TEXT("Click puts the rest down"), Inventory->GetSlot(11).Quantity, 4);
	TestFalse(TEXT("Hands empty"), Panel->IsCarrying());
	TestEqual(TEXT("Four left where they started"), Inventory->GetSlot(0).Quantity, 4);

	Panel->ClickSlot(1, false, false);
	Panel->ClickSlot(0, false, false);
	TestTrue(TEXT("Putting a stack on another item swaps them"), Inventory->GetSlot(0).Item == Items.Hoe && Inventory->GetSlot(1).Item == Items.Seeds);
	TestFalse(TEXT("The swap ends the carry"), Panel->IsCarrying());

	Panel->ClickSlot(11, false, false);
	Panel->ClickSlot(11, false, false);
	TestFalse(TEXT("Clicking where it came from puts it back"), Panel->IsCarrying());
	TestEqual(TEXT("All still there"), Inventory->GetSlot(11).Quantity, 4);

	Panel->ClickSlot(11, false, false);
	Inventory->RemoveFromSlot(11, 3);
	TestEqual(TEXT("A carried stack can't be more than its slot holds"), Panel->GetCarryQuantity(), 1);
	Panel->CancelCarry();

	Panel->ClickSlot(11, false, true);
	TestTrue(TEXT("Shift-click sends it to the hotbar"), Inventory->GetSlot(11).Item == nullptr && Inventory->GetSlot(1).Quantity == 5);
	TestTrue(TEXT("A number key swaps with the hotbar"), Panel->SendToHotbar(10, 7) && Inventory->GetSlot(7).Item == Items.Seeds);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryLayoutSavedTest, "AnimalFarm.Inventory.LayoutSaved",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryLayoutSavedTest::RunTest(const FString& Parameters)
{
	using namespace InventorySlotTests;
	FItems Items;
	if (!Load(*this, Items)) return false;
	UInventoryComponent* Inventory = MakeInventory();
	Inventory->AddItemsToSlot(5, Items.Hoe, 1);
	Inventory->AddItemsToSlot(17, Items.Wood, 8);
	Inventory->AddItemsToSlot(2, Items.Seeds, 30);
	const TArray<FFarmSavedStack> Saved = UFarmSaveGame::SaveStacks(Inventory);

	UInventoryComponent* Loaded = MakeInventory();
	Loaded->AddItems(Items.Wood, 50);	// Whatever was there is replaced.
	UFarmSaveGame::LoadStacks(Loaded, Saved);
	TestTrue(TEXT("The hoe is back on hotbar slot 6"), Loaded->GetSlot(5).Item == Items.Hoe);
	TestTrue(TEXT("The wood is back in the bag"), Loaded->GetSlot(17).Item == Items.Wood && Loaded->GetSlot(17).Quantity == 8);
	TestTrue(TEXT("The seeds are back on slot 3"), Loaded->GetSlot(2).Item == Items.Seeds && Loaded->GetSlot(2).Quantity == 30);
	TestEqual(TEXT("No extra wood"), Loaded->GetQuantity(Items.Wood), 8);

	// Saves from before slots were recorded fill from the first slot.
	TArray<FFarmSavedStack> Old = Saved;
	for (FFarmSavedStack& Stack : Old) Stack.Slot = INDEX_NONE;
	UInventoryComponent* FromOld = MakeInventory();
	UFarmSaveGame::LoadStacks(FromOld, Old);
	TestTrue(TEXT("An old save starts at slot 1"), FromOld->GetSlot(0).Item != nullptr);
	TestEqual(TEXT("And keeps every item"), FromOld->GetQuantity(Items.Seeds), 30);
	return true;
}

#endif
