#include "Core/FarmSaveGame.h"

#include "Character/PlayerCharacter.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemDataAsset.h"
#include "Kismet/GameplayStatics.h"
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
	Save->SavedAtUtc = FDateTime::UtcNow();
	Save->PlayerTransform = Player->GetActorTransform();
	if (const UWorld* World = Player->GetWorld()) Save->PlayTimeSeconds = World->GetTimeSeconds();
	// There is no day counter in the game yet, so Day stays at its default of 1 and the
	// slot list reads "Day 1" until one exists.
	if (const UCurrencyComponent* Wallet = Player->CurrencyComponent) Save->Money = Wallet->GetMoney();
	if (const UFarmProgressComponent* Progress = Player->ProgressComponent)
	{
		Save->TilesCleared = Progress->GetTilesCleared();
		Save->MoneyEarned = Progress->GetMoneyEarned();
	}
	if (const UInventoryComponent* Bags = Player->InventoryComponent)
	{
		Save->SelectedSlotIndex = Bags->GetSelectedSlot();
		for (const FInventoryStack& Stack : Bags->GetSlots())
		{
			if (!Stack.Item || Stack.Quantity <= 0) continue;
			FFarmSavedStack Saved;
			Saved.Item = FSoftObjectPath(Stack.Item);
			Saved.ItemID = Stack.Item->GetItemData().ItemID;
			Saved.Quantity = Stack.Quantity;
			Save->Stacks.Add(Saved);
		}
	}
	if (UWorld* World = Player->GetWorld())
	{
		if (ATileGrid* Grid = Cast<ATileGrid>(UGameplayStatics::GetActorOfClass(World, ATileGrid::StaticClass())))
		{
			Save->TileGrid = Grid->SaveTileGrid();
			Save->bHasTileGrid = true;
		}
	}
	return Save;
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
	if (Difference > 0) Wallet->AddMoney(Difference);
	else if (Difference < 0) Wallet->TrySpend(-Difference);
	if (UFarmProgressComponent* Progress = Player->ProgressComponent) Progress->SetProgress(TilesCleared, MoneyEarned);

	// Empty the bags before refilling them, so loading twice cannot stack up duplicates.
	const TArray<FInventoryStack> Existing = Bags->GetSlots();
	for (int32 Index = 0; Index < Existing.Num(); ++Index)
	{
		if (Existing[Index].Quantity > 0) Bags->RemoveFromSlot(Index, Existing[Index].Quantity);
	}
	for (const FFarmSavedStack& Saved : Stacks)
	{
		if (Saved.Quantity <= 0) continue;
		// A stack whose asset has been deleted or moved since the save is skipped rather
		// than failing the whole load.
		if (UItemDataAsset* Item = Cast<UItemDataAsset>(Saved.Item.TryLoad()))
		{
			Bags->AddItems(Item, Saved.Quantity);
		}
	}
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
	const FDateTime Local = SavedAtUtc + (FDateTime::Now() - FDateTime::UtcNow());
	return FText::AsDateTime(Local, EDateTimeStyle::Short, EDateTimeStyle::Short);
}
