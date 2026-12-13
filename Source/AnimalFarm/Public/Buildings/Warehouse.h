#pragma once

#include "CoreMinimal.h"
#include "Interactable/StorageContainer.h"
#include "Warehouse.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

// The warehouse: big storage for a bigger farm. It holds twice what a barn does, costs more,
// and unlocks later. Bought as a blueprint in the shop and placed in build mode on a 5x4
// foundation. Interacting opens its storage beside the player's inventory, like the barn.
//
// It looks like a plank yard: a wooden deck stacked with crates, in piles of different heights.
UCLASS()
class ANIMALFARM_API AWarehouse : public AStorageContainer
{
	GENERATED_BODY()

public:
	AWarehouse();

	// Fits the deck and crate piles to a footprint (world units, X by Y), with crates about a
	// tile apart. Placement calls it once after spawning.
	UFUNCTION(BlueprintCallable, Category = "Warehouse")
	void LayOut(FVector2D Footprint, float CellSize = 100.0f);

	// How many crates are stacked on the deck.
	UFUNCTION(BlueprintPure, Category = "Warehouse")
	int32 GetCrateCount() const;

protected:
	// The crate piles. They block the player and take the interact trace, like the deck.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Crates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warehouse")
	TObjectPtr<UStaticMesh> CrateMesh;
};
