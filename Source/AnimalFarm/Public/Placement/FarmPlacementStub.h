#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Placement/FarmPlacement.h"
#include "FarmPlacementStub.generated.h"

// A stand-in placement system (#4) with no real tiles: a flat square of cleared tiles around
// the actor, with occupancy tracking. It lets build mode, pens and tests run before the tile
// grid implements IFarmPlacement (#23-#32). Remove it from levels once that lands.
UCLASS()
class ANIMALFARM_API AFarmPlacementStub : public AActor, public IFarmPlacement
{
	GENERATED_BODY()

public:
	AFarmPlacementStub();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "1"))
	float CellSize = 100.0f;

	// Tiles from the actor's position to each edge. Cells outside are EFarmTileState::None.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "1"))
	int32 HalfExtent = 25;

	// Tiles that start overgrown; everything else starts cleared.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement")
	TSet<FIntPoint> Overgrown;

	// What Place spawns for each build option ID. Options with no entry place nothing.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placement")
	TMap<FName, TSubclassOf<AActor>> PlacedClasses;

	virtual float GetCellSize() const override { return CellSize; }
	virtual FIntPoint WorldToCell(const FVector& Location) const override;
	virtual FVector CellToWorld(FIntPoint Cell) const override;
	virtual EFarmTileState GetTileState(FIntPoint Cell) const override;
	virtual bool ClearTile(FIntPoint Cell, AActor* ByWhom) override;
	virtual bool CanPlace(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size, FText& OutReason) const override;
	virtual AActor* Place(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size) override;
	virtual AActor* GetOccupant(FIntPoint Cell) const override;
	virtual bool Remove(AActor* Placed) override;

private:
	bool IsInside(FIntPoint Cell) const;

	TMap<FIntPoint, TWeakObjectPtr<AActor>> Occupants;
};
