#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Components/BuildModeComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "NPC/Farmhand.h"
#include "NPC/FarmhandWorkstation.h"

// Farmhands and their workstation (#20), in a bare game world. Nothing ticks, so the test
// steps each farmhand's work and moves them by hand where they would have walked.

namespace FarmhandTests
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
			// Interface events (IFarmHarvestable) only run once the actors are initialised for play.
			World->InitializeActorsForPlay(FURL());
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

	UItemDataAsset* MakeItem(FName ID, EItemType Type, int32 Stack = 99)
	{
		UItemDataAsset* Item = NewObject<UItemDataAsset>();
		Item->ItemData.ItemID = ID;
		Item->ItemData.DisplayName = FText::FromName(ID);
		Item->ItemData.ItemType = Type;
		Item->ItemData.MaxStackSize = Stack;
		return Item;
	}

	// An adult in Pen with its product ready.
	AFarmAnimal* ReadyAnimal(UWorld* World, AAnimalPen* Pen, const FVector& Location, UItemDataAsset* Product, UItemDataAsset* Food)
	{
		AFarmAnimal* Animal = Spawn<AFarmAnimal>(World, Location);
		Animal->ProductItem = Product;
		Animal->SetStage(EAnimalStage::Adult);
		Pen->AddAnimal(Animal);
		Animal->SetActorLocation(Location);
		Animal->Feed(Food);
		Animal->AdvanceDay();
		return Animal;
	}

	void Step(AFarmhand* Hand, float Seconds, int32 Times = 1)
	{
		for (int32 Index = 0; Index < Times; ++Index) Hand->StepWork(Seconds);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmhandWorkTest, "AnimalFarm.Farmhands.Work",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmhandWorkTest::RunTest(const FString& Parameters)
{
	using namespace FarmhandTests;
	FWorldScope Scope;
	UWorld* World = Scope.World;
	UItemDataAsset* Wool = MakeItem(TEXT("Wool"), EItemType::AnimalProduct);
	UItemDataAsset* Wheat = MakeItem(TEXT("Wheat"), EItemType::Crop);

	AAnimalPen* Pen = Spawn<AAnimalPen>(World, FVector::ZeroVector);
	Pen->SetHalfSize(FVector2D(300.0f, 300.0f));
	AAnimalPen* FarPen = Spawn<AAnimalPen>(World, FVector(0.0f, 3000.0f, 0.0f));
	FarPen->SetHalfSize(FVector2D(300.0f, 300.0f));

	// Just outside the pen's east fence, facing away from it.
	AFarmhandWorkstation* Station = Spawn<AFarmhandWorkstation>(World, FVector(450.0f, 0.0f, 0.0f));
	if (!TestNotNull(TEXT("The workstation spawns"), Station)) return false;
	TestTrue(TEXT("A pen beside it counts"), Station->IsNextTo(Pen));
	TestFalse(TEXT("A pen across the farm does not"), Station->IsNextTo(FarPen));
	TestFalse(TEXT("Nothing is not a plot"), Station->IsNextTo(nullptr));

	Station->FarmhandCount = 2;
	Station->SpawnFarmhands();
	TArray<AFarmhand*> Hands = Station->GetFarmhands();
	if (!TestEqual(TEXT("It brings two farmhands"), Hands.Num(), 2)) return false;
	Station->SpawnFarmhands();
	TestEqual(TEXT("Spawning again doesn't add more"), Station->GetFarmhands().Num(), 2);
	AFarmhand* Hand = Hands[0];
	AFarmhand* Other = Hands[1];
	TestEqual(TEXT("They know their workstation"), Hand->GetWorkstation(), Station);

	// Nothing ready: they wait.
	AFarmAnimal* Hungry = Spawn<AFarmAnimal>(World, FVector(-100.0f, 0.0f, 0.0f));
	Hungry->ProductItem = Wool;
	Pen->AddAnimal(Hungry);
	Step(Hand, 0.1f);
	TestEqual(TEXT("Idle while nothing is ready"), Hand->GetState(), EFarmhandState::Idle);

	// One animal ready in the pen, one in the far pen.
	AFarmAnimal* Sheep = ReadyAnimal(World, Pen, FVector(100.0f, 50.0f, 0.0f), Wool, Wheat);
	AFarmAnimal* Faraway = ReadyAnimal(World, FarPen, FVector(0.0f, 3000.0f, 0.0f), Wool, Wheat);
	TestTrue(TEXT("The sheep is ready"), IFarmHarvestable::Execute_IsReadyToHarvest(Sheep));
	TestEqual(TEXT("Its plot is its pen"), IFarmHarvestable::Execute_GetHarvestPlot(Sheep), static_cast<AActor*>(Pen));

	Step(Hand, 1.1f);
	TestEqual(TEXT("A farmhand sets off"), Hand->GetState(), EFarmhandState::GoingToHarvest);
	TestEqual(TEXT("For the ready sheep beside the workstation"), Hand->GetTarget(), static_cast<AActor*>(Sheep));
	TestTrue(TEXT("The sheep is claimed"), Station->IsClaimed(Sheep));
	Step(Other, 1.1f);
	TestEqual(TEXT("The other farmhand doesn't chase the same sheep"), Other->GetState(), EFarmhandState::Idle);
	TestFalse(TEXT("Nobody goes to the far pen"), Station->IsClaimed(Faraway));

	// Arrive, harvest, carry it back.
	Hand->SetActorLocation(Sheep->GetActorLocation() + FVector(60.0f, 0.0f, 0.0f));
	Step(Hand, 0.1f);
	TestEqual(TEXT("Next to it, they harvest"), Hand->GetState(), EFarmhandState::Harvesting);
	Step(Hand, 0.5f);
	TestTrue(TEXT("Harvesting takes a moment"), Sheep->HasProductReady());
	Step(Hand, 0.6f);
	TestFalse(TEXT("The wool is taken"), Sheep->HasProductReady());
	TestEqual(TEXT("They carry it"), Hand->Carried->GetQuantity(Wool), 1);
	TestEqual(TEXT("And head back"), Hand->GetState(), EFarmhandState::Returning);
	TestFalse(TEXT("The claim is let go"), Station->IsClaimed(Sheep));

	Hand->SetActorLocation(Station->GetDropOffLocation());
	Step(Hand, 0.1f);
	TestEqual(TEXT("The wool goes into the workstation"), Station->Storage->GetQuantity(Wool), 1);
	TestEqual(TEXT("Hands empty"), Hand->Carried->GetQuantity(Wool), 0);
	TestEqual(TEXT("Back to waiting"), Hand->GetState(), EFarmhandState::Idle);

	// If the player harvests first, the farmhand gives up and comes back.
	AFarmAnimal* Second = ReadyAnimal(World, Pen, FVector(-150.0f, -100.0f, 0.0f), Wool, Wheat);
	Step(Hand, 1.1f);
	TestEqual(TEXT("Off to the next one"), Hand->GetTarget(), static_cast<AActor*>(Second));
	UInventoryComponent* PlayerBag = NewObject<UInventoryComponent>();
	TestTrue(TEXT("The player collects it"), Second->CollectProduct(PlayerBag));
	Step(Hand, 0.1f);
	TestEqual(TEXT("Nothing to harvest: back to idle"), Hand->GetState(), EFarmhandState::Idle);
	TestEqual(TEXT("No target"), Hand->GetTarget(), static_cast<AActor*>(nullptr));

	// Full storage: they hold on to the harvest until there's room.
	// The player has taken the wool out, and every slot is full of something else.
	TestTrue(TEXT("The player takes the wool"), Station->Storage->RemoveItems(Wool, 1));
	UItemDataAsset* Filler = MakeItem(TEXT("Stone"), EItemType::BuildingMaterial, 1);
	Station->Storage->AddItems(Filler, Station->Storage->GetCapacity());
	AFarmAnimal* Third = ReadyAnimal(World, Pen, FVector(0.0f, 200.0f, 0.0f), Wool, Wheat);
	Step(Hand, 1.1f);
	Hand->SetActorLocation(Third->GetActorLocation());
	Step(Hand, 0.1f);
	Step(Hand, 1.1f);
	Hand->SetActorLocation(Station->GetDropOffLocation());
	Step(Hand, 0.1f);
	TestEqual(TEXT("Storage full: they wait"), Hand->GetState(), EFarmhandState::WaitingForSpace);
	TestEqual(TEXT("Still carrying"), Hand->Carried->GetQuantity(Wool), 1);
	Station->Storage->RemoveItems(Filler, 1);
	Step(Hand, 1.1f);
	TestEqual(TEXT("Room again: delivered"), Station->Storage->GetQuantity(Wool), 1);
	TestEqual(TEXT("And idle"), Hand->GetState(), EFarmhandState::Idle);

	// Removing the workstation takes its farmhands with it.
	Station->Destroy();
	TestFalse(TEXT("Farmhand gone with the workstation"), IsValid(Hand));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmhandSetupTest, "AnimalFarm.Farmhands.Setup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmhandSetupTest::RunTest(const FString& Parameters)
{
	using namespace FarmhandTests;
	const AFarmhand* Hand = GetDefault<AFarmhand>();
	TestNotNull(TEXT("Farmhands are the Farmer"), Hand->GetMesh()->GetSkeletalMeshAsset());
	TestNotNull(TEXT("They walk with the Farmer's animation Blueprint"), Hand->GetMesh()->GetAnimClass());
	TestNotNull(TEXT("They have a harvest animation"), Hand->HarvestAnimation.Get());

	// The blueprint is in the shop's catalog and unlocks the building in build mode.
	const UItemDataAsset* Blueprint = LoadObject<UItemDataAsset>(nullptr,
		TEXT("/Game/_Main/Data/Items/DA_FarmhandWorkstationBlueprint.DA_FarmhandWorkstationBlueprint"));
	if (!TestNotNull(TEXT("The workstation blueprint item exists"), Blueprint)) return false;
	TestEqual(TEXT("It is a building blueprint"), Blueprint->GetItemData().ItemType, EItemType::BuildingBlueprint);
	TestTrue(TEXT("It has an icon"), !Blueprint->GetItemData().Icon.IsNull());
	const UBuildModeComponent* Build = GetDefault<UBuildModeComponent>();
	TestEqual(TEXT("It has a footprint"), Build->BuildingFootprints.FindRef(TEXT("FarmhandWorkstationBlueprint")), FIntPoint(2, 1));

	const UClass* StationBP = LoadClass<AFarmhandWorkstation>(nullptr, TEXT("/Game/_Main/Blueprints/NPC/BP_FarmhandWorkstation.BP_FarmhandWorkstation_C"));
	TestNotNull(TEXT("BP_FarmhandWorkstation exists for levels"), StationBP);
	return true;
}

#endif
