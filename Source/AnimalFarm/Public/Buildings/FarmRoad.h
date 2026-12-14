#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FarmRoad.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;

// A stretch of road or path built in build mode: one flat paving tile per cell. It's walked
// over, so it neither blocks anything nor changes the navmesh.
UCLASS()
class ANIMALFARM_API AFarmRoad : public AActor
{
	GENERATED_BODY()

public:
	AFarmRoad();

	// Paves Size cells of CellSize, centred on the actor, with Surface.
	UFUNCTION(BlueprintCallable, Category = "Road")
	void LayOut(FIntPoint Size, float CellSize, UMaterialInterface* Surface);

	int32 GetTileCount() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Tiles;
};
