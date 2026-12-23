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
#include "Environment/FarmDayCycleSubsystem.h"
#include "Environment/FarmWeatherSubsystem.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "Interactable/OrderBoard.h"
#include "NPC/Farmhand.h"
#include "NPC/FarmhandWorkstation.h"
#include "NPC/Shopkeeper.h"
#include "Placement/GridPlacement.h"
#include "Tilemap/TileGrid.h"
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

	// Jumps to a day (so its season) with a set weather, the look snapped straight to it.
	void SetSeasonDay(UWorld* World, int32 Day, EFarmWeather Weather)
	{
		UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(World);
		UFarmWeatherSubsystem* Sky = UFarmWeatherSubsystem::Get(World);
		if (!Cycle || !Sky) return;
		Cycle->RestoreTime(Day, Cycle->GetTimeOfDay());
		Sky->SetWeather(Weather);
		Sky->SnapVisuals();
	}

	// The same corner of the farm through the year, then rain and a snowy day up close.
	void Seasons(UWorld* World, bool bQuit)
	{
		const int32 Length = UFarmWeatherSubsystem::GetSeasonLength();
		struct FShotDay { int32 Day; EFarmWeather Weather; const TCHAR* Name; };
		const TArray<FShotDay> Days = {
			{ 3, EFarmWeather::Sunny, TEXT("SeasonSpring") },
			{ Length + 3, EFarmWeather::Sunny, TEXT("SeasonSummer") },
			{ 2 * Length + 3, EFarmWeather::Sunny, TEXT("SeasonAutumn") },
			{ 3 * Length + 3, EFarmWeather::Snow, TEXT("SeasonWinter") },
			{ 4, EFarmWeather::Rain, TEXT("WeatherRain") },
			{ Length + 5, EFarmWeather::Storm, TEXT("WeatherStorm") },
		};
		TArray<FStep> Steps;
		Steps.Add({ 1.0f, [World]() { StandAt(World, -1700.0f, 1900.0f, -6.0f); } });
		// Let the shaders for every season finish compiling first.
		Steps.Add({ 1.0f, [World]() { for (const int32 Day : { 10, 17, 24 }) SetSeasonDay(World, Day, EFarmWeather::Snow); } });
		Steps.Add({ 20.0f, []() {} });
		for (const FShotDay& Shown : Days)
		{
			Steps.Add({ 0.5f, [World, Shown]() { SetSeasonDay(World, Shown.Day, Shown.Weather); } });
			Steps.Add({ 3.0f, [Shown]() { Shot(Shown.Name); } });
		}
		// The morning summer starts, with its banner.
		Steps.Add({ 0.5f, [World, Length]()
		{
			SetSeasonDay(World, Length, EFarmWeather::Sunny);
			if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(World))
			{
				Cycle->bAutosave = false;
				Cycle->SkipToNextMorning();
			}
			if (UFarmWeatherSubsystem* Sky = UFarmWeatherSubsystem::Get(World)) Sky->SnapVisuals();
		} });
		Steps.Add({ 1.5f, []() { Shot(TEXT("SeasonBanner")); } });
		if (bQuit) Steps.Add({ 1.5f, [World]() { UKismetSystemLibrary::QuitGame(World, World->GetFirstPlayerController(), EQuitPreference::Quit, false); } });
		RunSteps(World, Steps);
	}

	// Winter: a greenhouse and an outdoor field beside it, both sown the same morning. Under
	// glass the wheat is coming up; outside the wheat rests and the hardy carrots creep along.
	void GreenhouseScene(UWorld* World, bool bQuit)
	{
		TArray<FStep> Steps;
		Steps.Add({ 1.0f, [World]() { StandAt(World, -1700.0f, 1900.0f, -3.0f); } });
		Steps.Add({ 1.0f, [World]()
		{
			AGridPlacement* Placement = nullptr;
			for (TActorIterator<AGridPlacement> It(World); It; ++It) Placement = *It;
			APlayerCharacter* Player = FindPlayer(World);
			ATileGrid* Grid = nullptr;
			for (TActorIterator<ATileGrid> It(World); It; ++It) Grid = *It;
			if (!Grid || !Player)
			{
				UE_LOG(LogTemp, Warning, TEXT("Farm.Showcase: no grid placement in this level"));
				return;
			}
			const FIntPoint Here = Placement->WorldToCell(Player->GetActorLocation());
			const FIntPoint HouseAt = Here + FIntPoint(-5, -1);
			const FIntPoint FieldAt = Here + FIntPoint(1, -1);
			for (int32 X = -6; X <= 6; ++X)
			{
				for (int32 Y = -2; Y <= 3; ++Y) Placement->ClearTile(Here + FIntPoint(X, Y), nullptr);
			}
			FBuildOption House;
			House.ID = TEXT("GreenhouseBlueprint");
			FBuildOption Field;
			Field.ID = TEXT("Farmland");
			Field.bIsPlot = true;
			Placement->Place(House, HouseAt, FIntPoint(4, 3));
			Placement->Place(Field, FieldAt, FIntPoint(4, 3));
			SetSeasonDay(World, 3 * UFarmWeatherSubsystem::GetSeasonLength() + 3, EFarmWeather::Snow);
			for (int32 X = 0; X < 4; ++X)
			{
				for (int32 Y = 0; Y < 3; ++Y)
				{
					const FIntPoint Inside = HouseAt + FIntPoint(X, Y);
					const FIntPoint Outside = FieldAt + FIntPoint(X, Y);
					Grid->PlantAt(Inside, (X + Y) % 2 == 0 ? Wheat : Carrots);
					Grid->PlantAt(Outside, X < 2 ? Wheat : Carrots);
					Grid->WaterAt(Inside);
					Grid->WaterAt(Outside);
				}
			}
			Grid->UpdateTiles(2.6f);
			// Stand in the gap between the two, so both are in view.
			const FVector Between = (Placement->CellToWorld(Here + FIntPoint(-2, 0)) + Placement->CellToWorld(Here + FIntPoint(-1, 0))) * 0.5f;
			Player->SetActorLocation(Between + FVector(0.0f, 0.0f, 120.0f));
		} });
		// Long enough for the milestone banner the building earns to fade.
		Steps.Add({ 9.0f, []() { Shot(TEXT("GreenhouseWinter")); } });
		// Inside, among the crops.
		Steps.Add({ 0.5f, [World]()
		{
			APlayerCharacter* Player = FindPlayer(World);
			if (!Player) return;
			Player->SetActorLocation(Player->GetActorLocation() + FVector(-640.0f, 0.0f, 0.0f));
			Player->ZoomCamera(4.0f);
		} });
		Steps.Add({ 2.0f, []() { Shot(TEXT("GreenhouseClose")); } });
		if (bQuit) Steps.Add({ 1.5f, [World]() { UKismetSystemLibrary::QuitGame(World, World->GetFirstPlayerController(), EQuitPreference::Quit, false); } });
		RunSteps(World, Steps);
	}

	// A small farmyard: the buildings in their models along a cobbled road, with gravel paths to
	// their doors and decorations on the near side.
	void FarmyardScene(UWorld* World, bool bQuit)
	{
		TArray<FStep> Steps;
		Steps.Add({ 1.0f, [World]() { StandAt(World, -1700.0f, 1900.0f, -6.0f); } });
		Steps.Add({ 1.0f, [World]()
		{
			AGridPlacement* Placement = nullptr;
			for (TActorIterator<AGridPlacement> It(World); It; ++It) Placement = *It;
			APlayerCharacter* Player = FindPlayer(World);
			if (!Placement || !Player)
			{
				UE_LOG(LogTemp, Warning, TEXT("Farm.Showcase: no grid placement in this level"));
				return;
			}
			const FIntPoint Here = Placement->WorldToCell(Player->GetActorLocation());
			for (int32 X = -8; X <= 9; ++X)
			{
				for (int32 Y = -10; Y <= 10; ++Y) Placement->ClearTile(Here + FIntPoint(X, Y), nullptr);
			}
			auto Put = [&](const TCHAR* ID, int32 X, int32 Y, int32 SizeX, int32 SizeY, bool bPlot = false)
			{
				FBuildOption Option;
				Option.ID = ID;
				Option.bIsPlot = bPlot;
				FText Why;
				Placement->CanPlace(Option, Here + FIntPoint(X, Y), FIntPoint(SizeX, SizeY), Why);
				if (!Placement->Place(Option, Here + FIntPoint(X, Y), FIntPoint(SizeX, SizeY)))
				{
					UE_LOG(LogTemp, Warning, TEXT("Farm.Showcase: couldn't place %s at %d,%d: %s"), ID, X, Y, *Why.ToString());
				}
			};
			Put(TEXT("CobblestoneRoad"), 0, -9, 1, 12, true);
			Put(TEXT("CobblestoneRoad"), 0, 3, 1, 7, true);
			Put(TEXT("GravelPath"), 1, -8, 1, 2, true);
			Put(TEXT("GravelPath"), 1, 7, 1, 2, true);
			Put(TEXT("BarnBlueprint"), 2, -9, 4, 3);
			Put(TEXT("WarehouseBlueprint"), 2, 6, 5, 4);
			Put(TEXT("DecorSilo"), 2, 0, 2, 2);
			Put(TEXT("MillBlueprint"), 2, 2, 2, 2);
			Put(TEXT("DecorShed"), -7, -4, 3, 3);
			Put(TEXT("DecorWindPump"), 5, 2, 2, 2);
			Put(TEXT("DecorWaterTower"), 7, -1, 2, 2);
			Put(TEXT("ShippingCartBlueprint"), -2, -8, 2, 1);
			Put(TEXT("DecorChickenCoop"), -4, -5, 2, 2);
			Put(TEXT("DecorFountain"), -3, -1, 2, 2);
			Put(TEXT("DecorLantern"), -1, -3, 1, 1);
			Put(TEXT("DecorLantern"), -1, 2, 1, 1);
			Put(TEXT("DecorBench"), -1, -5, 1, 1);
			Put(TEXT("DecorRock"), -5, -8, 1, 1);
			Put(TEXT("DecorTree"), -3, 4, 1, 1);
			Put(TEXT("DecorTree"), -5, 6, 1, 1);
			Put(TEXT("DecorWell"), -2, 6, 1, 1);
			Put(TEXT("DecorHedge"), -1, 7, 1, 1);
			Put(TEXT("DecorHedge"), -1, 8, 1, 1);
			Put(TEXT("CheesePressBlueprint"), -5, 1, 1, 1);
			Put(TEXT("SprinklerBlueprint"), -4, 1, 1, 1);
			Put(TEXT("LoomBlueprint"), -6, 2, 2, 1);
			Put(TEXT("FeedTroughBlueprint"), -6, -1, 2, 1);
			Put(TEXT("FarmhandWorkstationBlueprint"), -4, 3, 2, 1);
			Player->SetActorLocation(Placement->CellToWorld(Here + FIntPoint(0, -1)) + FVector(0.0f, 0.0f, 120.0f));
			// Higher than players can zoom out, so the whole yard is in one shot.
			Player->MaxZoom = 3400.0f;
			Player->ZoomCamera(-20.0f);
		} });
		Steps.Add({ 24.0f, []() { Shot(TEXT("Farmyard")); } });
		Steps.Add({ 0.5f, [World]()
		{
			APlayerCharacter* Player = FindPlayer(World);
			if (!Player) return;
			Player->SetActorLocation(Player->GetActorLocation() + FVector(-500.0f, 800.0f, 0.0f));
			Player->MaxZoom = 1800.0f;
			Player->ZoomCamera(10.0f);
		} });
		Steps.Add({ 2.0f, []() { Shot(TEXT("FarmyardClose")); } });
		Steps.Add({ 0.5f, [World]()
		{
			// The workshop buildings, at the near left of the yard.
			if (APlayerCharacter* Player = FindPlayer(World)) Player->SetActorLocation(Player->GetActorLocation() + FVector(-1100.0f, -200.0f, 0.0f));
		} });
		Steps.Add({ 2.0f, []() { Shot(TEXT("FarmyardWorkshops")); } });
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

	// Close-ups of the people: the shopkeeper, a farmhand, then the player moving and doing each
	// tool action.
	void People(UWorld* World, bool bQuit)
	{
		// Holds the player at Speed for Seconds. They face the camera's right, so the stride shows.
		auto Move = [World](float Speed, float Seconds, bool bJump)
		{
			TWeakObjectPtr<APlayerCharacter> Player(FindPlayer(World));
			if (!Player.IsValid()) return;
			Player->GetCharacterMovement()->MaxWalkSpeed = Speed;
			if (bJump) Player->Jump();
			TSharedRef<float> Left = MakeShared<float>(Seconds);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Player, Left](float DeltaTime)
			{
				*Left -= DeltaTime;
				if (!Player.IsValid() || *Left <= 0.0f) return false;
				Player->AddMovementInput(FRotator(0.0f, Player->CameraYaw + 90.0f, 0.0f).Vector());
				return true;
			}));
		};

		TArray<FStep> Steps;
		Steps.Add({ 1.0f, [World]()
		{
			APlayerCharacter* Player = FindPlayer(World);
			TActorIterator<AShopkeeper> Keeper(World);
			if (!Player || !Keeper) return;
			Player->MinZoom = 420.0f;
			StandBefore(Player, *Keeper, 260.0f, 60.0f);
			Keeper->Greet(Player);
			// Greeting opens the shop. Put it away to see the wave.
			Player->CloseGameplayPanel();
			if (USpringArmComponent* Boom = Player->FindComponentByClass<USpringArmComponent>()) Boom->SetRelativeRotation(FRotator(-28.0f, Player->CameraYaw, 0.0f));
		} });
		Steps.Add({ 1.0f, []() { Shot(TEXT("PeopleShopkeeper")); } });
		Steps.Add({ 1.0f, [World]()
		{
			APlayerCharacter* Player = FindPlayer(World);
			if (!Player) return;
			const FVector Place = Player->GetActorLocation() + FVector(-700.0f, 0.0f, -80.0f);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AFarmhandWorkstation* Station = World->SpawnActor<AFarmhandWorkstation>(Place, FRotator(0.0f, 180.0f, 0.0f), Params);
			if (!Station || Station->GetFarmhands().IsEmpty()) return;
			StandBefore(Player, Station->GetFarmhands()[0], 130.0f, 60.0f);
		} });
		Steps.Add({ 2.0f, []() { Shot(TEXT("PeopleFarmhand")); } });
		Steps.Add({ 0.5f, [Move]() { Move(160.0f, 1.2f, false); } });
		Steps.Add({ 0.9f, []() { Shot(TEXT("PeopleWalk")); } });
		Steps.Add({ 1.0f, [Move]() { Move(600.0f, 0.9f, false); } });
		Steps.Add({ 0.7f, []() { Shot(TEXT("PeopleRun")); } });
		Steps.Add({ 1.0f, [Move]() { Move(300.0f, 0.6f, true); } });
		Steps.Add({ 0.4f, []() { Shot(TEXT("PeopleJump")); } });
		for (const TPair<EFarmToolAction, FString>& Pair : TArray<TPair<EFarmToolAction, FString>>{
			{ EFarmToolAction::Clear, TEXT("PeopleHoe") }, { EFarmToolAction::Water, TEXT("PeopleWater") },
			{ EFarmToolAction::Plant, TEXT("PeoplePlant") }, { EFarmToolAction::Harvest, TEXT("PeopleHarvest") },
			{ EFarmToolAction::Feed, TEXT("PeopleInteract") } })
		{
			const EFarmToolAction Action = Pair.Key;
			const FString Name = Pair.Value;
			Steps.Add({ 2.5f, [World, Action]()
			{
				APlayerCharacter* Player = FindPlayer(World);
				const TObjectPtr<UAnimSequenceBase>* Clip = Player ? Player->ActionAnimations.Find(Action) : nullptr;
				if (Clip) Player->PlayActionAnimation(*Clip);
			} });
			Steps.Add({ Action == EFarmToolAction::Clear ? 0.25f : 0.7f, [Name]() { Shot(Name); } });
		}
		if (bQuit) Steps.Add({ 1.5f, [World]() { UKismetSystemLibrary::QuitGame(World, World->GetFirstPlayerController(), EQuitPreference::Quit, false); } });
		RunSteps(World, Steps);
	}

	FAutoConsoleCommandWithWorldAndArgs GShowcaseCommand(
		TEXT("Farm.Showcase"),
		TEXT("Farm.Showcase <scene> [quit]: sets up a scene and saves screenshots to Saved/Showcase. Scenes: Orders, Milestones, Landscape, Inventory, Seasons, Greenhouse, Farmyard, People."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const FString Scene = Args.IsValidIndex(0) ? Args[0] : FString();
			const bool bQuit = Args.Contains(TEXT("quit"));
			if (Scene.Equals(TEXT("Orders"), ESearchCase::IgnoreCase)) Orders(World, bQuit);
			else if (Scene.Equals(TEXT("Milestones"), ESearchCase::IgnoreCase)) Milestones(World, bQuit);
			else if (Scene.Equals(TEXT("Landscape"), ESearchCase::IgnoreCase)) Landscape(World, bQuit);
			else if (Scene.Equals(TEXT("Inventory"), ESearchCase::IgnoreCase)) Inventory(World, bQuit);
			else if (Scene.Equals(TEXT("Seasons"), ESearchCase::IgnoreCase)) Seasons(World, bQuit);
			else if (Scene.Equals(TEXT("Greenhouse"), ESearchCase::IgnoreCase)) GreenhouseScene(World, bQuit);
			else if (Scene.Equals(TEXT("Farmyard"), ESearchCase::IgnoreCase)) FarmyardScene(World, bQuit);
			else if (Scene.Equals(TEXT("People"), ESearchCase::IgnoreCase)) People(World, bQuit);
			else UE_LOG(LogTemp, Warning, TEXT("Farm.Showcase: unknown scene '%s'"), *Scene);
		}));
}

#endif
