#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Placement/FarmPlacement.h"
#include "GridPlacement.generated.h"

class ATileGrid;
class UStaticMesh;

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

	virtual float GetCellSize() const override;
	virtual FIntPoint WorldToCell(const FVector& Location) const override;
	virtual FVector CellToWorld(FIntPoint Cell) const override;
	virtual EFarmTileState GetTileState(FIntPoint Cell) const override;
	virtual bool ClearTile(FIntPoint Cell, AActor* ByWhom) override;
	virtual bool CanPlace(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size, FText& OutReason) const override;
	virtual AActor* Place(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size) override;
	virtual AActor* GetOccupant(FIntPoint Cell) const override;
	virtual bool Remove(AActor* Placed) override;

protected:
	virtual void BeginPlay() override;

private:
	ATileGrid* ResolveGrid() const;

	TMap<FIntPoint, TWeakObjectPtr<AActor>> Occupants;
};
