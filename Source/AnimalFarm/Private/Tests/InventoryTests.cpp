#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CurrencyComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Data/ItemCatalog.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Interactable/ItemPickup.h"
#include "UI/InventoryWidget.h"
#include "Slate/WidgetRenderer.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

namespace InventoryTests
{
	UItemDataAsset* MakeItem(FName ID, int32 StackLimit)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.DisplayName = FText::FromName(ID);
		Item->ItemData.MaxStackSize = StackLimit;
		return Item;
	}

	struct FWorldScope
	{
		UWorld* World;
		FWorldScope()
		{
			UWorld::InitializationValues Values;
			Values.AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		}
		~FWorldScope()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}

		UInventoryComponent* Inventory(AActor*& Owner)
		{
			Owner = World->SpawnActor<AActor>();
			UInventoryComponent* Result = NewObject<UInventoryComponent>(Owner);
			Owner->AddInstanceComponent(Result);
			Result->RegisterComponent();
			return Result;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryStackTest, "AnimalFarm.Inventory.StackingAndCapacity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryStackTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UItemDataAsset* Seeds = InventoryTests::MakeItem(TEXT("Seeds"), 10);
	UItemDataAsset* Tool = InventoryTests::MakeItem(TEXT("Tool"), 1);
	TestEqual(TEXT("Empty slots are visible before first pickup"), Inventory->GetSlots().Num(), 20);
	TestEqual(TEXT("Null rejected"), Inventory->AddItems(nullptr, 1), 0);
	TestEqual(TEXT("Zero rejected"), Inventory->AddItems(Seeds, 0), 0);
	TestEqual(TEXT("Negative rejected"), Inventory->AddItems(Seeds, -1), 0);
	TestEqual(TEXT("Invalid item rejected"), Inventory->AddItems(InventoryTests::MakeItem(NAME_None, 10), 1), 0);
	TestEqual(TEXT("Invalid stack size rejected"), Inventory->AddItems(InventoryTests::MakeItem(TEXT("Bad"), 0), 1), 0);
	TestEqual(TEXT("Split across two stacks"), Inventory->AddItems(Seeds, 13), 13);
	TestEqual(TEXT("First stack full"), Inventory->GetSlot(0).Quantity, 10);
	TestEqual(TEXT("Second stack partial"), Inventory->GetSlot(1).Quantity, 3);
	TestTrue(TEXT("Single-item wrapper stacks"), Inventory->AddItem(Seeds));
	TestEqual(TEXT("Partial stack filled first"), Inventory->GetSlot(1).Quantity, 4);
	TestEqual(TEXT("Tool occupies its own slot"), Inventory->AddItems(Tool, 1), 1);
	TestEqual(TEXT("Overflow accepted only up to available capacity"), Inventory->AddItems(Seeds, 1000), 176);
	TestEqual(TEXT("Stacked quantity"), Inventory->GetQuantity(Seeds), 190);
	TestEqual(TEXT("Legacy unit view preserved"), Inventory->GetItems().Num(), 191);
	TestFalse(TEXT("Full inventory rejects another tool"), Inventory->AddItem(Tool));
	TestTrue(TEXT("Removal creates space in a full inventory"), Inventory->RemoveItems(Seeds, 5));
	TestEqual(TEXT("Partial space usable even with all slots occupied"), Inventory->AddItems(Seeds, 9), 5);
	TestEqual(TEXT("Invalid slot is empty"), Inventory->GetSlot(-1).Quantity, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventorySelectionTest, "AnimalFarm.Inventory.RemovalAndSelection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventorySelectionTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UItemDataAsset* Seeds = InventoryTests::MakeItem(TEXT("Seeds"), 10);
	UItemDataAsset* Tool = InventoryTests::MakeItem(TEXT("Tool"), 1);
	Inventory->AddItems(Seeds, 15);
	Inventory->AddItem(Tool);
	TestEqual(TEXT("First item automatically held"), Inventory->GetSelectedSlot(), 0);
	TestTrue(TEXT("Select tool"), Inventory->SelectSlot(2));
	TestFalse(TEXT("Empty selection rejected"), Inventory->SelectSlot(5));
	TestFalse(TEXT("Invalid selection rejected"), Inventory->SelectSlot(-1));
	TestFalse(TEXT("Oversized removal is atomic"), Inventory->RemoveItems(Seeds, 16));
	TestEqual(TEXT("No partial removal"), Inventory->GetQuantity(Seeds), 15);
	TestFalse(TEXT("Zero remove rejected"), Inventory->RemoveItems(Seeds, 0));
	TestFalse(TEXT("Negative remove rejected"), Inventory->RemoveFromSlot(0, -1));
	TestFalse(TEXT("Slot removal cannot cross stacks"), Inventory->RemoveFromSlot(1, 6));
	TestTrue(TEXT("Removal spans stacks"), Inventory->RemoveItems(Seeds, 12));
	TestEqual(TEXT("Remaining units"), Inventory->GetQuantity(Seeds), 3);
	TestEqual(TEXT("Removing earlier slots does not shift selection"), Inventory->GetSelectedSlot(), 2);
	TestTrue(TEXT("Held item remains tool"), Inventory->GetHeldItem() == Tool);
	TestTrue(TEXT("Consume held unit"), Inventory->ConsumeHeldItem());
	TestNull(TEXT("Held item cleared when exhausted"), Inventory->GetHeldItem());
	TestEqual(TEXT("Selection cleared"), Inventory->GetSelectedSlot(), INDEX_NONE);
	TestFalse(TEXT("Nothing left to consume"), Inventory->ConsumeHeldItem());
	TestTrue(TEXT("Freed slot reused"), Inventory->AddItem(Tool));
	TestTrue(TEXT("Select remaining seed stack"), Inventory->SelectSlot(1));
	Inventory->ClearSelection();
	TestNull(TEXT("Clear selection retains items"), Inventory->GetHeldItem());
	TestEqual(TEXT("Clear selection quantity unchanged"), Inventory->GetQuantity(Seeds), 3);
	TestNull(TEXT("Component without world cannot drop"), Inventory->DropItem(1));
	TestEqual(TEXT("Failed drop preserves items"), Inventory->GetQuantity(Seeds), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryHotbarTest, "AnimalFarm.Inventory.Hotbar",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryHotbarTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UItemDataAsset* Hoe = InventoryTests::MakeItem(TEXT("Hoe"), 1);
	UItemDataAsset* Can = InventoryTests::MakeItem(TEXT("Can"), 1);
	UItemDataAsset* Seeds = InventoryTests::MakeItem(TEXT("Seeds"), 10);
	Inventory->AddItem(Hoe);
	Inventory->AddItem(Can);
	Inventory->AddItems(Seeds, 5);
	TestTrue(TEXT("The first item is held"), Inventory->GetHeldItem() == Hoe);

	// The number keys pick a slot; an empty one leaves the hands empty.
	TestTrue(TEXT("Slot 3 is picked"), Inventory->SelectHotbarSlot(2));
	TestTrue(TEXT("The seeds are held"), Inventory->GetHeldItem() == Seeds);
	TestTrue(TEXT("An empty slot is picked"), Inventory->SelectHotbarSlot(5));
	TestNull(TEXT("Nothing is held"), Inventory->GetHeldItem());
	TestFalse(TEXT("Past the hotbar is refused"), Inventory->SelectHotbarSlot(UInventoryComponent::HotbarSize));
	TestFalse(TEXT("A negative slot is refused"), Inventory->SelectHotbarSlot(-1));

	// Stepping skips empty slots and wraps around.
	TestTrue(TEXT("Next from empty hands"), Inventory->CycleHotbar(1));
	TestEqual(TEXT("Goes to the first filled slot"), Inventory->GetSelectedSlot(), 0);
	Inventory->CycleHotbar(1);
	TestEqual(TEXT("Then the second"), Inventory->GetSelectedSlot(), 1);
	Inventory->CycleHotbar(1);
	Inventory->CycleHotbar(1);
	TestEqual(TEXT("Wraps past the empty slots to the start"), Inventory->GetSelectedSlot(), 0);
	Inventory->CycleHotbar(-1);
	TestEqual(TEXT("Back wraps to the last filled slot"), Inventory->GetSelectedSlot(), 2);

	UInventoryComponent* Empty = NewObject<UInventoryComponent>();
	TestFalse(TEXT("An empty hotbar has nothing to step to"), Empty->CycleHotbar(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryPickupTest, "AnimalFarm.Inventory.DropAndPickup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryPickupTest::RunTest(const FString& Parameters)
{
	InventoryTests::FWorldScope Scope;
	AActor* Owner;
	UInventoryComponent* Inventory = Scope.Inventory(Owner);
	UItemDataAsset* Seeds = InventoryTests::MakeItem(TEXT("Seeds"), 10);
	Inventory->AddItems(Seeds, 15);
	TestNull(TEXT("Too many cannot be dropped from one stack"), Inventory->DropItem(1, 6));
	AItemPickup* Pickup = Inventory->DropItem(0, 4);
	if (!TestNotNull(TEXT("Drop creates pickup"), Pickup)) return false;
	TestTrue(TEXT("Pickup retains definition"), Pickup->Item == Seeds);
	TestEqual(TEXT("Pickup retains quantity"), Pickup->Quantity, 4);
	TestEqual(TEXT("Dropped units removed"), Inventory->GetQuantity(Seeds), 11);
	Pickup->Interact(Owner, nullptr);
	TestEqual(TEXT("Pickup recovers units"), Inventory->GetQuantity(Seeds), 15);
	TestTrue(TEXT("Empty pickup destroyed"), Pickup->IsActorBeingDestroyed());
	Pickup->Interact(Owner, nullptr);
	TestEqual(TEXT("Repeated interaction cannot duplicate"), Inventory->GetQuantity(Seeds), 15);
	Inventory->AddItems(Seeds, 1000);
	AItemPickup* Overflow = Scope.World->SpawnActor<AItemPickup>(FVector(500, 0, 0), FRotator::ZeroRotator);
	Overflow->Item = Seeds;
	Overflow->Quantity = 8;
	Overflow->Interact(Owner, nullptr);
	TestEqual(TEXT("Full inventory retains pickup"), Overflow->Quantity, 8);
	Inventory->RemoveItems(Seeds, 3);
	Overflow->Interact(Owner, nullptr);
	TestEqual(TEXT("Partial pickup retains remainder"), Overflow->Quantity, 5);
	TestEqual(TEXT("Inventory filled exactly"), Inventory->GetQuantity(Seeds), 200);
	Overflow->Interact(nullptr, nullptr);
	TestEqual(TEXT("Invalid interactor has no effect"), Overflow->Quantity, 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCatalogTest, "AnimalFarm.Inventory.CatalogAndView",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryCatalogTest::RunTest(const FString& Parameters)
{
	UItemCatalog* Catalog = LoadObject<UItemCatalog>(nullptr, TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (!TestNotNull(TEXT("Saved catalog loads"), Catalog)) return false;
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UItemDataAsset* Seeds = Catalog->FindItem(TEXT("WheatSeed"));
	UItemDataAsset* Tool = Catalog->FindItem(TEXT("Hoe"));
	TestEqual(TEXT("Uses catalog stack size"), Inventory->AddItems(Seeds, 120), 120);
	TestEqual(TEXT("Seed stack limit from table"), Inventory->GetSlot(0).Quantity, 99);
	Inventory->AddItems(Tool, 2);
	TestEqual(TEXT("Tools stay unstacked"), Inventory->GetSlot(2).Quantity, 1);
	TestEqual(TEXT("Second tool uses new slot"), Inventory->GetSlot(3).Quantity, 1);
	UInventoryWidget* Widget = NewObject<UInventoryWidget>();
	Widget->Initialize();
	Widget->SetInventory(Inventory);
	TSharedRef<SWidget> SlateWidget = Widget->TakeWidget();
	TArray<UWidget*> Widgets;
	Widget->WidgetTree->GetAllWidgets(Widgets);
	int32 ButtonCount = 0;
	UInventorySlotButton* ToolButton = nullptr;
	for (UWidget* Child : Widgets)
	{
		if (UInventorySlotButton* Button = Cast<UInventorySlotButton>(Child))
		{
			if (Button->GetIndex() == 2) ToolButton = Button;
			++ButtonCount;
		}
	}
	TestEqual(TEXT("View renders every inventory slot"), ButtonCount, Inventory->GetCapacity());
	if (TestNotNull(TEXT("Tool has a selectable slot"), ToolButton))
	{
		ToolButton->OnClicked.Broadcast();
		TestEqual(TEXT("Click picks up the displayed stack"), Widget->GetCarrySlot(), 2);
		Widget->CancelCarry();
		TestTrue(TEXT("A hotbar number holds the item"), Inventory->SelectHotbarSlot(2) && Inventory->GetHeldItem() == Tool);
	}
	// Optional render check: omit -nullrhi and add -InventoryScreenshot.
	if (FParse::Param(FCommandLine::Get(), TEXT("InventoryScreenshot")))
	{
		FWidgetRenderer Renderer(true);
		UTextureRenderTarget2D* Target = Renderer.DrawWidget(SlateWidget, FVector2D(800, 560));
		const FString Path = FPaths::ProjectSavedDir() / TEXT("Automation/InventoryWidget.png");
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		TUniquePtr<FArchive> Writer(IFileManager::Get().CreateFileWriter(*Path));
		TestTrue(TEXT("Inventory render exported"), Target && Writer && FImageUtils::ExportRenderTarget2DAsPNG(Target, *Writer));
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryMoneyPickupTest, "AnimalFarm.Inventory.MoneyPickup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryMoneyPickupTest::RunTest(const FString& Parameters)
{
	InventoryTests::FWorldScope Scope;
	AActor* Owner;
	UInventoryComponent* Inventory = Scope.Inventory(Owner);
	UCurrencyComponent* Wallet = NewObject<UCurrencyComponent>(Owner);
	Owner->AddInstanceComponent(Wallet);
	Wallet->RegisterComponent();
	const int32 StartMoney = Wallet->GetMoney();
	UItemDataAsset* Seeds = InventoryTests::MakeItem(TEXT("Seeds"), 10);

	AItemPickup* Coins = Scope.World->SpawnActor<AItemPickup>(FVector(800, 0, 0), FRotator::ZeroRotator);
	Coins->Item = nullptr;
	Coins->MoneyValue = 25;
	TestTrue(TEXT("Money pickup collected"), Coins->Collect(Owner));
	TestEqual(TEXT("Money granted"), Wallet->GetMoney(), StartMoney + 25);
	TestTrue(TEXT("Money-only pickup destroyed"), Coins->IsActorBeingDestroyed());
	TestFalse(TEXT("Destroyed pickup cannot pay twice"), Coins->Collect(Owner));
	TestEqual(TEXT("No duplicate money"), Wallet->GetMoney(), StartMoney + 25);

	// Money is taken even when the items don't fit; the items stay in the world.
	Inventory->AddItems(InventoryTests::MakeItem(TEXT("Tool"), 1), 20);
	AItemPickup* Mixed = Scope.World->SpawnActor<AItemPickup>(FVector(900, 0, 0), FRotator::ZeroRotator);
	Mixed->Item = Seeds;
	Mixed->Quantity = 3;
	Mixed->MoneyValue = 5;
	TestTrue(TEXT("Partial collection reported"), Mixed->Collect(Owner));
	TestEqual(TEXT("Money taken"), Mixed->MoneyValue, 0);
	TestEqual(TEXT("Items remain"), Mixed->Quantity, 3);
	TestFalse(TEXT("Pickup with items left survives"), Mixed->IsActorBeingDestroyed());

	Inventory->RemoveFromSlot(0, 1);
	AItemPickup* Dropped = Inventory->DropItem(1, 1);
	if (TestNotNull(TEXT("Drop spawns pickup"), Dropped))
	{
		TestFalse(TEXT("Dropped items don't collect on contact"), Dropped->bCollectOnOverlap);
	}
	return true;
}

#endif
