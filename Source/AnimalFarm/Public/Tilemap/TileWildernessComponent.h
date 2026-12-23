#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "TileWildernessComponent.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

// One kind of thing that grows wild: a mesh, how many of it a wild tile has on average, and
// how it's sized and drawn.
USTRUCT(BlueprintType)
struct FWildPlant
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	TObjectPtr<UStaticMesh> Mesh;

	// Average number on one wild tile. The whole part always grows; the rest is a chance of one
	// more, so 0.01 is one tile in a hundred.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness", meta = (ClampMin = "0"))
	float PerTile = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	FVector2D Scale = FVector2D(1.0f, 1.0f);

	// How far into the ground it sits, as a share of its height (rocks and logs look bedded in).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	float Sink = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	bool bCastShadow = true;

	// For trees: how far the trunk and roots reach from the mesh's origin. The trunk stands on the
	// spot and only it has to keep to the tile; the branches may hang over the next one. 0: the
	// whole mesh is centred on the spot, wherever its origin is, and all of it keeps to the tile.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness", meta = (ClampMin = "0"))
	float TrunkRadius = 0.0f;

	// Not drawn beyond this distance; 0 draws it at any distance.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	float CullDistance = 0.0f;
};

// The wild land around the farm (#landscape): grass, weeds, flowers, shrubs, rocks, stumps,
// logs and trees growing on overgrown tiles, gone as soon as the tile is cleared, and a tree
// line around the outside of the grid. Purely visual: nothing here collides.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UTileWildernessComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UTileWildernessComponent();

	// What grows on a wild tile.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	TArray<FWildPlant> Plants;

	// What stands in the band outside the grid. PerTile here is per 100 m² of band.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	TArray<FWildPlant> BorderPlants;

	// How deep the band outside the grid is.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	float BorderDepth = 4000.0f;

	// Changes which plants a tile gets, for a different-looking wild.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wilderness")
	int32 Seed = 7;

	// Grows plants on every wild cell (Wild says which are) and fills the border band around
	// Min..Max. Cells are CellSize across; plants stand at height GroundZ, all in the owner's space.
	void Populate(FIntPoint Min, FIntPoint Max, float CellSize, float GroundZ, TFunctionRef<bool(FIntPoint)> Wild);

	// Shows or hides a cell's plants. A cell that turns wild after Populate grows its own.
	void SetCellWild(FIntPoint Cell, bool bWild);

	// Removes every plant.
	void Reset();

	bool IsPopulated() const { return bPopulated; }

	// Whether Populate has already covered exactly this land.
	bool IsPopulatedFor(FIntPoint Min, FIntPoint Max, float InCellSize, float InGroundZ) const;
	// Plants on Cell that are showing.
	int32 GetShownCount(FIntPoint Cell) const;
	int32 GetInstanceCount() const;

	// The ground Cell's plants cover, in the owner's space: each plant's whole mesh, or just the
	// trunk for trees.
	TArray<FBox2D> GetFootprints(FIntPoint Cell) const;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> PlantMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> BorderMeshes;

	// Each cell's instances: (plant, instance) pairs, and the transforms to put back when shown.
	struct FCellPlants
	{
		TArray<FIntPoint> Instances;
		TArray<FTransform> Transforms;
		bool bShown = true;
	};
	TMap<FIntPoint, FCellPlants> Cells;

	float CellSize = 100.0f;
	float GroundZ = 0.0f;
	bool bPopulated = false;
	FIntPoint PopulatedMin = FIntPoint::ZeroValue;
	FIntPoint PopulatedMax = FIntPoint::ZeroValue;

	UInstancedStaticMeshComponent* MakeMesh(const FWildPlant& Plant);
	// The transforms Cell's plants get, the same every time for the same cell and seed.
	void PlanCell(FIntPoint Cell, TArray<TPair<int32, FTransform>>& Out) const;
	void AddWild(TArray<FWildPlant>& List, const TCHAR* Path, float PerTile, FVector2D Scale, float Sink, bool bShadow, float Cull, float TrunkRadius = 0.0f);
};
