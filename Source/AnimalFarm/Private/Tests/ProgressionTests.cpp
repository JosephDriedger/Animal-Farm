#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Character/PlayerCharacter.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ShopComponent.h"
#include "Core/FarmSaveGame.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

// Progression gating (#50): blueprints in the shop unlock with land cleared and money earned.

namespace ProgressionTests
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

	APlayerCharacter* SpawnPlayer(UWorld* World)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<APlayerCharacter>(APlayerCharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}

	UItemDataAsset* MakeItem(FName ID, EItemType Type, int32 Buy, int32 Sell, int32 Stack, int32 Tiles = 0, int32 Earned = 0)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.DisplayName = FText::FromName(ID);
		Item->ItemData.ItemType = Type;
		Item->ItemData.BuyPrice = Buy;
		Item->ItemData.SellPrice = Sell;
		Item->ItemData.MaxStackSize = Stack;
		Item->ItemData.UnlockTilesCleared = Tiles;
		Item->ItemData.UnlockMoneyEarned = Earned;
		return Item;
	}

	void Expect(FAutomationTestBase& Test, const TCHAR* What, EShopResult Actual, EShopResult Expected)
	{
		Test.TestEqual(What, UEnum::GetValueAsString(Actual), UEnum::GetValueAsString(Expected));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmProgressTest, "AnimalFarm.Progression.Progress",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmProgressTest::RunTest(const FString& Parameters)
{
	UFarmProgressComponent* Progress = NewObject<UFarmProgressComponent>();
	FItemData Free;
	FItemData Barn;
	Barn.UnlockTilesCleared = 6;
	Barn.UnlockMoneyEarned = 120;

	TestTrue(TEXT("No requirements is always unlocked"), Progress->IsUnlocked(Free));
	TestTrue(TEXT("Nothing missing for a free item"), Progress->DescribeMissing(Free).IsEmpty());
	TestFalse(TEXT("A new farm has not unlocked the barn"), Progress->IsUnlocked(Barn));
	TestEqual(TEXT("Both requirements listed"), Progress->DescribeMissing(Barn).ToString(), FString(TEXT("Clear 6 more tiles and earn $120 more")));

	Progress->AddTilesCleared(5);
	Progress->AddMoneyEarned(0);
	Progress->AddMoneyEarned(-50);
	Progress->AddTilesCleared(-3);
	TestEqual(TEXT("Tiles add up; negatives ignored"), Progress->GetTilesCleared(), 5);
	TestEqual(TEXT("Zero and negative earnings ignored"), Progress->GetMoneyEarned(), 0);
	TestEqual(TEXT("One tile left, singular"), Progress->DescribeMissing(Barn).ToString(), FString(TEXT("Clear 1 more tile and earn $120 more")));

	Progress->AddTilesCleared(1);
	TestEqual(TEXT("Only money left"), Progress->DescribeMissing(Barn).ToString(), FString(TEXT("Earn $120 more")));
	Progress->AddMoneyEarned(120);
	TestTrue(TEXT("Meeting both unlocks"), Progress->IsUnlocked(Barn));

	Progress->AddMoneyEarned(static_cast<int64>(MAX_int32) * 2);
	TestEqual(TEXT("Earnings stop at the int limit"), Progress->GetMoneyEarned(), MAX_int32);

	Progress->SetProgress(-4, 30);
	TestEqual(TEXT("Loading clamps negative tiles"), Progress->GetTilesCleared(), 0);
	TestEqual(TEXT("Loading sets earnings"), Progress->GetMoneyEarned(), 30);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProgressionShopTest, "AnimalFarm.Progression.Shop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FProgressionShopTest::RunTest(const FString& Parameters)
{
	using namespace ProgressionTests;
	FWorldScope Scope;
	APlayerCharacter* Player = SpawnPlayer(Scope.World);
	if (!TestNotNull(TEXT("The player spawns"), Player)) return false;
	if (!TestNotNull(TEXT("The player tracks progress"), Player->ProgressComponent.Get())) return false;

	UItemDataAsset* Barn = MakeItem(TEXT("BarnBlueprint"), EItemType::BuildingBlueprint, 50, 0, 1, 3, 100);
	UItemDataAsset* Seeds = MakeItem(TEXT("Seeds"), EItemType::Seed, 5, 2, 99);
	UItemDataAsset* Wheat = MakeItem(TEXT("Wheat"), EItemType::Crop, 0, 40, 99);
	UShopComponent* Shop = NewObject<UShopComponent>();
	Shop->Stock = {Barn, Seeds};
	UInventoryComponent* Bags = Player->InventoryComponent;
	UCurrencyComponent* Wallet = Player->CurrencyComponent;
	Wallet->AddMoney(500);

	Expect(*this, TEXT("Locked blueprint can't be bought"), Shop->CanBuy(Bags, Wallet, Barn), EShopResult::Locked);
	Expect(*this, TEXT("Buying it fails the same way"), Shop->Buy(Bags, Wallet, Barn), EShopResult::Locked);
	TestEqual(TEXT("A locked buy leaves the money"), Wallet->GetMoney(), 500);
	Expect(*this, TEXT("Items with no requirements still sell"), Shop->CanBuy(Bags, Wallet, Seeds), EShopResult::Success);
	TestFalse(TEXT("Shop reports it locked for the player"), UShopComponent::IsUnlockedFor(Player, Barn));
	TestTrue(TEXT("Buyers without progress are never locked out"), UShopComponent::IsUnlockedFor(nullptr, Barn));

	// Earnings come from selling; spending doesn't take them back.
	Bags->AddItems(Wheat, 3);
	Expect(*this, TEXT("Sell wheat"), Shop->Sell(Bags, Wallet, Wheat, 3), EShopResult::Success);
	TestEqual(TEXT("Sales count as earned"), Player->ProgressComponent->GetMoneyEarned(), 120);
	Expect(*this, TEXT("Seeds"), Shop->Buy(Bags, Wallet, Seeds, 10), EShopResult::Success);
	TestEqual(TEXT("Spending leaves earnings alone"), Player->ProgressComponent->GetMoneyEarned(), 120);
	Expect(*this, TEXT("Still needs land cleared"), Shop->CanBuy(Bags, Wallet, Barn), EShopResult::Locked);

	Player->ProgressComponent->AddTilesCleared(3);
	Expect(*this, TEXT("Unlocked blueprint can be bought"), Shop->Buy(Bags, Wallet, Barn), EShopResult::Success);
	TestEqual(TEXT("The blueprint is in the bag"), Bags->GetQuantity(Barn), 1);

	// Progress goes into a save and comes back out.
	UFarmSaveGame* Save = UFarmSaveGame::CaptureFrom(Player);
	if (!TestNotNull(TEXT("Captured a save"), Save)) return false;
	TestEqual(TEXT("Save has the tiles"), Save->TilesCleared, 3);
	TestEqual(TEXT("Save has the earnings"), Save->MoneyEarned, 120);
	APlayerCharacter* Loaded = SpawnPlayer(Scope.World);
	TestTrue(TEXT("Save applies"), Save->ApplyTo(Loaded));
	TestEqual(TEXT("Loaded tiles"), Loaded->ProgressComponent->GetTilesCleared(), 3);
	TestEqual(TEXT("Loaded earnings"), Loaded->ProgressComponent->GetMoneyEarned(), 120);

	Player->Destroy();
	Loaded->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProgressionDataTest, "AnimalFarm.Progression.Data",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FProgressionDataTest::RunTest(const FString& Parameters)
{
	// The shipped blueprints are gated; everything else is on sale from the start.
	const TCHAR* Gated[] = {TEXT("DA_BarnBlueprint"), TEXT("DA_FeedTroughBlueprint"), TEXT("DA_SprinklerBlueprint")};
	for (const TCHAR* Name : Gated)
	{
		const UItemDataAsset* Item = LoadObject<UItemDataAsset>(nullptr, *FString::Printf(TEXT("/Game/_Main/Data/Items/%s.%s"), Name, Name));
		if (!TestNotNull(FString::Printf(TEXT("%s loads"), Name), Item)) continue;
		const FItemData Data = Item->GetItemData();
		TestTrue(FString::Printf(TEXT("%s has an unlock requirement"), Name), Data.UnlockTilesCleared > 0 || Data.UnlockMoneyEarned > 0);
	}
	for (const TCHAR* Name : {TEXT("DA_WheatSeed"), TEXT("DA_SheepCrate"), TEXT("DA_Hoe"), TEXT("DA_WateringCan")})
	{
		const UItemDataAsset* Item = LoadObject<UItemDataAsset>(nullptr, *FString::Printf(TEXT("/Game/_Main/Data/Items/%s.%s"), Name, Name));
		if (!TestNotNull(FString::Printf(TEXT("%s loads"), Name), Item)) continue;
		const FItemData Data = Item->GetItemData();
		TestTrue(FString::Printf(TEXT("%s is available from the start"), Name), Data.UnlockTilesCleared == 0 && Data.UnlockMoneyEarned == 0);
	}
	return true;
}

#endif
