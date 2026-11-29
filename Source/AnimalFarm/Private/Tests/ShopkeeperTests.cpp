#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animals/FarmAnimal.h"
#include "Character/PlayerCharacter.h"
#include "Components/CurrencyComponent.h"
#include "Components/ShopComponent.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Interactable/ShopStall.h"
#include "NPC/Shopkeeper.h"

// The shopkeeper NPC (#18) and their lines about the farm (#19), in a bare game world.

namespace ShopkeeperTests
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

	template <typename T>
	T* Spawn(UWorld* World, const FVector& Location)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<T>(T::StaticClass(), Location, FRotator::ZeroRotator, Params);
	}

	FFarmSnapshot Farm(int32 Money, int32 Animals = 0, int32 Adults = 0, int32 Hungry = 0, int32 Products = 0)
	{
		FFarmSnapshot Result;
		Result.Money = Money;
		Result.Animals = Animals;
		Result.AdultAnimals = Adults;
		Result.HungryAnimals = Hungry;
		Result.ProductsReady = Products;
		return Result;
	}

	bool InPool(const AShopkeeper& Keeper, EShopkeeperMood Mood, const FText& Line)
	{
		const FShopkeeperLines* Pool = Keeper.Lines.Find(Mood);
		return Pool && Pool->Lines.ContainsByPredicate([&Line](const FText& Text) { return Text.EqualTo(Line); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopkeeperDialogueTest, "AnimalFarm.Shopkeeper.Dialogue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FShopkeeperDialogueTest::RunTest(const FString& Parameters)
{
	using namespace ShopkeeperTests;
	FWorldScope Scope;
	AShopkeeper* Keeper = Spawn<AShopkeeper>(Scope.World, FVector::ZeroVector);
	if (!TestNotNull(TEXT("The shopkeeper spawns"), Keeper)) return false;

	// Every mood has a few lines out of the box.
	for (const EShopkeeperMood Mood : {EShopkeeperMood::Broke, EShopkeeperMood::NewFarm, EShopkeeperMood::ProductsReady,
		EShopkeeperMood::HungryAnimals, EShopkeeperMood::Thriving, EShopkeeperMood::Growing})
	{
		const FShopkeeperLines* Pool = Keeper->Lines.Find(Mood);
		TestTrue(FString::Printf(TEXT("Mood %d has at least three lines"), static_cast<int32>(Mood)), Pool && Pool->Lines.Num() >= 3);
	}

	// Farm state to mood, in priority order.
	TestEqual(TEXT("Almost no money is broke"), Keeper->MoodFor(Farm(5, 3, 1, 3, 1)), EShopkeeperMood::Broke);
	TestEqual(TEXT("No animals is a new farm"), Keeper->MoodFor(Farm(100)), EShopkeeperMood::NewFarm);
	TestEqual(TEXT("Wool waiting comes before hunger"), Keeper->MoodFor(Farm(100, 2, 1, 2, 1)), EShopkeeperMood::ProductsReady);
	TestEqual(TEXT("Hungry animals"), Keeper->MoodFor(Farm(100, 2, 0, 1)), EShopkeeperMood::HungryAnimals);
	TestEqual(TEXT("Rich with grown animals is thriving"), Keeper->MoodFor(Farm(5000, 2, 1)), EShopkeeperMood::Thriving);
	TestEqual(TEXT("Rich with only babies is still growing"), Keeper->MoodFor(Farm(5000, 2, 0)), EShopkeeperMood::Growing);
	TestEqual(TEXT("Otherwise growing"), Keeper->MoodFor(Farm(100, 2, 1)), EShopkeeperMood::Growing);

	// Lines come from the mood's pool and never repeat back to back.
	Keeper->LineSeed = 99;
	FText Previous;
	bool bFromPool = true;
	bool bNoRepeats = true;
	for (int32 Pick = 0; Pick < 60; ++Pick)
	{
		const FText Line = Keeper->PickLine(Farm(100, 2, 0, 1));
		bFromPool &= InPool(*Keeper, EShopkeeperMood::HungryAnimals, Line);
		bNoRepeats &= !Line.EqualTo(Previous);
		Previous = Line;
	}
	TestTrue(TEXT("Every line fits the mood"), bFromPool);
	TestTrue(TEXT("No line is said twice in a row"), bNoRepeats);

	// A mood without lines falls back to Growing; with nothing at all there is no line.
	Keeper->Lines.Remove(EShopkeeperMood::Broke);
	TestTrue(TEXT("A mood with no lines uses Growing's"), InPool(*Keeper, EShopkeeperMood::Growing, Keeper->PickLine(Farm(0))));
	Keeper->Lines.Reset();
	TestTrue(TEXT("With no lines at all it says nothing"), Keeper->PickLine(Farm(0)).IsEmpty());

	Keeper->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopkeeperFarmTest, "AnimalFarm.Shopkeeper.FarmAndShop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FShopkeeperFarmTest::RunTest(const FString& Parameters)
{
	using namespace ShopkeeperTests;
	FWorldScope Scope;
	AShopkeeper* Keeper = Spawn<AShopkeeper>(Scope.World, FVector(500.0f, 0.0f, 0.0f));
	APlayerCharacter* Player = Spawn<APlayerCharacter>(Scope.World, FVector::ZeroVector);
	if (!TestNotNull(TEXT("The shopkeeper spawns"), Keeper) || !TestNotNull(TEXT("The player spawns"), Player)) return false;

	TestNotNull(TEXT("The shopkeeper has a shop"), Keeper->Shop.Get());
	TestNotNull(TEXT("It sells from the item catalog"), Keeper->Shop->Catalog.Get());

	// The snapshot reads the player's money and every animal.
	Player->CurrencyComponent->AddMoney(250);
	const int32 Money = Player->CurrencyComponent->GetMoney();
	AFarmAnimal* Lamb = Spawn<AFarmAnimal>(Scope.World, FVector(0.0f, 800.0f, 0.0f));
	AFarmAnimal* Ewe = Spawn<AFarmAnimal>(Scope.World, FVector(0.0f, -800.0f, 0.0f));
	Ewe->ProductItem = NewObject<UItemDataAsset>();
	Ewe->SetStage(EAnimalStage::Adult);
	UItemDataAsset* Wheat = NewObject<UItemDataAsset>();
	Wheat->ItemData.ItemType = EItemType::Crop;
	Ewe->Feed(Wheat);
	Ewe->AdvanceDay();
	Ewe->Feed(Wheat);

	const FFarmSnapshot Snapshot = Keeper->TakeSnapshot(Player);
	TestEqual(TEXT("Money"), Snapshot.Money, Money);
	TestEqual(TEXT("Animals"), Snapshot.Animals, 2);
	TestEqual(TEXT("Grown animals"), Snapshot.AdultAnimals, 1);
	TestEqual(TEXT("Hungry animals"), Snapshot.HungryAnimals, 1);
	TestEqual(TEXT("Products waiting"), Snapshot.ProductsReady, 1);

	// Talking to the shopkeeper names the shop, says a line and turns them to the player.
	Keeper->Interact(Player, nullptr);
	TestTrue(TEXT("The shop is named after the shopkeeper"), Keeper->Shop->ShopTitle.EqualTo(Keeper->ShopkeeperName));
	TestTrue(TEXT("They say a line about the wool"), InPool(*Keeper, EShopkeeperMood::ProductsReady, Keeper->Shop->Greeting));
	TestTrue(TEXT("They turn to face the player"), FMath::IsNearlyEqual(FRotator::NormalizeAxis(Keeper->GetActorRotation().Yaw), 180.0f, 1.0f)
		|| FMath::IsNearlyEqual(FRotator::NormalizeAxis(Keeper->GetActorRotation().Yaw), -180.0f, 1.0f));

	// The counter in front of them passes the player on.
	AShopStall* Stall = Spawn<AShopStall>(Scope.World, FVector(350.0f, 0.0f, 0.0f));
	Stall->Shopkeeper = Keeper;
	Keeper->Shop->Greeting = FText::GetEmpty();
	Stall->Interact(Player, nullptr);
	TestFalse(TEXT("Using the counter gets a line from the shopkeeper"), Keeper->Shop->Greeting.IsEmpty());

	// A shop with no shopkeeper keeps its plain heading.
	AShopStall* Lone = Spawn<AShopStall>(Scope.World, FVector(-900.0f, 0.0f, 0.0f));
	Lone->Interact(Player, nullptr);
	TestTrue(TEXT("A plain counter has no greeting"), Lone->Shop->Greeting.IsEmpty());

	for (AActor* Actor : TArray<AActor*>{Lone, Stall, Ewe, Lamb, Player, Keeper}) Actor->Destroy();
	return true;
}

#endif
