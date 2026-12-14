#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FarmSprinkler.generated.h"

class ATileGrid;
class UStaticMeshComponent;

// A sprinkler (#33): waters every planted crop within RangeTiles of it, so fields next to it
// never dry out. It tops a crop up when its water is about to run out, the same as the
// watering can would.
//
// Bought as a blueprint in the shop and placed in build mode on a 1x1 foundation.
UCLASS()
class ANIMALFARM_API AFarmSprinkler : public AActor
{
	GENERATED_BODY()

public:
	AFarmSprinkler();

	// How far it reaches, in tiles out from its own tile in every direction (2: a 5x5 square).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprinkler", meta = (ClampMin = "1", ClampMax = "8"))
	int32 RangeTiles = 2;

	// Seconds between checks of the crops in range.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprinkler", meta = (ClampMin = "0.25"))
	float CheckInterval = 2.0f;

	// The grid it waters. Found in the world when left empty.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sprinkler")
	TObjectPtr<ATileGrid> Grid;

	// Waters every crop in range that is dry or about to be. Returns how many it watered.
	UFUNCTION(BlueprintCallable, Category = "Sprinkler")
	int32 WaterCropsInRange();

	// Whether Cell is within reach.
	UFUNCTION(BlueprintPure, Category = "Sprinkler")
	bool IsInRange(FIntPoint Cell) const;

protected:
	virtual void BeginPlay() override;

	// A fence post with a watering can on top, both from the Stylized Farm Objects pack. Hidden
	// once placement dresses it in its finished model (see AGridPlacement::Models).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Post;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Head;

private:
	FTimerHandle CheckTimer;

	ATileGrid* ResolveGrid();
	FIntPoint GetCell();
};
