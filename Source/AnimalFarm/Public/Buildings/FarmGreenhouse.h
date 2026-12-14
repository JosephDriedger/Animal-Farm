#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FarmGreenhouse.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;

// The greenhouse: a glass house over a farmland plot. Its tiles are a field like any other, so
// seeds, the watering can, sprinklers and farmhands all work inside, but its crops grow at
// least at spring's pace all year (see ATileGrid::GetCropGrowthSpeed), winter included, and the
// rain doesn't reach them. Bought as a blueprint in the shop and placed in build mode.
//
// It is only a model: a white frame and glass panes, with no collision, so the player walks
// straight in and the top-down camera sees the crops through the roof.
UCLASS()
class ANIMALFARM_API AFarmGreenhouse : public AActor
{
	GENERATED_BODY()

public:
	AFarmGreenhouse();

	// Fits the frame and glass to a footprint (world units, X by Y). Placement calls it once
	// after spawning.
	UFUNCTION(BlueprintCallable, Category = "Greenhouse")
	void LayOut(FVector2D Footprint, float CellSize = 100.0f);

	int32 GetPaneCount() const;

	// The space under the roof, in the world. Rain and snow stop at it.
	FBox GetShelter() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Frame;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Glass;

	// Half the footprint and the ridge height, from the last LayOut.
	FVector Extent = FVector::ZeroVector;
};
