#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Character/PlayerCharacter.h"
#include "Components/FirstDayGuideComponent.h"
#include "Components/StorageComponent.h"
#include "Core/FarmMenuSubsystem.h"
#include "Core/FarmSaveGame.h"
#include "Editor.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Placement/GridPlacement.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

// Saving keeps placed buildings with their storage, and every animal with its growth and
// feeding: plays Lvl_Main, saves, changes the farm, loads, and checks it came back.

namespace SaveFarmActorsTests
{
	int32 CountAnimals(UWorld* World)
	{
		int32 Count = 0;
		for (TActorIterator<AFarmAnimal> It(World); It; ++It) ++Count;
		return Count;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FSaveFarmActorsCommand, FAutomationTestBase*, Test);
bool FSaveFarmActorsCommand::Update()
{
	UWorld* World = GEditor ? GEditor->PlayWorld.Get() : nullptr;
	if (!World || !World->HasBegunPlay()) return false;
	APlayerController* PC = World->GetFirstPlayerController();
	ULocalPlayer* Local = PC ? PC->GetLocalPlayer() : nullptr;
	UFarmMenuSubsystem* Menus = Local ? Local->GetSubsystem<UFarmMenuSubsystem>() : nullptr;
	// The title opens a tick after play begins. Starting before that would put it over the game.
	if (!Menus || !Menus->IsOpen()) return false;
	Menus->StartNewGame();

	APlayerCharacter* Player = Cast<APlayerCharacter>(PC->GetPawn());
	AGridPlacement* Placement = Cast<AGridPlacement>(UGameplayStatics::GetActorOfClass(World, AGridPlacement::StaticClass()));
	AAnimalPen* StarterPen = Cast<AAnimalPen>(UGameplayStatics::GetActorOfClass(World, AAnimalPen::StaticClass()));
	if (!Test->TestNotNull(TEXT("The player"), Player) || !Test->TestNotNull(TEXT("The grid placement"), Placement)
		|| !Test->TestNotNull(TEXT("The starter pen"), StarterPen) || StarterPen->GetAnimals().Num() < 2)
	{
		Test->AddError(TEXT("Lvl_Main needs its starter pen with two sheep"));
		return true;
	}

	// A barn with some wool in it, and the starter sheep in two different states.
	AFarmAnimal* Grown = StarterPen->GetAnimals()[0];
	AFarmAnimal* Young = StarterPen->GetAnimals()[1];
	UItemDataAsset* Wool = Grown->ProductItem;
	Grown->RestoreState(EAnimalStage::Adult, 4, true, true);
	Young->RestoreState(EAnimalStage::Baby, 1, false, false);
	const FVector YoungAt = Young->GetActorLocation();
	AActor* Barn = Placement->RestoreBuilding(TEXT("BarnBlueprint"), FIntPoint(80, 80), FIntPoint(4, 3));
	UStorageComponent* BarnStorage = Barn ? Barn->FindComponentByClass<UStorageComponent>() : nullptr;
	if (!Test->TestNotNull(TEXT("The barn has storage"), BarnStorage) || !Test->TestNotNull(TEXT("Sheep make wool"), Wool)) return true;
	BarnStorage->AddItems(Wool, 7);
	const int32 AnimalCount = SaveFarmActorsTests::CountAnimals(World);
	UFirstDayGuideComponent* Guide = Player->GuideComponent;
	if (!Test->TestNotNull(TEXT("The first-day prompts"), Guide)) return true;
	Guide->RestoreStep(EGuideStep::Water);

	// Through bytes and back, as a slot on disk would be.
	TArray<uint8> Bytes;
	UFarmSaveGame* Save = UFarmSaveGame::CaptureFrom(Player);
	Test->TestTrue(TEXT("The save serialises"), Save && UGameplayStatics::SaveGameToMemory(Save, Bytes));
	UFarmSaveGame* Loaded = Cast<UFarmSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!Test->TestNotNull(TEXT("The save reads back"), Loaded)) return true;
	Test->TestEqual(TEXT("It lists the barn"), Loaded->Buildings.Num(), 1);
	Test->TestEqual(TEXT("It lists every animal"), Loaded->Animals.Num(), AnimalCount);
	Test->TestEqual(TEXT("It says which format it is"), Loaded->FormatVersion, UFarmSaveGame::CurrentFormat);
	Guide->Restart();

	// Change the farm: the barn goes, a sheep goes, the other one changes.
	Placement->RemoveAllBuildings();
	StarterPen->RemoveAnimal(Young);
	Young->Destroy();
	Grown->RestoreState(EAnimalStage::Baby, 0, false, false);

	const double LoadStart = FPlatformTime::Seconds();
	Test->TestTrue(TEXT("Loading succeeds"), Loaded->ApplyTo(Player));
	Test->AddInfo(FString::Printf(TEXT("The load took %.0f ms"), (FPlatformTime::Seconds() - LoadStart) * 1000.0));

	const TArray<AGridPlacement::FPlacedBuilding> Buildings = Placement->GetPlacedBuildings();
	Test->TestEqual(TEXT("The barn is back"), Buildings.Num(), 1);
	if (Buildings.Num() == 1)
	{
		Test->TestEqual(TEXT("Where it was"), Buildings[0].Origin, FIntPoint(80, 80));
		const UStorageComponent* Storage = Buildings[0].Actor.IsValid() ? Buildings[0].Actor->FindComponentByClass<UStorageComponent>() : nullptr;
		Test->TestTrue(TEXT("With its wool"), Storage && Storage->GetQuantity(Wool) == 7);
	}
	Test->TestEqual(TEXT("Every animal is back, none doubled"), SaveFarmActorsTests::CountAnimals(World), AnimalCount);
	const TArray<AFarmAnimal*> InPen = StarterPen->GetAnimals();
	Test->TestEqual(TEXT("Both sheep are in the starter pen again"), InPen.Num(), 2);
	bool bFoundGrown = false;
	bool bFoundYoung = false;
	for (const AFarmAnimal* Sheep : InPen)
	{
		if (Sheep->GetStage() == EAnimalStage::Adult && Sheep->GetDaysFed() == 4 && Sheep->IsFedToday() && Sheep->HasProductReady()) bFoundGrown = true;
		if (Sheep->GetStage() == EAnimalStage::Baby && Sheep->GetDaysFed() == 1 && !Sheep->IsFedToday()
			&& FVector::Dist2D(Sheep->GetActorLocation(), YoungAt) < 50.0f) bFoundYoung = true;
	}
	Test->TestTrue(TEXT("The grown sheep is an adult, fed four days, with wool ready"), bFoundGrown);
	Test->TestTrue(TEXT("The young sheep is a baby fed once, where it stood"), bFoundYoung);
	Test->TestEqual(TEXT("The first-day prompts are where they were"), (uint8)Guide->GetCurrentStep(), (uint8)EGuideStep::Water);

	// A slot from before the prompts were saved: a farm that is underway doesn't get them again,
	// one where nothing has happened yet does.
	Loaded->bHasGuide = false;
	Loaded->FormatVersion = 9;
	Loaded->Day = 3;
	Guide->Restart();
	Loaded->ApplyTo(Player);
	Test->TestFalse(TEXT("An older farm past day one has no prompts"), Guide->IsGuiding());
	Loaded->Day = 1;
	Loaded->TilesCleared = 0;
	Loaded->MoneyEarned = 0;
	Loaded->ApplyTo(Player);
	Test->TestEqual(TEXT("An older untouched farm starts them"), (uint8)Guide->GetCurrentStep(), (uint8)EGuideStep::ClearTile);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveFarmActorsTest, "AnimalFarm.Save.BuildingsAndAnimals",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSaveFarmActorsTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Lvl_Main"));
	ADD_LATENT_AUTOMATION_COMMAND(FSaveFarmActorsCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
