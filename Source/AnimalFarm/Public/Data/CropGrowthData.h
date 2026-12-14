#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CropGrowthData.generated.h"

class UStaticMesh;

// One crop's growth rules, a row of DT_CropGrowth (#6, #35). The row name is the plant's
// EPlantType name, such as "Wheat".
USTRUCT(BlueprintType)
struct ANIMALFARM_API FCropGrowthRow : public FTableRowBase
{
	GENERATED_BODY()

	// Watered seconds each growth stage takes. The crop is ripe once every stage is done, so
	// three entries mean seedling, sprout and growing, then ripe.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth", meta = (ClampMin = "0.1"))
	TArray<float> StageSeconds;

	// How long one watering keeps the crop growing. Growth pauses once it runs out.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth", meta = (ClampMin = "0.1"))
	float WaterSeconds = 60.0f;

	// Growth speed outdoors in winter, next to spring's. 0: the crop lies dormant until spring.
	// Hardy crops keep growing, slowly. Under a greenhouse every crop grows at full speed.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Growth", meta = (ClampMin = "0", ClampMax = "1"))
	float WinterGrowth = 0.0f;

	// Optional mesh per stage, ripe last (StageSeconds.Num() + 1 entries). Missing entries use
	// the tile grid's placeholder crop mesh, scaled up with each stage.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	TArray<TSoftObjectPtr<UStaticMesh>> StageMeshes;

	float TotalSeconds() const
	{
		float Total = 0.0f;
		for (const float Seconds : StageSeconds) Total += FMath::Max(Seconds, 0.0f);
		return Total;
	}

	// Stages finished at a growth fraction from 0 to 1. StageSeconds.Num() means ripe.
	int32 StageAt(float Growth) const
	{
		const float Total = TotalSeconds();
		if (Total <= 0.0f || Growth >= 1.0f) return StageSeconds.Num();
		const float Elapsed = FMath::Max(Growth, 0.0f) * Total;
		float Reached = 0.0f;
		int32 Stage = 0;
		for (const float Seconds : StageSeconds)
		{
			Reached += FMath::Max(Seconds, 0.0f);
			if (Elapsed + KINDA_SMALL_NUMBER < Reached) break;
			++Stage;
		}
		return Stage;
	}
};
