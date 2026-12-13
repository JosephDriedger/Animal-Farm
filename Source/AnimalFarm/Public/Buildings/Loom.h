#pragma once

#include "CoreMinimal.h"
#include "Buildings/ProcessingBuilding.h"
#include "Loom.generated.h"

class UStaticMeshComponent;

// The loom: what the sheep's wool is for. Put wool in it (press E to open it) and at the start
// of each day it weaves two wool into one cloth, which sells for more than the wool it took.
// Its shuttle runs back and forth across the warp while it has wool to weave.
//
// Bought as a blueprint in the shop and placed in build mode on a 2x1 foundation.
UCLASS()
class ANIMALFARM_API ALoom : public AProcessingBuilding
{
	GENERATED_BODY()

public:
	ALoom();

	virtual void Tick(float DeltaSeconds) override;

	// Trips a second the shuttle makes across the loom (there and back is two) while there's work.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loom")
	float ShuttleRate = 1.0f;

	// How far the shuttle is from the middle of the warp, along the loom's length.
	UFUNCTION(BlueprintPure, Category = "Loom")
	float GetShuttleOffset() const;

protected:
	// The four corner posts and the two beams along the top.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Frame;

	// The plank laid flat between the posts: the threads being woven. It blocks the player and
	// takes the interact trace.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Warp;

	// The small crate that carries the thread across the warp. It moves.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Shuttle;

private:
	FVector ShuttleRest = FVector::ZeroVector;
	float WeaveTime = 0.0f;
};
