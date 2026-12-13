#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "AnimalGrowthData.generated.h"

// One kind of animal's growth rules, a row of DT_AnimalGrowth (#36). The row name is the kind,
// such as "Sheep": the animal's Blueprint name without BP_, unless the animal sets GrowthRow.
//
// An animal eats at most one meal a day. Growth only moves on days it was fed: a hungry day
// counts for nothing, but takes nothing away either.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FAnimalGrowthRow : public FTableRowBase
{
	GENERATED_BODY()

	// Meals a baby eats before it becomes an adult.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth", meta = (ClampMin = "1"))
	int32 MealsToGrow = 3;

	// Size of a newborn next to an adult. It grows a little with every meal until it's grown.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth", meta = (ClampMin = "0.1", ClampMax = "1"))
	float BabyScale = 0.6f;

	// Meals an adult eats for each product (1: a product after every fed day).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Product", meta = (ClampMin = "1"))
	int32 MealsPerProduct = 1;
};
