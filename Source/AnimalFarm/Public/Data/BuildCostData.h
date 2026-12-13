#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BuildCostData.generated.h"

// Wood and stone, the building materials clearing land drops.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FBuildCost
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost", meta = (ClampMin = "0"))
	int32 Wood = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost", meta = (ClampMin = "0"))
	int32 Stone = 0;

	bool IsFree() const { return Wood <= 0 && Stone <= 0; }
};

// What one build option costs, a row of DT_BuildCosts. The row name is the build option ID
// (Farmland, AnimalPen, BarnBlueprint...). An option with no row is free.
//
// Cost = Flat + PerTile * tiles + PerEdgeTile * tiles around the edge, rounded up, so a plot's
// price follows its size: a pen pays for its fence.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FBuildCostRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flat", meta = (ClampMin = "0"))
	float Wood = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flat", meta = (ClampMin = "0"))
	float Stone = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Per tile", meta = (ClampMin = "0"))
	float WoodPerTile = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Per tile", meta = (ClampMin = "0"))
	float StonePerTile = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Per edge tile", meta = (ClampMin = "0"))
	float WoodPerEdgeTile = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Per edge tile", meta = (ClampMin = "0"))
	float StonePerEdgeTile = 0.0f;

	FBuildCost CostFor(FIntPoint Size) const
	{
		const float Tiles = FMath::Max(Size.X, 0) * FMath::Max(Size.Y, 0);
		// Tiles along the outside: a 1-wide strip is all edge.
		const float Edge = (Size.X <= 2 || Size.Y <= 2) ? Tiles : 2.0f * (Size.X + Size.Y) - 4.0f;
		FBuildCost Cost;
		Cost.Wood = FMath::CeilToInt(FMath::Max(Wood + WoodPerTile * Tiles + WoodPerEdgeTile * Edge, 0.0f) - KINDA_SMALL_NUMBER);
		Cost.Stone = FMath::CeilToInt(FMath::Max(Stone + StonePerTile * Tiles + StonePerEdgeTile * Edge, 0.0f) - KINDA_SMALL_NUMBER);
		Cost.Wood = FMath::Max(Cost.Wood, 0);
		Cost.Stone = FMath::Max(Cost.Stone, 0);
		return Cost;
	}
};
