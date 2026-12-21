#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Character/FarmTargeting.h"
#include "Character/PlayerCharacter.h"
#include "Components/FarmProgressComponent.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputTriggers.h"
#include "Input/FarmInputConfig.h"
#include "Interactable/FarmToolTarget.h"
#include "Tilemap/TileGrid.h"

// Input (#10), movement (#9), camera (#13), interaction targeting (#11) and tool dispatch
// (#12). The geometry is checked through FarmTargeting, the bindings through the config, and
// the pawn in a bare game world that never begins play, so no level or controller is needed.

namespace PlayerCoreTests
{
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
	};

	UItemDataAsset* MakeItem(FName ID, EItemType Type)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.ItemType = Type;
		Item->ItemData.MaxStackSize = 10;
		return Item;
	}

	bool IsGamepadKey(const FKey& Key) { return Key.IsGamepadKey(); }

	const FEnhancedActionKeyMapping* FindMapping(const UFarmInputConfig& Config, const UInputAction* Action, const FKey& Key)
	{
		return Config.Context->GetMappings().FindByPredicate([Action, &Key](const FEnhancedActionKeyMapping& Mapping)
		{
			return Mapping.Action == Action && Mapping.Key == Key;
		});
	}

	// True if Mapping only fires while ChordAction (a held key) is down.
	bool IsChordedOn(const FEnhancedActionKeyMapping* Mapping, const UInputAction* ChordAction)
	{
		return Mapping && Mapping->Triggers.ContainsByPredicate([ChordAction](const UInputTrigger* Trigger)
		{
			const UInputTriggerChordAction* Chord = Cast<UInputTriggerChordAction>(Trigger);
			return Chord && Chord->ChordAction == ChordAction;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmInputBindingsTest, "AnimalFarm.Player.InputBindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmInputBindingsTest::RunTest(const FString& Parameters)
{
	using namespace PlayerCoreTests;
	UFarmInputConfig* Config = UFarmInputConfig::Create(GetTransientPackage());
	TestNotNull(TEXT("A mapping context is built"), Config->Context.Get());

	// Every action works on both a keyboard and mouse and a gamepad. The hotbar's step buttons are
	// the shoulders; with a mouse, the wheel steps instead (checked below).
	TArray<UInputAction*> Actions = Config->ButtonActions();
	Actions.Remove(Config->HotbarNext.Get());
	Actions.Remove(Config->HotbarPrevious.Get());
	Actions.Add(Config->Move);
	Actions.Add(Config->Zoom);
	for (const UInputAction* Action : Actions)
	{
		TestNotNull(TEXT("Every action exists"), Action);
		if (!Action) continue;
		const TArray<FKey> Keys = Config->KeysFor(Action);
		TestTrue(FString::Printf(TEXT("%s has a keyboard or mouse key"), *Action->GetName()),
			Keys.ContainsByPredicate([](const FKey& Key) { return !IsGamepadKey(Key); }));
		TestTrue(FString::Printf(TEXT("%s has a gamepad key"), *Action->GetName()),
			Keys.ContainsByPredicate([](const FKey& Key) { return IsGamepadKey(Key); }));
	}

	// The issue's list: move, interact, use tool, open inventory, build mode, pause.
	TestTrue(TEXT("E interacts"), Config->KeysFor(Config->Interact).Contains(EKeys::E));
	TestTrue(TEXT("Left click uses the tool"), Config->KeysFor(Config->UseTool).Contains(EKeys::LeftMouseButton));
	TestTrue(TEXT("I opens the inventory"), Config->KeysFor(Config->Inventory).Contains(EKeys::I));
	TestTrue(TEXT("B opens build mode, as the guide says"), Config->KeysFor(Config->BuildMode).Contains(EKeys::B));
	TestTrue(TEXT("Esc pauses"), Config->KeysFor(Config->Pause).Contains(EKeys::Escape));
	TestTrue(TEXT("W moves"), Config->KeysFor(Config->Move).Contains(EKeys::W));
	TestTrue(TEXT("The left stick moves"), Config->KeysFor(Config->Move).Contains(EKeys::Gamepad_Left2D));

	// The hotbar: 1 to 8 pick a slot, the mouse wheel and the shoulders step through it.
	TestEqual(TEXT("One key per hotbar slot"), Config->HotbarSlots.Num(), UInventoryComponent::HotbarSize);
	if (Config->HotbarSlots.Num() > 0) TestTrue(TEXT("1 picks the first slot"), Config->KeysFor(Config->HotbarSlots[0]).Contains(EKeys::One));
	TestTrue(TEXT("The right shoulder steps on"), Config->KeysFor(Config->HotbarNext).Contains(EKeys::Gamepad_RightShoulder));
	TestTrue(TEXT("The left shoulder steps back"), Config->KeysFor(Config->HotbarPrevious).Contains(EKeys::Gamepad_LeftShoulder));
	const FEnhancedActionKeyMapping* HotbarWheel = FindMapping(*Config, Config->HotbarScroll, EKeys::MouseWheelAxis);
	TestNotNull(TEXT("The mouse wheel steps through the hotbar"), HotbarWheel);
	TestFalse(TEXT("The wheel steps without Ctrl"), IsChordedOn(HotbarWheel, Config->ZoomModifier));

	// Ctrl and the wheel zoom. With the chord on the zoom mapping, Enhanced Input blocks every
	// other mapping of the wheel while Ctrl is held, so the hotbar stays put.
	TestTrue(TEXT("Ctrl is the zoom modifier"), Config->KeysFor(Config->ZoomModifier).Contains(EKeys::LeftControl));
	TestTrue(TEXT("The wheel zooms only with Ctrl"),
		IsChordedOn(FindMapping(*Config, Config->Zoom, EKeys::MouseWheelAxis), Config->ZoomModifier));
	TestFalse(TEXT("The right stick zooms without Ctrl"),
		IsChordedOn(FindMapping(*Config, Config->Zoom, EKeys::Gamepad_RightY), Config->ZoomModifier));

	// No key may fire two different buttons.
	TMap<FKey, const UInputAction*> Owner;
	TArray<UInputAction*> AllButtons = Config->ButtonActions();
	AllButtons.Add(Config->ZoomModifier);
	for (UInputAction* Slot : Config->HotbarSlots) AllButtons.Add(Slot);
	for (const UInputAction* Action : AllButtons)
	{
		for (const FKey& Key : Config->KeysFor(Action))
		{
			if (const UInputAction** Existing = Owner.Find(Key))
			{
				AddError(FString::Printf(TEXT("%s is bound to both %s and %s"), *Key.ToString(),
					*(*Existing)->GetName(), *Action->GetName()));
			}
			Owner.Add(Key, Action);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmHotbarWheelTest, "AnimalFarm.Player.HotbarWheel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmHotbarWheelTest::RunTest(const FString& Parameters)
{
	using namespace PlayerCoreTests;
	FWorldScope Scope;
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APlayerCharacter* Player = Scope.World->SpawnActor<APlayerCharacter>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The player spawns"), Player)) return false;
	UInventoryComponent* Inventory = Player->InventoryComponent;
	if (!TestNotNull(TEXT("The player has an inventory"), Inventory)) return false;

	// Three items in the first three hotbar slots, the first one held.
	Inventory->AddItem(MakeItem(TEXT("Hoe"), EItemType::Tool));
	Inventory->AddItem(MakeItem(TEXT("Can"), EItemType::Tool));
	Inventory->AddItems(MakeItem(TEXT("Seeds"), EItemType::Seed), 5);
	Inventory->SelectSlot(0);

	// A notch is 1 on the wheel axis: down (negative) is the next item, up the previous.
	Player->ScrollHotbar(-1.0f);
	TestEqual(TEXT("A notch down holds the next item"), Inventory->GetSelectedSlot(), 1);
	Player->ScrollHotbar(1.0f);
	TestEqual(TEXT("A notch up goes back"), Inventory->GetSelectedSlot(), 0);
	Player->ScrollHotbar(-2.0f);
	TestEqual(TEXT("Two notches in one frame step twice"), Inventory->GetSelectedSlot(), 2);
	Player->ScrollHotbar(-1.0f);
	TestEqual(TEXT("Past the last item wraps to the first"), Inventory->GetSelectedSlot(), 0);
	Player->ScrollHotbar(1.0f);
	TestEqual(TEXT("Before the first item wraps to the last"), Inventory->GetSelectedSlot(), 2);

	// A touchpad sends small amounts: they add up to a step.
	for (int32 Tick = 0; Tick < 9; ++Tick) Player->ScrollHotbar(0.1f);
	TestEqual(TEXT("Most of a notch does nothing yet"), Inventory->GetSelectedSlot(), 2);
	Player->ScrollHotbar(0.1f);
	TestEqual(TEXT("Ten tenths make one step"), Inventory->GetSelectedSlot(), 1);

	// Turning back drops what was left over: 0.6 up and then 1 down is one step down, not 0.4.
	Player->ScrollHotbar(0.6f);
	Player->ScrollHotbar(-1.0f);
	TestEqual(TEXT("Turning back starts the count again"), Inventory->GetSelectedSlot(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmMovementTest, "AnimalFarm.Player.Movement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmMovementTest::RunTest(const FString& Parameters)
{
	using FarmTargeting::MoveDirection;
	TestTrue(TEXT("Forward under an unturned camera is +X"),
		MoveDirection(FVector2D(0.0f, 1.0f), 0.0f).Equals(FVector(1.0f, 0.0f, 0.0f), 0.001f));
	TestTrue(TEXT("Right under an unturned camera is +Y"),
		MoveDirection(FVector2D(1.0f, 0.0f), 0.0f).Equals(FVector(0.0f, 1.0f, 0.0f), 0.001f));
	TestTrue(TEXT("Forward follows the camera's yaw"),
		MoveDirection(FVector2D(0.0f, 1.0f), 90.0f).Equals(FVector(0.0f, 1.0f, 0.0f), 0.001f));
	TestTrue(TEXT("Diagonals are no faster than straight lines"),
		MoveDirection(FVector2D(1.0f, 1.0f), 0.0f).Size() <= 1.0001f);
	TestTrue(TEXT("Movement stays on the ground"), FMath::IsNearlyZero(MoveDirection(FVector2D(1.0f, 1.0f), 30.0f).Z));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmTargetPickTest, "AnimalFarm.Player.TargetPick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmTargetPickTest::RunTest(const FString& Parameters)
{
	using FarmTargeting::PickTarget;
	const FVector Origin = FVector::ZeroVector;
	const FVector Forward = FVector::ForwardVector;

	TestEqual(TEXT("Nothing to pick"), PickTarget(Origin, Forward, {}, 200.0f), INDEX_NONE);
	TestEqual(TEXT("Something behind is ignored"), PickTarget(Origin, Forward, { FVector(-150, 0, 0) }, 200.0f), INDEX_NONE);
	TestEqual(TEXT("Something out of reach is ignored"), PickTarget(Origin, Forward, { FVector(500, 0, 0) }, 200.0f), INDEX_NONE);
	TestEqual(TEXT("Something underfoot counts at any angle"), PickTarget(Origin, Forward, { FVector(-30, 0, 0) }, 200.0f), 0);
	TestEqual(TEXT("The nearer of two ahead wins"),
		PickTarget(Origin, Forward, { FVector(180, 0, 0), FVector(100, 0, 0) }, 200.0f), 1);
	TestEqual(TEXT("Straight ahead beats slightly nearer off to the side"),
		PickTarget(Origin, Forward, { FVector(70, 90, 0), FVector(130, 0, 0) }, 200.0f), 1);
	TestEqual(TEXT("Height does not matter"), PickTarget(Origin, Forward, { FVector(100, 0, 900) }, 200.0f), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmToolActionTest, "AnimalFarm.Player.ToolActions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmToolActionTest::RunTest(const FString& Parameters)
{
	using namespace PlayerCoreTests;
	using FarmTools::ActionForItem;
	TestEqual(TEXT("An empty hand harvests"), ActionForItem(nullptr), EFarmToolAction::Harvest);
	TestEqual(TEXT("The hoe clears"), ActionForItem(MakeItem(TEXT("Hoe"), EItemType::Tool)), EFarmToolAction::Clear);
	TestEqual(TEXT("The watering can waters"), ActionForItem(MakeItem(TEXT("WateringCan"), EItemType::Tool)), EFarmToolAction::Water);
	TestEqual(TEXT("Seeds plant"), ActionForItem(MakeItem(TEXT("WheatSeed"), EItemType::Seed)), EFarmToolAction::Plant);
	TestEqual(TEXT("A crate places an animal"), ActionForItem(MakeItem(TEXT("SheepCrate"), EItemType::AnimalCrate)), EFarmToolAction::PlaceAnimal);
	TestEqual(TEXT("A grown animal goes back in a pen"), ActionForItem(MakeItem(TEXT("Sheep"), EItemType::GrownAnimal)), EFarmToolAction::PlaceAnimal);
	TestEqual(TEXT("A crop feeds"), ActionForItem(MakeItem(TEXT("Wheat"), EItemType::Crop)), EFarmToolAction::Feed);
	TestEqual(TEXT("Wood does nothing"), ActionForItem(MakeItem(TEXT("Wood"), EItemType::BuildingMaterial)), EFarmToolAction::None);
	TestEqual(TEXT("An unknown tool does nothing"), ActionForItem(MakeItem(TEXT("Shovel"), EItemType::Tool)), EFarmToolAction::None);

	TestTrue(TEXT("Planting uses a seed"), FarmTools::ConsumesItem(EFarmToolAction::Plant));
	TestTrue(TEXT("Feeding uses the food"), FarmTools::ConsumesItem(EFarmToolAction::Feed));
	TestTrue(TEXT("Placing uses the crate"), FarmTools::ConsumesItem(EFarmToolAction::PlaceAnimal));
	TestFalse(TEXT("The hoe is kept"), FarmTools::ConsumesItem(EFarmToolAction::Clear));
	TestFalse(TEXT("The watering can is kept"), FarmTools::ConsumesItem(EFarmToolAction::Water));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmPlayerPawnTest, "AnimalFarm.Player.Pawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmPlayerPawnTest::RunTest(const FString& Parameters)
{
	using namespace PlayerCoreTests;
	FWorldScope Scope;
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APlayerCharacter* Player = Scope.World->SpawnActor<APlayerCharacter>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The player spawns"), Player)) return false;

	// Top-down setup.
	TestFalse(TEXT("The body does not turn with the controller"), Player->bUseControllerRotationYaw);

	// Camera zoom stays within its limits.
	Player->ZoomCamera(100.0f);
	TestEqual(TEXT("Zooming far in stops at the minimum"), Player->GetTargetZoom(), Player->MinZoom);
	Player->ZoomCamera(-100.0f);
	TestEqual(TEXT("Zooming far out stops at the maximum"), Player->GetTargetZoom(), Player->MaxZoom);

	// Camera bounds.
	const FVector Outside(9000.0f, -9000.0f, 50.0f);
	TestEqual(TEXT("Without bounds the camera follows anywhere"), Player->CameraFocusFor(Outside), Outside);
	Player->bClampCameraToBounds = true;
	Player->CameraBounds = FBox2D(FVector2D(-1000.0f, -1000.0f), FVector2D(1000.0f, 1000.0f));
	TestEqual(TEXT("With bounds the focus stays inside"), Player->CameraFocusFor(Outside), FVector(1000.0f, -1000.0f, 50.0f));

	// The hoe clears the tile in front of the player, and only that one.
	ATileGrid* Grid = Scope.World->SpawnActor<ATileGrid>(FVector(-50.0f, -50.0f, -100.0f), FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	//Grid->MaxHeight = 2;
	Player->SetTileGrid(Grid);
	// The player stands in cell (0,0) facing +X, so the tile in front is in column (1,0).
	const FIntVector Column = FarmTargeting::FacingColumn(*Grid, Player->GetActorLocation(), Player->GetActorForwardVector());
	TestEqual(TEXT("The facing column is the next cell forward"), Column, FIntVector(1, 0, 0));
	// The grid is flat: one tile per column, on the ground.
	TestNotNull(TEXT("A tile is placed in front"), Grid->PlaceTile(FIntPoint(1, 0), PlaceholderTile));
	FIntVector Top;
	TestTrue(TEXT("The column has a top tile"), FarmTargeting::TopTile(*Grid, Column, Top));
	TestEqual(TEXT("The top tile is on the ground"), Top, FIntVector(1, 0, 0));
	FIntVector Free;
	TestFalse(TEXT("A full column has no free cell"), FarmTargeting::FirstFreeCell(*Grid, Column, Free));
	// Far outside the starting grid, so the column is empty whether or not the grid was filled.
	const FIntVector EmptyColumn(1000, 0, 0);
	TestTrue(TEXT("An empty column has one"), FarmTargeting::FirstFreeCell(*Grid, EmptyColumn, Free));
	TestEqual(TEXT("It is on the ground"), Free, EmptyColumn);

	// Clearing only counts overgrown land.
	Grid->PlaceTile(FIntPoint(1, 0), OvergrownTile);
	const int32 ClearedBefore = Player->ProgressComponent->GetTilesCleared();
	TestTrue(TEXT("Overgrown land clears"), Player->ApplyTool(EFarmToolAction::Clear, nullptr, nullptr));
	// The hoe tills cleared land into a field, which counts as no extra clearing.
	TestTrue(TEXT("Cleared land tills"), Player->ApplyTool(EFarmToolAction::Clear, nullptr, nullptr));
	TestTrue(TEXT("The tilled tile is a field"), Grid->GetTile(FIntPoint(1, 0))->Type == FieldTile);
	TestFalse(TEXT("A field does not till again"), Player->ApplyTool(EFarmToolAction::Clear, nullptr, nullptr));
	TestEqual(TEXT("Only one tile counted"), Player->ProgressComponent->GetTilesCleared(), ClearedBefore + 1);
	Grid->RemovePlot(FIntPoint(1, 0));

	// Seeds with nothing to plant in do nothing and are kept.
	UItemDataAsset* Seeds = MakeItem(TEXT("WheatSeed"), EItemType::Seed);
	Player->InventoryComponent->AddItems(Seeds, 3);
	Player->InventoryComponent->SelectSlot(0);
	TestFalse(TEXT("Planting with no plot in front fails"), Player->UseTool());
	TestEqual(TEXT("No seed is used"), Player->InventoryComponent->GetQuantity(Seeds), 3);

	// A plot's tiles cannot be replaced one by one.
	TestNotNull(TEXT("A field plot is made"), Grid->CreatePlot(FIntPoint(1, 0), FIntPoint(1, 0), Field));
	TestNull(TEXT("Placing over the plot is refused"), Grid->PlaceTile(FIntPoint(1, 0), PlaceholderTile));
	TestTrue(TEXT("The plot tile keeps its type"), Grid->GetTile(FIntPoint(1, 0))->Type == FieldTile);

	// Seeds plant into the field in front, the can waters it, and a ripe crop is picked by hand.
	TestTrue(TEXT("Seeds plant in the field"), Player->UseTool());
	TestEqual(TEXT("One seed is used"), Player->InventoryComponent->GetQuantity(Seeds), 2);
	TestTrue(TEXT("The crop is wheat"), Grid->GetTile(FIntPoint(1, 0))->PlantType == Wheat);
	TestFalse(TEXT("A planted tile takes no more seeds"), Player->UseTool());
	TestEqual(TEXT("No extra seed is used"), Player->InventoryComponent->GetQuantity(Seeds), 2);
	TestTrue(TEXT("The can waters the crop"), Player->ApplyTool(EFarmToolAction::Water, nullptr, nullptr));
	TestTrue(TEXT("The crop is watered"), Grid->GetTile(FIntPoint(1, 0))->bWatered);
	TestFalse(TEXT("An unripe crop cannot be picked"), Player->ApplyTool(EFarmToolAction::Harvest, nullptr, nullptr));
	if (TestNotNull(TEXT("The player has the item catalog"), Player->ItemCatalog.Get()))
	{
		UItemDataAsset* WheatItem = Player->ItemCatalog->FindItem(TEXT("Wheat"));
		const int32 WheatBefore = WheatItem ? Player->InventoryComponent->GetQuantity(WheatItem) : 0;
		Grid->GetTile(FIntPoint(1, 0))->Growth = 1.0f;
		TestTrue(TEXT("A ripe crop is picked"), Player->ApplyTool(EFarmToolAction::Harvest, nullptr, nullptr));
		TestTrue(TEXT("The tile is empty again"), Grid->GetTile(FIntPoint(1, 0))->PlantType == NoPlant);
		if (TestNotNull(TEXT("The catalog has wheat"), WheatItem))
		{
			TestEqual(TEXT("The wheat goes in the bag"), Player->InventoryComponent->GetQuantity(WheatItem), WheatBefore + 1);
		}
	}
	TestFalse(TEXT("Feeding nothing fails"), Player->ApplyTool(EFarmToolAction::Feed, Seeds, nullptr));
	TestFalse(TEXT("No action does nothing"), Player->ApplyTool(EFarmToolAction::None, nullptr, nullptr));

	Player->Destroy();
	Grid->Destroy();
	return true;
}

#endif
