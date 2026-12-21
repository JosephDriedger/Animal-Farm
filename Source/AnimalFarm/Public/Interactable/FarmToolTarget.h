#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "FarmToolTarget.generated.h"

class APlayerCharacter;
class UItemDataAsset;

// What using the held item does (#12). The held item decides; see FarmTools::ActionForItem.
UENUM(BlueprintType)
enum class EFarmToolAction : uint8
{
	None,
	// Hoe: clears overgrown land, and tills cleared land into a field tile.
	Clear,
	// Watering can: waters a crop.
	Water,
	// A crop in hand: feeds an animal.
	Feed,
	// Empty hand: picks a grown crop or collects from a grown animal.
	Harvest,
	// Seeds: plants a farmland plot.
	Plant,
	// Animal crate: places a baby animal in a pen. A grown animal (Grown Sheep) goes back in
	// as an adult.
	PlaceAnimal
};

UINTERFACE(BlueprintType)
class UFarmToolTarget : public UInterface
{
	GENERATED_BODY()
};

// Anything the player's tools act on: crops, plots, animals, pens. Implement it in C++ or
// in a Blueprint; the player finds the target in front of them and calls ApplyFarmTool.
//
// Tiles are the exception: clearing land goes straight to ATileGrid, so the grid does not
// need to implement this.
class ANIMALFARM_API IFarmToolTarget
{
	GENERATED_BODY()

public:
	// Do Action, and return true if it happened. Return false when it does not apply
	// (watering a fed animal, harvesting an unripe crop): the player hears an error and keeps
	// the item. The player consumes one held item after a successful Plant, Feed or
	// PlaceAnimal, so the target must not.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Farm Tools")
	bool ApplyFarmTool(EFarmToolAction Action, APlayerCharacter* User, UItemDataAsset* Item);
};

namespace FarmTools
{
	// The action the held item performs. No item harvests.
	ANIMALFARM_API EFarmToolAction ActionForItem(const UItemDataAsset* Item);

	// Whether a successful Action uses up one of the held item.
	ANIMALFARM_API bool ConsumesItem(EFarmToolAction Action);
}
