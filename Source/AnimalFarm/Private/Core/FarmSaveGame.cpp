#include "Core/FarmSaveGame.h"

#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Character/PlayerCharacter.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Components/FirstDayGuideComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemDataAsset.h"
#include "EngineUtils.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "Environment/FarmWeatherSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Placement/GridPlacement.h"
#include "Tilemap/TileGrid.h"

FString UFarmSaveGame::SlotName(int32 SlotIndex)
{
	return FString::Printf(TEXT("FarmSlot%d"), FMath::Clamp(SlotIndex, 0, NumSlots - 1));
}

bool UFarmSaveGame::SlotExists(int32 SlotIndex)
{
	return UGameplayStatics::DoesSaveGameExist(SlotName(SlotIndex), 0);
}

UFarmSaveGame* UFarmSaveGame::Peek(int32 SlotIndex)
{
	if (!SlotExists(SlotIndex)) return nullptr;
	return Cast<UFarmSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName(SlotIndex), 0));
}

bool UFarmSaveGame::DeleteSlot(int32 SlotIndex)
{
	if (!SlotExists(SlotIndex)) return false;
	UGameplayStatics::DeleteGameInSlot(SlotName(SlotIndex), 0);
	return true;
}

UFarmSaveGame* UFarmSaveGame::CaptureFrom(APlayerCharacter* Player)
{
	if (!Player) return nullptr;
	UFarmSaveGame* Save = NewObject<UFarmSaveGame>();
	Save->FormatVersion = CurrentFormat;
	Save->SavedAtUtc = FDateTime::UtcNow();
	Save->PlayerTransform = Player->GetActorTransform();
	if (const UWorld* World = Player->GetWorld()) Save->PlayTimeSeconds = World->GetTimeSeconds();
	if (const UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(Player))
	{
		Save->Day = Cycle->GetDay();
		Save->TimeOfDay = Cycle->GetTimeOfDay();
	}
	if (const UFarmWeatherSubsystem* Sky = UFarmWeatherSubsystem::Get(Player)) Save->Weather = static_cast<uint8>(Sky->GetWeather());
	if (const UCurrencyComponent* Wallet = Player->CurrencyComponent) Save->Money = Wallet->GetMoney();
	if (const UFarmProgressComponent* Progress = Player->ProgressComponent)
	{
		Save->TilesCleared = Progress->GetTilesCleared();
		Save->MoneyEarned = Progress->GetMoneyEarned();
	}
	if (const UFarmOrdersComponent* Board = Player->OrdersComponent)
	{
		Board->GetSaveState(Save->Orders, Save->OrdersCompleted, Save->OrdersMissed, Save->OrderSeed, Save->OrdersPostedDay);
		Save->bHasOrders = true;
	}
	if (const UFarmMilestonesComponent* Milestones = Player->MilestonesComponent)
	{
		Milestones->GetSaveState(Save->MilestoneCounts, Save->MilestonesReached);
	}
	if (const UFirstDayGuideComponent* Guide = Player->GuideComponent)
	{
		Save->GuideStep = static_cast<uint8>(Guide->GetCurrentStep());
		Save->bHasGuide = true;
	}
	if (const UInventoryComponent* Bags = Player->InventoryComponent)
	{
		Save->SelectedSlotIndex = Bags->GetSelectedSlot();
		Save->Stacks = SaveStacks(Bags);
	}
	if (UWorld* World = Player->GetWorld())
	{
		if (ATileGrid* Grid = Cast<ATileGrid>(UGameplayStatics::GetActorOfClass(World, ATileGrid::StaticClass())))
		{
			Save->TileGrid = Grid->SaveTileGrid();
			Save->bHasTileGrid = true;
		}
		Save->CaptureFarmActors(World);
	}
	return Save;
}

TArray<FFarmSavedStack> UFarmSaveGame::SaveStacks(const UInventoryComponent* Inventory)
{
	TArray<FFarmSavedStack> Result;
	if (!Inventory) return Result;
	const TArray<FInventoryStack> Slots = Inventory->GetSlots();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FInventoryStack& Stack = Slots[Index];
		if (!Stack.Item || Stack.Quantity <= 0) continue;
		FFarmSavedStack Saved;
		Saved.Item = FSoftObjectPath(Stack.Item);
		Saved.ItemID = Stack.Item->GetItemData().ItemID;
		Saved.Quantity = Stack.Quantity;
		Saved.Slot = Index;
		Result.Add(Saved);
	}
	return Result;
}

void UFarmSaveGame::LoadStacks(UInventoryComponent* Inventory, const TArray<FFarmSavedStack>& InStacks)
{
	if (!Inventory) return;
	// Empty it before refilling, so loading twice cannot stack up duplicates.
	const TArray<FInventoryStack> Existing = Inventory->GetSlots();
	for (int32 Index = 0; Index < Existing.Num(); ++Index)
	{
		if (Existing[Index].Quantity > 0) Inventory->RemoveFromSlot(Index, Existing[Index].Quantity);
	}
	// Stacks go back into their own slots first; anything without a slot, or that no longer
	// fits there, then fills the first room as before.
	TArray<TPair<UItemDataAsset*, int32>> Leftover;
	for (const FFarmSavedStack& Saved : InStacks)
	{
		if (Saved.Quantity <= 0) continue;
		// A stack whose asset has been deleted or moved since the save is skipped rather
		// than failing the whole load.
		UItemDataAsset* Item = Cast<UItemDataAsset>(Saved.Item.TryLoad());
		if (!Item) continue;
		const int32 Placed = Saved.Slot >= 0 ? Inventory->AddItemsToSlot(Saved.Slot, Item, Saved.Quantity) : 0;
		if (Placed < Saved.Quantity) Leftover.Emplace(Item, Saved.Quantity - Placed);
	}
	for (const TPair<UItemDataAsset*, int32>& Rest : Leftover) Inventory->AddItems(Rest.Key, Rest.Value);
}

void UFarmSaveGame::CaptureFarmActors(UWorld* World)
{
	if (!World) return;
	bHasFarmActors = true;
	if (const AGridPlacement* Placement = Cast<AGridPlacement>(UGameplayStatics::GetActorOfClass(World, AGridPlacement::StaticClass())))
	{
		for (const AGridPlacement::FPlacedBuilding& Placed : Placement->GetPlacedBuildings())
		{
			FFarmSavedBuilding Saved;
			Saved.ID = Placed.ID;
			Saved.Origin = Placed.Origin;
			Saved.Size = Placed.Size;
			if (const AActor* Actor = Placed.Actor.Get())
			{
				Saved.Storage = SaveStacks(Actor->FindComponentByClass<UStorageComponent>());
			}
			Buildings.Add(Saved);
		}
	}
	for (TActorIterator<AFarmAnimal> It(World); It; ++It)
	{
		const AFarmAnimal* Animal = *It;
		FFarmSavedAnimal Saved;
		Saved.Class = FSoftClassPath(Animal->GetClass());
		Saved.Transform = Animal->GetActorTransform();
		Saved.Stage = static_cast<uint8>(Animal->GetStage());
		Saved.DaysFed = Animal->GetDaysFed();
		Saved.bFedToday = Animal->IsFedToday();
		Saved.bProductReady = Animal->HasProductReady();
		Saved.MealsTowardProduct = Animal->GetMealsTowardProduct();
		if (const AAnimalPen* Pen = Animal->GetPen())
		{
			Saved.bHasPen = true;
			Saved.PenLocation = Pen->GetActorLocation();
		}
		Animals.Add(Saved);
	}
}

void UFarmSaveGame::ApplyFarmActors(UWorld* World) const
{
	if (!World || !bHasFarmActors) return;

	// Buildings first, so the animals' pens are standing when the animals come back.
	if (AGridPlacement* Placement = Cast<AGridPlacement>(UGameplayStatics::GetActorOfClass(World, AGridPlacement::StaticClass())))
	{
		Placement->RemoveAllBuildings();
		for (const FFarmSavedBuilding& Saved : Buildings)
		{
			AActor* Actor = Placement->RestoreBuilding(Saved.ID, Saved.Origin, Saved.Size);
			if (Actor) LoadStacks(Actor->FindComponentByClass<UStorageComponent>(), Saved.Storage);
		}
	}

	// The save lists every animal, the level's own included, so the ones there now go.
	TArray<AFarmAnimal*> Existing;
	for (TActorIterator<AFarmAnimal> It(World); It; ++It) Existing.Add(*It);
	for (AFarmAnimal* Animal : Existing)
	{
		if (AAnimalPen* Pen = Animal->GetPen()) Pen->RemoveAnimal(Animal);
		Animal->Destroy();
	}

	for (const FFarmSavedAnimal& Saved : Animals)
	{
		UClass* Class = Saved.Class.TryLoadClass<AFarmAnimal>();
		if (!Class) continue;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		AFarmAnimal* Animal = World->SpawnActor<AFarmAnimal>(Class, Saved.Transform, Params);
		if (!Animal) continue;
		Animal->RestoreState(static_cast<EAnimalStage>(Saved.Stage), Saved.DaysFed, Saved.bFedToday, Saved.bProductReady, Saved.MealsTowardProduct);
		if (Saved.bHasPen)
		{
			if (AAnimalPen* Pen = AAnimalPen::FindPenAt(World, Saved.PenLocation)) Pen->AddAnimal(Animal);
		}
	}
}

bool UFarmSaveGame::SaveToSlot(APlayerCharacter* Player, int32 SlotIndex)
{
	UFarmSaveGame* Save = CaptureFrom(Player);
	if (!Save) return false;
	return UGameplayStatics::SaveGameToSlot(Save, SlotName(SlotIndex), 0);
}

bool UFarmSaveGame::ApplyTo(APlayerCharacter* Player) const
{
	if (!Player) return false;
	UCurrencyComponent* Wallet = Player->CurrencyComponent;
	UInventoryComponent* Bags = Player->InventoryComponent;
	if (!Wallet || !Bags) return false;

	// The wallet deliberately has no setter, so close the gap with the normal operations.
	const int64 Difference = static_cast<int64>(Money) - static_cast<int64>(Wallet->GetMoney());
	// Other counts change below before the milestones are restored: none of that pays or announces.
	UFarmMilestonesComponent* Milestones = Player->MilestonesComponent;
	if (Milestones) Milestones->SetQuiet(true);
	if (Difference > 0) Wallet->AddMoney(Difference);
	else if (Difference < 0) Wallet->TrySpend(-Difference);
	if (UFarmProgressComponent* Progress = Player->ProgressComponent) Progress->SetProgress(TilesCleared, MoneyEarned);

	LoadStacks(Bags, Stacks);
	if (SelectedSlotIndex != INDEX_NONE) Bags->SelectSlot(SelectedSlotIndex);
	// Saves written before the position was captured hold the identity; leave the player where they are.
	if (!PlayerTransform.Equals(FTransform::Identity))
	{
		Player->SetActorTransform(PlayerTransform, false, nullptr, ETeleportType::TeleportPhysics);
	}
	// Slots saved before the grid was included have nothing to restore, so leave the grid alone.
	if (bHasTileGrid)
	{
		if (ATileGrid* Grid = Cast<ATileGrid>(UGameplayStatics::GetActorOfClass(Player->GetWorld(), ATileGrid::StaticClass())))
		{
			Grid->Clear();
			Grid->LoadTileGrid(TileGrid);
		}
	}
	ApplyFarmActors(Player->GetWorld());
	// Slots from before the day/night cycle (format 3 and older) never had a real clock.
	if (FormatVersion >= 4)
	{
		if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(Player)) Cycle->RestoreTime(Day, TimeOfDay);
	}
	if (UFarmWeatherSubsystem* Sky = UFarmWeatherSubsystem::Get(Player))
	{
		// Older slots never saved the weather: roll the saved day's again.
		if (FormatVersion >= 9 && Weather <= static_cast<uint8>(EFarmWeather::Snow)) Sky->SetWeather(static_cast<EFarmWeather>(Weather));
		else Sky->StartDay(Day);
		Sky->SnapVisuals();
	}
	if (UFarmOrdersComponent* Board = Player->OrdersComponent)
	{
		if (bHasOrders) Board->RestoreState(Orders, OrdersCompleted, OrdersMissed, OrderSeed, OrdersPostedDay);
		// A slot from before the order board: clear the new game's board and post the day's own.
		else
		{
			Board->RestoreState({}, 0, 0, 0, 0);
			Board->PostOrders(Day);
		}
	}
	if (Milestones) Milestones->RestoreState(MilestoneCounts, MilestonesReached);
	// After the inventory, since holding seeds skips the shop prompt.
	if (UFirstDayGuideComponent* Guide = Player->GuideComponent)
	{
		// A slot from before the step was saved: anyone who has got going doesn't need the prompts.
		const bool bUnderway = Day > 1 || TilesCleared > 0 || MoneyEarned > 0;
		if (bHasGuide) Guide->RestoreStep(static_cast<EGuideStep>(GuideStep));
		else Guide->RestoreStep(bUnderway ? EGuideStep::Finished : EGuideStep::ClearTile);
	}
	return true;
}

FText UFarmSaveGame::DescribeSlot() const
{
	return FText::Format(NSLOCTEXT("FarmSave", "SlotSummary", "Day {0}  -  ${1}"),
		FText::AsNumber(Day), FText::AsNumber(Money));
}

FText UFarmSaveGame::DescribeSaveTime() const
{
	if (SavedAtUtc.GetTicks() == 0) return FText::GetEmpty();
	// Local by the computer's own clock. AsDateTime would otherwise convert it a second time, and its
	// own time zone tables can be out of date.
	const FDateTime Local = SavedAtUtc + (FDateTime::Now() - FDateTime::UtcNow());
	return FText::AsDateTime(Local, EDateTimeStyle::Short, EDateTimeStyle::Short, FText::GetInvariantTimeZone());
}
