#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FarmDecoration.generated.h"

// A decoration built in build mode: a lantern, a tree, a well, a fountain and so on. It does
// nothing but look nice. Placement gives it its model (FFarmBuildingModel) when it spawns.
UCLASS()
class ANIMALFARM_API AFarmDecoration : public AActor
{
	GENERATED_BODY()

public:
	AFarmDecoration();
};
