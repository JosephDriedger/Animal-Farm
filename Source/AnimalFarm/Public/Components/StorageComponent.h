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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Storage")
	FText StorageName;
};
