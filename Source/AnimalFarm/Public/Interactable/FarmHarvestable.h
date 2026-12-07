#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "FarmHarvestable.generated.h"

class UInventoryComponent;

UINTERFACE(BlueprintType)
class UFarmHarvestable : public UInterface
{
	GENERATED_BODY()
};

// Something a farmhand (#20) can harvest on its own: an animal with its product ready, and later
// a grown crop (#35). The player harvests through IFarmToolTarget instead; implement both so the
// two give the same result.
class ANIMALFARM_API IFarmHarvestable
{
	GENERATED_BODY()

public:
	// True when harvesting now would give something.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Harvest")
	bool IsReadyToHarvest() const;

	// Puts the harvest into Inventory. Returns false, changing nothing, if it isn't ready or
	// Inventory has no room.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Harvest")
	bool HarvestInto(UInventoryComponent* Inventory);

	// The plot this grows in: the pen for an animal, the farmland plot for a crop. Farmhands
	// only work plots next to their workstation. Null: not on a plot, so no farmhand takes it.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Harvest")
	AActor* GetHarvestPlot() const;
};
