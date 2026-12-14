#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Buildings/FarmBuildingModel.h"
#include "Placement/FarmPlacement.h"
#include "GridPlacement.generated.h"

class ATileGrid;
class UStaticMesh;
class UMaterialInterface;

// Build-mode placement on the real tile grid (#24, #26-#29). Plots and buildings go only on
// cleared tiles that hold nothing else. Placing turns the tiles into a plot on the grid
// (field, pasture or building foundation), so the grid itself records what is occupied.
// The player spawns one at start when the level has no placement system.
UCLASS()
class ANIMALFARM_API AGridPlacement : public AActor, public IFarmPlacement
{
	GENERATED_BODY()

public:
	AGridPlacement();

	// The grid to place on. Found in the world at BeginPlay when left empty.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement")
	TObjectPtr<ATileGrid> Grid;

	// What Place spawns for each build option ID. Farmland needs no actor.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement")
	TMap<FName, TSubclassOf<AActor>> PlacedClasses;

	// Mesh shown for a placed storage barn, stretched to its footprint.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement")
	TObjectPtr<UStaticMesh> BarnMesh;

	// The finished model each building or decoration ID is dressed in when it spawns.
	UPROPERTY()
	TMap<FName, FFarmBuildingModel> Models;

	// The paving each road ID is laid with.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement")
	TMap<FName, TObjectPtr<UMaterialInterface>> RoadSurfaces;

	virtual float GetCellSize() const override;
	virtual FIntPoint WorldToCell(const FVector& Location) const override;
	virtual FVector CellToWorld(FIntPoint Cell) const override;
	virtual EFarmTileState GetTileState(FIntPoint Cell) const override;
	virtual bool ClearTile(FIntPoint Cell, AActor* ByWhom) override;
	virtual bool CanPlace(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size, FText& OutReason) const override;
	virtual AActor* Place(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size) override;
	virtual AActor* GetOccupant(FIntPoint Cell) const override;
	virtual bool Remove(AActor* Placed) override;
	virtual bool FindPlaced(FIntPoint Cell, FName& OutID, FIntPoint& OutOrigin, FIntPoint& OutSize) const override;
	virtual bool CanRemoveAt(FIntPoint Cell, FText& OutReason) const override;
	virtual bool RemoveAt(FIntPoint Cell) override;
	virtual bool CanMove(FIntPoint From, FIntPoint NewOrigin, FText& OutReason) const override;
	virtual bool Move(FIntPoint From, FIntPoint NewOrigin) override;

	// A building (or pen) placed in build mode, for saving.
	struct FPlacedBuilding
	{
		FName ID;
		FIntPoint Origin = FIntPoint::ZeroValue;
		FIntPoint Size = FIntPoint::ZeroValue;
		TWeakObjectPtr<AActor> Actor;
	};

	// Every placed building still standing. Farmland has no actor and is saved with the grid.
	TArray<FPlacedBuilding> GetPlacedBuildings() const;

	// Spawns a saved building's actor again. The grid must already hold its plot (a loaded
	// grid does), so this skips the checks and plot creation Place does.
	AActor* RestoreBuilding(FName ID, FIntPoint Origin, FIntPoint Size);

	// Destroys every placed building's actor without touching the grid, before a load.
	void RemoveAllBuildings();

protected:
	virtual void BeginPlay() override;

private:
	ATileGrid* ResolveGrid() const;

	// Spawns the actor for a building ID over a footprint and marks its cells occupied.
	AActor* SpawnBuilding(FName ID, FIntPoint Origin, FIntPoint Size);

	// Whether a footprint would cover something the level itself put down (#34): the shop
	// stall, the shopkeeper, or a pen that wasn't built in build mode. OutReason says what.
	bool IsTakenByLevel(FIntPoint Origin, FIntPoint Size, FText& OutReason) const;

	// The building record covering Cell, or null for farmland and empty tiles.
	const FPlacedBuilding* FindBuilding(FIntPoint Cell) const;

	TMap<FIntPoint, TWeakObjectPtr<AActor>> Occupants;
	TArray<FPlacedBuilding> Buildings;
};
