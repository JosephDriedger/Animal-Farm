#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Components/BuildModeComponent.h"
#include "FarmPlacement.generated.h"

// The state of one ground tile (#23).
UENUM(BlueprintType)
enum class EFarmTileState : uint8
{
	// Not part of the farm, or outside the grid.
	None,
	// Needs clearing with the hoe before anything is built on it.
	Overgrown,
	// Ready to build on.
	Cleared
};

UINTERFACE(BlueprintType, meta = (CannotImplementInterfaceInBlueprint))
class UFarmPlacement : public UInterface
{
	GENERATED_BODY()
};

// The contract between the placement system (tiles, plots and buildings, #23-#32) and the
// rest of the game (#4). The player, build mode, animals and the shopkeeper only talk to the
// farm's ground through this; whoever owns the tile grid implements it.
//
// Cells are 2D (X, Y) ground tiles. Footprints are given by their lowest corner (Origin) and
// Size in tiles, the same Size that build mode sends in OnConfirmed.
//
// AFarmPlacementStub implements it with no real tiles so the other systems can be built and
// tested before the tile grid is ready.
class ANIMALFARM_API IFarmPlacement
{
	GENERATED_BODY()

public:
	// Side length of one tile, in centimetres.
	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual float GetCellSize() const = 0;

	// The tile under Location.
	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual FIntPoint WorldToCell(const FVector& Location) const = 0;

	// The centre of Cell's top surface, where things stand.
	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual FVector CellToWorld(FIntPoint Cell) const = 0;

	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual EFarmTileState GetTileState(FIntPoint Cell) const = 0;

	// Clears an overgrown tile and drops its materials (#25). Returns false if the tile was
	// not overgrown. ByWhom is whoever cleared it (usually the player), or null.
	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual bool ClearTile(FIntPoint Cell, AActor* ByWhom) = 0;

	// Whether Option fits at Origin with Size: every tile cleared and unoccupied (#24, #26,
	// #32). OutReason says why not, in words the player sees.
	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual bool CanPlace(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size, FText& OutReason) const = 0;

	// Places Option at Origin with Size (#28, #29) and returns what was spawned, or null if
	// it does not fit. Pens come back as AAnimalPen, sized to the footprint.
	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual AActor* Place(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size) = 0;

	// The plot or building covering Cell, or null.
	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual AActor* GetOccupant(FIntPoint Cell) const = 0;

	// Removes something Place returned and frees its tiles (#31). Returns false if this
	// system did not place it.
	UFUNCTION(BlueprintCallable, Category = "Placement")
	virtual bool Remove(AActor* Placed) = 0;

	// --- Moving and removing what is built (#30-#32). Rules: docs/build-mode.md. ---
	// A placement system that doesn't support these leaves the defaults, which refuse.

	// What build mode put on Cell: its build option ID (Farmland, AnimalPen, BarnBlueprint...)
	// and footprint. False when nothing there was built in build mode.
	virtual bool FindPlaced(FIntPoint Cell, FName& OutID, FIntPoint& OutOrigin, FIntPoint& OutSize) const { return false; }

	// Whether what stands on Cell may be taken down now. OutReason says why not.
	virtual bool CanRemoveAt(FIntPoint Cell, FText& OutReason) const
	{
		OutReason = NSLOCTEXT("FarmPlacement", "NoRemove", "Nothing here can be removed");
		return false;
	}

	// Takes down what stands on Cell and frees its tiles, if CanRemoveAt allows it.
	virtual bool RemoveAt(FIntPoint Cell) { return false; }

	// Whether what stands on From can be set down with its footprint starting at NewOrigin. Its
	// own tiles count as free.
	virtual bool CanMove(FIntPoint From, FIntPoint NewOrigin, FText& OutReason) const
	{
		OutReason = NSLOCTEXT("FarmPlacement", "NoMove", "Nothing here can be moved");
		return false;
	}

	// Moves what stands on From to NewOrigin with everything it holds: crops, stored items,
	// animals and farmhands go along.
	virtual bool Move(FIntPoint From, FIntPoint NewOrigin) { return false; }
};

namespace FarmPlacement
{
	// The placement system in World: the first actor that implements IFarmPlacement.
	ANIMALFARM_API IFarmPlacement* Find(const UWorld* World);

	// The footprint (Origin, Size) with Size tiles whose centre is closest to Location.
	ANIMALFARM_API FIntPoint OriginFor(const IFarmPlacement& Placement, const FVector& Location, FIntPoint Size);

	// The world-space centre of a footprint.
	ANIMALFARM_API FVector FootprintCentre(const IFarmPlacement& Placement, FIntPoint Origin, FIntPoint Size);
}
