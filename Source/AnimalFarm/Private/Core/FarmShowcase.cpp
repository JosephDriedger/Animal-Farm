// Development only: Farm.Showcase sets up a scene in a running game and saves screenshots of
// it, so a feature can be shown without someone playing to it by hand. Not in shipping builds.

#if !UE_BUILD_SHIPPING

#include "Character/PlayerCharacter.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "UI/InventoryWidget.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/SWindow.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interactable/OrderBoard.h"
#include "Components/FarmMilestonesComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"

namespace FarmShowcase
{
	// Steps run one after another, each after its own delay in seconds.
	struct FStep
	{
		float Delay = 1.0f;
		TFunction<void()> Run;
	};

	void RunSteps(UWorld* World, TArray<FStep> Steps)
	{
		if (!World || Steps.IsEmpty()) return;
		const FStep Step = Steps[0];
		Steps.RemoveAt(0);
		// The core ticker, not the world's timers: those stop while a menu pauses the game.
		TWeakObjectPtr<UWorld> WeakWorld(World);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakWorld, Step, Steps](float)
		{
			if (!WeakWorld.IsValid()) return false;
			if (Step.Run) Step.Run();
			RunSteps(WeakWorld.Get(), Steps);
			return false;
		}), FMath::Max(Step.Delay, 0.01f));
	}

	// Saves the screen, UI included, to Saved/Showcase/<Name>.png.
	void Shot(const FString& Name)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Showcase") / (Name + TEXT(".png")));
		FScreenshotRequest::RequestScreenshot(Path, true, false);
		UE_LOG(LogTemp, Display, TEXT("Farm.Showcase: saving %s"), *Path);
	}

	APlayerCharacter* FindPlayer(UWorld* World)
	{
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? Cast<APlayerCharacter>(PC->GetPawn()) : nullptr;
	}

	// Stands the player Distance in front of Target and Side to its right, facing it, zoomed in,
	// with the menus and prompts away.
	void StandBefore(APlayerCharacter* Player, const AActor* Target, float Distance, float Side = 0.0f)
	{
		if (!Player || !Target) return;
		Player->CloseMenus();
		Player->SkipGuide();
		const FVector Front = Target->GetActorLocation() + Target->GetActorForwardVector() * Distance + Target->GetActorRightVector() * Side;
		Player->SetActorLocation(Front + FVector(0.0f, 0.0f, 100.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Player->SetActorRotation((Target->GetActorLocation() - Front).GetSafeNormal2D().Rotation());
		Player->ZoomCamera((Player->GetTargetZoom() - Player->MinZoom) / FMath::Max(Player->ZoomStep, 1.0f));
	}

	// Puts the player at X, Y (on the grid) with the menus away and the camera at Zoom notches in.
	void StandAt(UWorld* World, float X, float Y, float ZoomNotches)
	{
		APlayerCharacter* Player = FindPlayer(World);
		if (!Player) return;
		Player->CloseMenus();
		Player->SkipGuide();
		Player->SetActorLocation(FVector(X, Y, 250.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Player->ZoomCamera(ZoomNotches);
	}

	// The land: the starting clearing, the wild around it close up and from further out, and
	// the tree line at the edge of the map.
	// The inventory: the panel with the bag and hotbar rows, then half a stack picked up and
	// carried over the hotbar.
	void Inventory(UWorld* World, bool bQuit)
	{
		TArray<FStep> Steps;
		Steps.Add({ 1.0f, [World]()
		{
			APlayerCharacter* Player = FindPlayer(World);
			UItemCatalog* Catalog = LoadObject<UItemCatalog>(nullptr, TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
			if (!Player || !Player->InventoryComponent || !Catalog) return;
			Player->CloseMenus();
			Player->SkipGuide();
			UInventoryComponent* Bag = Player->InventoryComponent;
			for (const TPair<const TCHAR*, int32>& Give : TArray<TPair<const TCHAR*, int32>>{
				{ TEXT("WheatSeed"), 24 }, { TEXT("CarrotSeed"), 12 }, { TEXT("Wheat"), 18 }, { TEXT("Carrot"), 14 },
				{ TEXT("Wool"), 6 }, { TEXT("Wood"), 30 }, { TEXT("Stone"), 16 }, { TEXT("Flour"), 4 }, { TEXT("Milk"), 3 } })
			{
				if (UItemDataAsset* Item = Catalog->FindItem(FName(Give.Key))) Bag->AddItems(Item, Give.Value);
			}
			// Harvest and materials put away in the bag; tools and seeds kept on the hotbar.
			for (int32 Slot = 0; Slot < Bag->GetCapacity(); ++Slot)
			{
				const FInventoryStack Stack = Bag->GetSlot(Slot);
				if (!UInventoryComponent::IsHotbarSlot(Slot) || !Stack.Item) continue;
				const FName ID = Stack.Item->GetItemData().ItemID;
				if (ID == TEXT("Wheat") || ID == TEXT("Carrot") || ID == TEXT("Wool") || ID == TEXT("Wood") || ID == TEXT("Stone")) Bag->QuickMove(Slot);
			}
			Bag->SelectHotbarSlot(0);
			Player->ToggleInventory();
		} });
		Steps.Add({ 1.0f, []() { Shot(TEXT("InventoryPanel")); } });
		Steps.Add({ 0.3f, [World]()
		{
			UInventoryWidget* Panel = nullptr;
			for (TObjectIterator<UInventoryWidget> It; It; ++It)
			{
				if (It->GetWorld() == World && It->IsInViewport()) { Panel = *It; break; }
			}
			APlayerCharacter* Player = FindPlayer(World);
			if (!Panel || !Player) return;
			// Half of the wood, carried with the pointer over the hotbar row.
			for (int32 Slot = UInventoryComponent::HotbarSize; Slot < Player->InventoryComponent->GetCapacity(); ++Slot)
			{
				const FInventoryStack Stack = Player->InventoryComponent->GetSlot(Slot);
				if (Stack.Item && Stack.Item->GetItemData().ItemID == TEXT("Wood")) { Panel->ClickSlot(Slot, true, false); break; }
			}
			if (GEngine && GEngine->GameViewport && FSlateApplication::IsInitialized())
			{
				if (const TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow())
				{
					const FVector2D Size = Window->GetClientSizeInScreen();
					FSlateApplication::Get().SetCursorPos(Window->GetPositionInScreen() + FVector2D(Size.X * 0.68f, Size.Y * 0.62f));
				}
			}
		} });
		Steps.Add({ 1.0f, []() { Shot(TEXT("InventoryCarry")); } });
		if (bQuit) Steps.Add({ 1.5f, [World]() { UKismetSystemLibrary::QuitGame(World, World->GetFirstPlayerController(), EQuitPreference::Quit, false); } });
		RunSteps(World, Steps);
	}

	void Landscape(UWorld* World, bool bQuit)
	{
		TArray<FStep> Steps;
		Steps.Add({ 1.0f, [World]() { StandAt(World, -200.0f, -210.0f, 0.0f); } });
		Steps.Add({ 4.0f, []() { Shot(TEXT("LandFarm")); } });
		Steps.Add({ 0.5f, [World]() { StandAt(World, -1700.0f, 1900.0f, 3.0f); } });
		Steps.Add({ 4.0f, []() { Shot(TEXT("LandWild")); } });
		Steps.Add({ 0.5f, [World]() { StandAt(World, -1700.0f, 1900.0f, -8.0f); } });
		Steps.Add({ 4.0f, []() { Shot(TEXT("LandWide")); } });
		Steps.Add({ 0.5f, [World]() { StandAt(World, 22800.0f, 1500.0f, -8.0f); } });
		Steps.Add({ 5.0f, []() { Shot(TEXT("LandEdge")); } });
		if (bQuit) Steps.Add({ 1.5f, [World]() { UKismetSystemLibrary::QuitGame(World, World->GetFirstPlayerController(), EQuitPreference::Quit, false); } });
		RunSteps(World, Steps);
	}

	void Orders(UWorld* World, bool bQuit)
	{
		AOrderBoard* Board = nullptr;
		for (TActorIterator<AOrderBoard> It(World); It; ++It)
		{
			Board = *It;
			break;
		}
		if (!Board)
		{
			UE_LOG(LogTemp, Warning, TEXT("Farm.Showcase: no order board in this level"));
			return;
		}
		TArray<FStep> Steps;
		Steps.Add({ 1.0f, [World, Board]() { StandBefore(FindPlayer(World), Board, 190.0f, 130.0f); } });
		Steps.Add({ 5.0f, []() { Shot(TEXT("OrderBoard")); } });
		Steps.Add({ 1.0f, [World]() { if (APlayerCharacter* Player = FindPlayer(World)) Player->OpenOrders(); } });
		Steps.Add({ 1.0f, []() { Shot(TEXT("OrderBoardPanel")); } });
		if (bQuit) Steps.Add({ 1.5f, [World]() { UKismetSystemLibrary::QuitGame(World, World->GetFirstPlayerController(), EQuitPreference::Quit, false); } });
		RunSteps(World, Steps);
	}

	// A farm a little way in reaches two milestones and a new rank, then opens the journal.
	void Milestones(UWorld* World, bool bQuit)
	{
		TArray<FStep> Steps;
		Steps.Add({ 1.0f, [World]()
		{
			APlayerCharacter* Player = FindPlayer(World);
			if (!Player || !Player->MilestonesComponent) return;
			Player->CloseMenus();
			Player->SkipGuide();
			UFarmMilestonesComponent* Milestones = Player->MilestonesComponent;
			Milestones->SetQuiet(true);
			if (Player->ProgressComponent) Player->ProgressComponent->SetProgress(34, 2600);
			Milestones->RestoreState({ { EFarmStat::CropsHarvested, 49 }, { EFarmStat::AnimalProducts, 17 },
				{ EFarmStat::GoodsMade, 4 }, { EFarmStat::BuildingsPlaced, 3 } }, {});
		} });
		Steps.Add({ 1.5f, [World]()
		{
			APlayerCharacter* Player = FindPlayer(World);
			if (!Player || !Player->MilestonesComponent) return;
			Player->MilestonesComponent->AddStat(EFarmStat::CropsHarvested, 1);
			Player->MilestonesComponent->AddStat(EFarmStat::GoodsMade, 1);
		} });
		Steps.Add({ 1.5f, []() { Shot(TEXT("Milestone")); } });
		Steps.Add({ 7.5f, []() { Shot(TEXT("RankUp")); } });
		Steps.Add({ 4.5f, [World]() { if (APlayerCharacter* Player = FindPlayer(World)) Player->ToggleJournal(); } });
		Steps.Add({ 1.0f, []() { Shot(TEXT("Journal")); } });
		if (bQuit) Steps.Add({ 1.5f, [World]() { UKismetSystemLibrary::QuitGame(World, World->GetFirstPlayerController(), EQuitPreference::Quit, false); } });
		RunSteps(World, Steps);
	}

	FAutoConsoleCommandWithWorldAndArgs GShowcaseCommand(
		TEXT("Farm.Showcase"),
		TEXT("Farm.Showcase <scene> [quit]: sets up a scene and saves screenshots to Saved/Showcase. Scenes: Orders, Milestones, Landscape, Inventory."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const FString Scene = Args.IsValidIndex(0) ? Args[0] : FString();
			const bool bQuit = Args.Contains(TEXT("quit"));
			if (Scene.Equals(TEXT("Orders"), ESearchCase::IgnoreCase)) Orders(World, bQuit);
			else if (Scene.Equals(TEXT("Milestones"), ESearchCase::IgnoreCase)) Milestones(World, bQuit);
			else if (Scene.Equals(TEXT("Landscape"), ESearchCase::IgnoreCase)) Landscape(World, bQuit);
			else if (Scene.Equals(TEXT("Inventory"), ESearchCase::IgnoreCase)) Inventory(World, bQuit);
			else UE_LOG(LogTemp, Warning, TEXT("Farm.Showcase: unknown scene '%s'"), *Scene);
		}));
}

#endif
