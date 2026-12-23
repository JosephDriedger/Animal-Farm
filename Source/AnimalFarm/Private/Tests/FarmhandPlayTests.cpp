#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Components/NeedIndicatorComponent.h"
#include "Components/StorageComponent.h"
#include "Core/FarmMenuSubsystem.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Interactable/FarmHarvestable.h"
#include "NPC/Farmhand.h"
#include "NPC/FarmhandWorkstation.h"
#include "Character/FarmerAnimInstance.h"
#include "Core/FarmNavigationSubsystem.h"
#include "NavigationSystem.h"
#include "VFX/FarmEffectsSubsystem.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

// Farmhands in the real game (#20): plays Lvl_Main in the editor, puts a workstation beside the
// starter pen, and watches a farmhand walk to the sheep whose wool is ready and carry it back.

namespace FarmhandPlayTests
{
	struct FRun
	{
		TWeakObjectPtr<AFarmhandWorkstation> Station;
		TWeakObjectPtr<AFarmhand> Hand;
		TWeakObjectPtr<AFarmAnimal> Sheep;
		FVector Start = FVector::ZeroVector;
		float Walked = 0.0f;
		float Closest = TNumericLimits<float>::Max();
		bool bFollowedPath = false;
		float MaxWalkWeight = 0.0f;
		double StartTime = 0.0;
		bool bSetUp = false;
	};

	UWorld* PlayWorld()
	{
		return GEditor ? GEditor->PlayWorld.Get() : nullptr;
	}
}

// Waits for PIE, then places the workstation two tiles east of the starter pen.
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FPlaceWorkstationCommand, TSharedRef<FarmhandPlayTests::FRun>, Run, FAutomationTestBase*, Test);
bool FPlaceWorkstationCommand::Update()
{
	UWorld* World = FarmhandPlayTests::PlayWorld();
	if (!World || !World->HasBegunPlay()) return false;

	// The level opens on the title menu, paused. Start a new game as the player would.
	APlayerController* PC = World->GetFirstPlayerController();
	ULocalPlayer* Player = PC ? PC->GetLocalPlayer() : nullptr;
	UFarmMenuSubsystem* Menus = Player ? Player->GetSubsystem<UFarmMenuSubsystem>() : nullptr;
	// The title opens a tick after play begins. Starting before that would put it over the game.
	if (!Menus || !Menus->IsOpen()) return false;
	Menus->StartNewGame();
	Test->TestFalse(TEXT("New game unpauses the farm"), World->IsPaused());

	AAnimalPen* Pen = nullptr;
	for (TActorIterator<AAnimalPen> It(World); It; ++It) { Pen = *It; break; }
	if (!Pen)
	{
		Test->AddError(TEXT("Lvl_Main has no animal pen"));
		return true;
	}
	for (AFarmAnimal* Animal : Pen->GetAnimals())
	{
		if (Animal && Animal->HasProductReady()) Run->Sheep = Animal;
	}
	if (!Run->Sheep.IsValid())
	{
		Test->AddError(TEXT("No sheep in the starter pen has wool ready"));
		return true;
	}

	const UNeedIndicatorComponent* Badge = Run->Sheep->FindComponentByClass<UNeedIndicatorComponent>();
	Test->TestTrue(TEXT("The sheep's badge shows its wool is ready"), Badge && Badge->IsProductReady());

	const FBox2D Area = Pen->GetArea();
	// Find the ground there so the crate stands on it.
	FVector Location(Area.Max.X + 200.0f, Area.GetCenter().Y, Pen->GetActorLocation().Z + 500.0f);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Location, Location - FVector(0.0f, 0.0f, 2000.0f), ECC_Visibility))
	{
		Location.Z = Hit.ImpactPoint.Z;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	// Facing the pen, so its farmhand starts out between the two.
	AFarmhandWorkstation* Station = World->SpawnActor<AFarmhandWorkstation>(AFarmhandWorkstation::StaticClass(),
		Location, FRotator(0.0f, 180.0f, 0.0f), Params);
	if (!Station || Station->GetFarmhands().Num() == 0)
	{
		Test->AddError(TEXT("The workstation didn't spawn with a farmhand"));
		return true;
	}
	Run->Station = Station;
	Run->Hand = Station->GetFarmhands()[0];
	Run->Start = Run->Hand->GetActorLocation();
	Run->StartTime = FPlatformTime::Seconds();
	Run->bSetUp = true;
	return true;
}

// Watches until the wool is in the workstation or 30 seconds pass.
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FWatchFarmhandCommand, TSharedRef<FarmhandPlayTests::FRun>, Run, FAutomationTestBase*, Test);
bool FWatchFarmhandCommand::Update()
{
	if (!Run->bSetUp) return true;
	AFarmhand* Hand = Run->Hand.Get();
	AFarmhandWorkstation* Station = Run->Station.Get();
	AFarmAnimal* Sheep = Run->Sheep.Get();
	if (!Hand || !Station || !Sheep)
	{
		Test->AddError(TEXT("The farmhand, workstation or sheep went away"));
		return true;
	}
	Run->Walked = FMath::Max(Run->Walked, FVector::Dist2D(Run->Start, Hand->GetActorLocation()));
	Run->Closest = FMath::Min(Run->Closest, FVector::Dist2D(Sheep->GetActorLocation(), Hand->GetActorLocation()));
	Run->bFollowedPath |= Hand->IsFollowingPath();
	if (const UFarmerAnimInstance* Anim = Cast<UFarmerAnimInstance>(Hand->GetMesh()->GetAnimInstance()))
	{
		Run->MaxWalkWeight = FMath::Max(Run->MaxWalkWeight, Anim->GetMoveWeight());
	}
	const bool bDelivered = Sheep->ProductItem && Station->Storage->GetQuantity(Sheep->ProductItem) > 0;
	const double Elapsed = FPlatformTime::Seconds() - Run->StartTime;
	if (!bDelivered && Elapsed < 30.0) return false;

	AActor* Plot = IFarmHarvestable::Execute_GetHarvestPlot(Sheep);
	const FString Trip = FString::Printf(TEXT("walked up to %.0f from the start, came within %.0f of the sheep, ended in state %d after %.1f s; ")
		TEXT("sheep ready %d, plot %s, plot in reach %d, farmhand ticks %d, world %s paused %d time %.1f"),
		Run->Walked, Run->Closest, static_cast<int32>(Hand->GetState()), Elapsed,
		IFarmHarvestable::Execute_IsReadyToHarvest(Sheep), *GetNameSafe(Plot), Station->IsNextTo(Plot), Hand->IsActorTickEnabled(),
		*GetNameSafe(Hand->GetWorld()), Hand->GetWorld()->IsPaused(), Hand->GetWorld()->GetTimeSeconds());
	Test->AddInfo(Trip);
	Test->TestTrue(FString::Printf(TEXT("The farmhand walks (%s)"), *Trip), Run->Walked > 100.0f);
	Test->TestTrue(FString::Printf(TEXT("They reach the sheep (%s)"), *Trip), Run->Closest <= Hand->HarvestReach + 20.0f);
	Test->TestTrue(FString::Printf(TEXT("The wool ends up in the workstation (%s)"), *Trip), bDelivered);

	// The farm gets a navmesh at runtime, and the farmhand walks along it.
	const UFarmNavigationSubsystem* Navigation = Hand->GetWorld()->GetSubsystem<UFarmNavigationSubsystem>();
	Test->TestTrue(TEXT("A navmesh bounds volume covers the farm"), Navigation && Navigation->GetSpawnedBounds());
	Test->TestNotNull(TEXT("The navigation system built navmesh data"),
		FNavigationSystem::GetCurrent<UNavigationSystemV1>(Hand->GetWorld()) ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(Hand->GetWorld())->GetDefaultNavDataInstance() : nullptr);
	Test->TestTrue(TEXT("The farmhand followed a navmesh path"), Run->bFollowedPath);
	Test->TestTrue(FString::Printf(TEXT("The farmhand's walk animation played (weight %.2f)"), Run->MaxWalkWeight), Run->MaxWalkWeight > 0.9f);

	// Harvesting the wool played the harvest effect.
	const UFarmEffectsSubsystem* Effects = Hand->GetWorld()->GetSubsystem<UFarmEffectsSubsystem>();
	Test->TestTrue(TEXT("The harvest effect played"), Effects && Effects->GetPlayCount(EFarmEffect::Harvest) > 0);
	Test->TestFalse(TEXT("The sheep's wool was taken"), Sheep->HasProductReady());
	const UNeedIndicatorComponent* Badge = Sheep->FindComponentByClass<UNeedIndicatorComponent>();
	Test->TestTrue(TEXT("Its badge goes back to its needs"), Badge && !Badge->IsProductReady());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmhandPlayTest, "AnimalFarm.Farmhands.InGame",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFarmhandPlayTest::RunTest(const FString& Parameters)
{
	// In the editor this opens the map and plays it (PIE).
	AutomationOpenMap(TEXT("/Game/Lvl_Main"));
	TSharedRef<FarmhandPlayTests::FRun> Run = MakeShared<FarmhandPlayTests::FRun>();
	ADD_LATENT_AUTOMATION_COMMAND(FPlaceWorkstationCommand(Run, this));
	ADD_LATENT_AUTOMATION_COMMAND(FWatchFarmhandCommand(Run, this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
