#pragma once


#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Tilemap/TileGrid.h"   // FTileGridSaveData is a by-value UPROPERTY, so it needs the full type
#include "Components/FarmOrdersComponent.h"   // FFarmOrder too
#include "Components/FarmMilestonesComponent.h"   // EFarmStat
#include "FarmSaveGame.generated.h"


class APlayerCharacter;
class UInventoryComponent;
class UWorld;

// One inventory stack as it sits on disk. The item is stored by asset path so a save does
// not need the item catalog to be loaded, with the ID kept alongside it for display and
// for recognising a stack whose asset has since moved.
USTRUCT()
struct ANIMALFARM_API FFarmSavedStack
{
	GENERATED_BODY()

	UPROPERTY()
	FSoftObjectPath Item;

	UPROPERTY()
	FName ItemID;

	UPROPERTY()
	int32 Quantity = 0;

	// The slot it was in, so the hotbar layout comes back as it was. -1 (saves before format 8):
	// put it wherever it fits.
	UPROPERTY()
	int32 Slot = INDEX_NONE;
};

// A building or pen placed in build mode. Its plot is saved with the tile grid; this brings
// back the actor on it and whatever its storage held.
USTRUCT()
struct ANIMALFARM_API FFarmSavedBuilding
{
	GENERATED_BODY()

	// The build option it was placed as (AnimalPen, BarnBlueprint, ...).
	UPROPERTY()
	FName ID;

	UPROPERTY()
	FIntPoint Origin = FIntPoint::ZeroValue;

	UPROPERTY()
	FIntPoint Size = FIntPoint::ZeroValue;

	// A barn's or a farmhand workstation's storage.
	UPROPERTY()
	TArray<FFarmSavedStack> Storage;
};

// A farm animal: where it stands, how grown it is, and today's feeding.
USTRUCT()
struct ANIMALFARM_API FFarmSavedAnimal
{
	GENERATED_BODY()

	UPROPERTY()
	FSoftClassPath Class;

	UPROPERTY()
	FTransform Transform = FTransform::Identity;

	UPROPERTY()
	uint8 Stage = 0;

	UPROPERTY()
	int32 DaysFed = 0;

	UPROPERTY()
	bool bFedToday = false;

	UPROPERTY()
	bool bProductReady = false;

	// An adult's meals towards its next product (#36). Slots before version 5 load 0.
	UPROPERTY()
	int32 MealsTowardProduct = 0;

	// The centre of its pen, which finds the pen again after a load (placed pens come back
	// in the same spot, and the level's own pens never move). Unset: it had no pen.
	UPROPERTY()
	bool bHasPen = false;

	UPROPERTY()
	FVector PenLocation = FVector::ZeroVector;
};

// A single save slot. Covers the farm state: the wallet, the player inventory, where the
// player was standing, tiles, plots, placed buildings with their storage, and animals.
UCLASS()
class ANIMALFARM_API UFarmSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	// How many slots the save and load screens offer.
	static constexpr int32 NumSlots = 3;

	// Engine slot name for a zero-based slot index.
	static FString SlotName(int32 SlotIndex);

	static bool SlotExists(int32 SlotIndex);

	// Reads a slot's header without applying it, for the slot list. Null when empty.
	static UFarmSaveGame* Peek(int32 SlotIndex);

	static bool DeleteSlot(int32 SlotIndex);

	// Captures the player's state into a new save object. Null if there is nothing to read.
	static UFarmSaveGame* CaptureFrom(APlayerCharacter* Player);

	// Captures and writes in one step.
	static bool SaveToSlot(APlayerCharacter* Player, int32 SlotIndex);

	// Puts this save's money and inventory back onto the player. Returns false if the
	// player is missing the components it needs.
	bool ApplyTo(APlayerCharacter* Player) const;

	// "Day 4 - $320" for the slot list.
	FText DescribeSlot() const;

	// Local-time stamp for the slot list, or an empty text for an unwritten slot.
	FText DescribeSaveTime() const;

	UPROPERTY()
	int32 Money = 0;

	UPROPERTY()
	int32 Day = 1;

	// Hours since midnight (#37). Only restored from format 4 on; older slots keep the clock.
	UPROPERTY()
	float TimeOfDay = 7.0f;

	// Today's weather (EFarmWeather). Format 8 and older roll it again for the saved day.
	UPROPERTY()
	uint8 Weather = 0;

	// Progression (#50): what unlocks blueprints in the shop. Older saves load these as zero.
	UPROPERTY()
	int32 TilesCleared = 0;

	UPROPERTY()
	int32 MoneyEarned = 0;

	UPROPERTY()
	float PlayTimeSeconds = 0.0f;

	UPROPERTY()
	FDateTime SavedAtUtc = FDateTime(0);

	UPROPERTY()
	TArray<FFarmSavedStack> Stacks;

	UPROPERTY()
	int32 SelectedSlotIndex = INDEX_NONE;

	UPROPERTY()
	FTransform PlayerTransform = FTransform::Identity;
	
	// The tile grid: placed tiles, plots and crop growth. Only meaningful when bHasTileGrid is
	// set, so slots written before the grid was saved leave the current grid alone on load.
	UPROPERTY()
	FTileGridSaveData TileGrid;

	UPROPERTY()
	bool bHasTileGrid = false;

	// Placed buildings and every animal (format 3). Only meaningful when bHasFarmActors is
	// set, so older slots leave the level's pens and animals as they are.
	UPROPERTY()
	TArray<FFarmSavedBuilding> Buildings;

	UPROPERTY()
	TArray<FFarmSavedAnimal> Animals;

	UPROPERTY()
	bool bHasFarmActors = false;

	// The order board (format 6): open orders, how many were filled and missed, and what
	// picks the next ones. Older slots post fresh orders for their day instead.
	UPROPERTY()
	TArray<FFarmOrder> Orders;

	UPROPERTY()
	int32 OrdersCompleted = 0;

	UPROPERTY()
	int32 OrdersMissed = 0;

	UPROPERTY()
	int32 OrderSeed = 0;

	UPROPERTY()
	int32 OrdersPostedDay = 0;

	UPROPERTY()
	bool bHasOrders = false;

	// Milestones (format 7): the counts the milestones keep themselves, and which were reached.
	// Older slots count from zero, and quietly reach whatever the farm already meets.
	UPROPERTY()
	TMap<EFarmStat, int64> MilestoneCounts;

	UPROPERTY()
	TArray<FName> MilestonesReached;

	// The first-day prompts (format 10): the EGuideStep they were on. Only meaningful when
	// bHasGuide is set; older slots go by what the farm has done instead.
	UPROPERTY()
	uint8 GuideStep = 0;

	UPROPERTY()
	bool bHasGuide = false;

	// The format a new save is written in.
	static constexpr int32 CurrentFormat = 10;

	// The format this slot was written in. A save leaves out values that equal their default, so
	// slots from formats that were the default at the time hold no version at all and read as this
	// one. Keep it at 9 and raise CurrentFormat instead.
	UPROPERTY()
	int32 FormatVersion = 9;

	// Stacks as saved, and back into a storage or inventory (emptied first).
	static TArray<FFarmSavedStack> SaveStacks(const UInventoryComponent* Inventory);
	static void LoadStacks(UInventoryComponent* Inventory, const TArray<FFarmSavedStack>& Stacks);

private:
	void CaptureFarmActors(UWorld* World);
	void ApplyFarmActors(UWorld* World) const;
};
