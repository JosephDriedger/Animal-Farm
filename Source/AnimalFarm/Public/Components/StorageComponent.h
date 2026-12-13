#pragma once

#include "CoreMinimal.h"
#include "Components/InventoryComponent.h"
#include "StorageComponent.generated.h"

// Building storage (warehouse, barn, chest). Shares the inventory slot/stack rules and
// opens beside the player's inventory as a second panel. Set Capacity per building.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UStorageComponent : public UInventoryComponent
{
	GENERATED_BODY()

public:
	UStorageComponent();

	// For the owning building's constructor: how many slots it has. The slots are made
	// on first use, so call it before then.
	void SetDefaultCapacity(int32 InCapacity) { Capacity = FMath::Clamp(InCapacity, 0, 200); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Storage")
	FText StorageName;
};
