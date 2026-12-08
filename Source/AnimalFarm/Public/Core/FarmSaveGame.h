#pragma once


#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Tilemap/TileGrid.h"   // FTileGridSaveData is a by-value UPROPERTY, so it needs the full type
#include "FarmSaveGame.generated.h"


class APlayerCharacter;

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
};

// A single save slot. Covers the farm state that exists today: the wallet, the player
// inventory, where the player was standing, tiles, and plots.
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

	// Set when the save was written by a different build of the game's save format.
	UPROPERTY()
	int32 FormatVersion = 2;
};
