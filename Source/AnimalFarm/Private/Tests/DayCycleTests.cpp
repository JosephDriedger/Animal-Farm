#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Buildings/FarmSprinkler.h"
#include "Buildings/FeedTrough.h"
#include "Components/StorageComponent.h"
#include "Core/FarmMenuSubsystem.h"
#include "Core/FarmSaveGame.h"
#include "Data/CropGrowthData.h"
#include "Data/ItemDataAsset.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "Tilemap/TileGrid.h"
#include "UObject/Script.h"

// The day/night cycle (#37), sprinklers and feed troughs (#33) and the end-of-day autosave
// (#41). Run in a bare game world that never begins play, stepped by hand.

namespace DayCycleTests
{
	struct FWorldScope
	{
		UWorld* World;
		FEditorScriptExecutionGuard AllowEvents;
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

	template <typename T>
	T* Spawn(UWorld* World, const FVector& Location)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<T>(T::StaticClass(), Location, FRotator::ZeroRotator, Params);
	}

	UItemDataAsset* MakeItem(FName ID, EItemType Type)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.ItemType = Type;
		Item->ItemData.MaxStackSize = 10;
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmDayClockTest, "AnimalFarm.DayCycle.Clock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmDayClockTest::RunTest(const FString& Parameters)
{
	using namespace DayCycleTests;
	TestEqual(TEXT("The sun rises at 6 AM"), UFarmDayCycleSubsystem::SunElevation(UFarmDayCycleSubsystem::SunriseHour), 0.0f, 0.01f);
	TestTrue(TEXT("It is highest at noon"), UFarmDayCycleSubsystem::SunElevation(12.0f) > UFarmDayCycleSubsystem::SunElevation(9.0f));
	TestTrue(TEXT("It is under the horizon at midnight"), UFarmDayCycleSubsystem::SunElevation(0.0f) < 0.0f);

	FWorldScope Scope;
	UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(Scope.World);
	if (!TestNotNull(TEXT("Game worlds have a day cycle"), Cycle)) return false;
	Cycle->bAutosave = false;
	TestEqual(TEXT("A farm starts on day 1"), Cycle->GetDay(), 1);
	TestEqual(TEXT("in the morning"), Cycle->GetTimeOfDay(), UFarmDayCycleSubsystem::MorningHour);
	TestFalse(TEXT("Morning is not night"), Cycle->IsNight());

	Cycle->RestoreTime(3, 13.75f);
	TestEqual(TEXT("Restoring sets the day"), Cycle->GetDay(), 3);
	TestEqual(TEXT("The clock reads in twelve-hour time"), Cycle->GetClockText().ToString(), FString(TEXT("1:40 PM")));
	Cycle->RestoreTime(3, 0.2f);
	TestEqual(TEXT("Midnight reads as twelve"), Cycle->GetClockText().ToString(), FString(TEXT("12:10 AM")));
	TestTrue(TEXT("Midnight is night"), Cycle->IsNight());

	// Half an hour of play takes the clock from 11:30 PM past midnight.
	Cycle->RestoreTime(1, 23.5f);
	Cycle->Advance(UFarmDayCycleSubsystem::GetDayLengthSeconds() / 24.0f);
	TestEqual(TEXT("Midnight starts a new day"), Cycle->GetDay(), 2);
	TestEqual(TEXT("The clock wraps round"), Cycle->GetTimeOfDay(), 0.5f, 0.01f);

	Cycle->SkipToNextMorning();
	TestEqual(TEXT("Skipping starts the next day"), Cycle->GetDay(), 3);
	TestEqual(TEXT("in the morning"), Cycle->GetTimeOfDay(), UFarmDayCycleSubsystem::MorningHour);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmNewDayAnimalsTest, "AnimalFarm.DayCycle.NewDayGrowsAnimals",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmNewDayAnimalsTest::RunTest(const FString& Parameters)
{
	using namespace DayCycleTests;
	FWorldScope Scope;
	UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(Scope.World);
	AFarmAnimal* Sheep = Spawn<AFarmAnimal>(Scope.World, FVector::ZeroVector);
	if (!TestNotNull(TEXT("The cycle exists"), Cycle) || !TestNotNull(TEXT("The sheep spawns"), Sheep)) return false;
	Cycle->bAutosave = false;

	TestTrue(TEXT("The sheep eats"), Sheep->Feed(MakeItem(TEXT("Wheat"), EItemType::Crop)));
	Cycle->SkipToNextMorning();
	TestEqual(TEXT("A new day counts the fed day"), Sheep->GetDaysFed(), 1);
	TestFalse(TEXT("and the sheep is hungry again"), Sheep->IsFedToday());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmSprinklerTest, "AnimalFarm.Automation.Sprinkler",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmSprinklerTest::RunTest(const FString& Parameters)
{
	using namespace DayCycleTests;
	FWorldScope Scope;

	// Wheat in one 20-second stage; a watering lasts 15 seconds.
	UDataTable* Table = NewObject<UDataTable>();
	Table->RowStruct = FCropGrowthRow::StaticStruct();
	FCropGrowthRow Row;
	Row.StageSeconds = { 20.0f };
	Row.WaterSeconds = 15.0f;
	Table->AddRow(TEXT("Wheat"), Row);

	ATileGrid* Grid = Spawn<ATileGrid>(Scope.World, FVector::ZeroVector);
	if (!TestNotNull(TEXT("The grid spawns"), Grid)) return false;
	Grid->CropGrowthTable = Table;
	const FIntPoint Near(1, 0);
	const FIntPoint Far(6, 0);
	for (const FIntPoint& Cell : { Near, Far })
	{
		Grid->PlaceTile(Cell, PlaceholderTile);
		Grid->CreatePlot(Cell, Cell, Field);
		Grid->PlantAt(Cell, Wheat);
	}

	AFarmSprinkler* Sprinkler = Spawn<AFarmSprinkler>(Scope.World, Grid->GridToWorldPosition(FIntPoint(0, 0)));
	if (!TestNotNull(TEXT("The sprinkler spawns"), Sprinkler)) return false;
	Sprinkler->Grid = Grid;

	TestEqual(TEXT("It waters the dry crop in range"), Sprinkler->WaterCropsInRange(), 1);
	TestTrue(TEXT("The near crop has water"), Grid->GetTile(Near)->WaterRemaining > 0.0f);
	TestEqual(TEXT("The far crop is out of range"), Grid->GetTile(Far)->WaterRemaining, 0.0f);
	TestFalse(TEXT("Out of range"), Sprinkler->IsInRange(Far));
	TestEqual(TEXT("A watered crop is left alone"), Sprinkler->WaterCropsInRange(), 0);

	Grid->UpdateTiles(13.0f);
	TestEqual(TEXT("A crop about to dry out is topped up"), Sprinkler->WaterCropsInRange(), 1);
	TestEqual(TEXT("back to a full watering"), Grid->GetTile(Near)->WaterRemaining, 15.0f);

	Grid->UpdateTiles(14.0f);
	Sprinkler->WaterCropsInRange();
	Grid->UpdateTiles(14.0f);
	TestTrue(TEXT("Kept watered, the crop ripens"), Grid->IsCropRipe(Near));
	TestEqual(TEXT("A ripe crop takes no more water"), Sprinkler->WaterCropsInRange(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmFeedTroughTest, "AnimalFarm.Automation.FeedTrough",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmFeedTroughTest::RunTest(const FString& Parameters)
{
	using namespace DayCycleTests;
	FWorldScope Scope;
	AAnimalPen* Pen = Spawn<AAnimalPen>(Scope.World, FVector::ZeroVector);
	AFarmAnimal* Sheep = Spawn<AFarmAnimal>(Scope.World, FVector::ZeroVector);
	AFarmAnimal* Lamb = Spawn<AFarmAnimal>(Scope.World, FVector(50.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The pen spawns"), Pen) || !TestNotNull(TEXT("The sheep spawn"), Sheep) || !Lamb) return false;
	Pen->SetHalfSize(FVector2D(300.0f, 300.0f));
	Pen->AddAnimal(Sheep);
	Pen->AddAnimal(Lamb);

	// Against the pen's east fence, and one well away from it.
	AFeedTrough* Trough = Spawn<AFeedTrough>(Scope.World, FVector(420.0f, 0.0f, 0.0f));
	AFeedTrough* Distant = Spawn<AFeedTrough>(Scope.World, FVector(2000.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The troughs spawn"), Trough) || !Distant) return false;
	TestTrue(TEXT("A trough by the fence is next to the pen"), Trough->IsNextTo(Pen));
	TestFalse(TEXT("A far trough is not"), Distant->IsNextTo(Pen));

	TestEqual(TEXT("An empty trough feeds nobody"), Trough->FeedAnimalsInRange(), 0);

	UItemDataAsset* Wheat = MakeItem(TEXT("Wheat"), EItemType::Crop);
	UItemDataAsset* Seeds = MakeItem(TEXT("WheatSeed"), EItemType::Seed);
	Trough->Storage->AddItems(Seeds, 5);
	TestEqual(TEXT("Animals do not eat seeds"), Trough->FeedAnimalsInRange(), 0);

	Trough->Storage->AddItems(Wheat, 3);
	Distant->Storage->AddItems(Wheat, 3);
	TestEqual(TEXT("The far trough feeds nobody"), Distant->FeedAnimalsInRange(), 0);
	TestEqual(TEXT("The trough feeds both hungry animals"), Trough->FeedAnimalsInRange(), 2);
	TestTrue(TEXT("The sheep is fed"), Sheep->IsFedToday() && Lamb->IsFedToday());
	TestEqual(TEXT("One wheat each is used"), Trough->Storage->GetQuantity(Wheat), 1);
	TestEqual(TEXT("Fed animals are not fed twice"), Trough->FeedAnimalsInRange(), 0);

	AFarmAnimal::AdvanceDayForAll(Scope.World);
	TestEqual(TEXT("A new day, the trough feeds one more before it runs out"), Trough->FeedAnimalsInRange(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmAutosaveSlotTest, "AnimalFarm.DayCycle.AutosaveSlot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmAutosaveSlotTest::RunTest(const FString& Parameters)
{
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	UFarmMenuSubsystem* System = NewObject<UFarmMenuSubsystem>(LocalPlayer);
	System->bLiveMenus = false;

	// A farm that was loaded from or saved to a slot autosaves there.
	System->SaveToSlot(1);
	System->LoadSlot(2);
	TestEqual(TEXT("Autosave writes the farm's own slot"), System->Autosave(), 2);
	TestEqual(TEXT("It was recorded"), System->LastAction, FName(TEXT("Autosave")));

	// A new farm takes the first empty slot, never a slot holding another farm.
	System->StartNewGame();
	TestEqual(TEXT("A new farm has no slot"), System->GetActiveSlot(), (int32)INDEX_NONE);
	int32 FirstEmpty = INDEX_NONE;
	for (int32 Index = 0; Index < UFarmSaveGame::NumSlots && FirstEmpty == INDEX_NONE; ++Index)
	{
		if (!UFarmSaveGame::SlotExists(Index)) FirstEmpty = Index;
	}
	TestEqual(TEXT("A new farm autosaves into the first empty slot"), System->Autosave(), FirstEmpty);
	TestEqual(TEXT("which becomes its slot"), System->GetActiveSlot(), FirstEmpty);
	return true;
}

#endif
