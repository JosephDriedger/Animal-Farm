#pragma once

#include "CoreMinimal.h"
#include "Buildings/ProcessingBuilding.h"
#include "Mill.generated.h"

class UStaticMeshComponent;

// The mill: the farm's first processing step. Put wheat in it (press E to open it) and at the
// start of each day it grinds what it can into flour, two wheat to one flour, which sells for
// more than the wheat it took. Its sails turn while it has something to grind.
//
// Bought as a blueprint in the shop and placed in build mode on a 2x2 foundation.
UCLASS()
class ANIMALFARM_API AMill : public AProcessingBuilding
{
	GENERATED_BODY()

public:
	AMill();

	virtual void Tick(float DeltaSeconds) override;

	// Degrees a second the sails turn while there's work.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill")
	float SailSpeed = 45.0f;

	// Swaps the plank sails for a model's blades, which then turn about Axis (in the actor's
	// space) through Hub while there's work.
	void UseBlades(UStaticMeshComponent* Blades, const FVector& Hub, const FVector& Axis);

protected:
	// A crate, tall and narrow: the mill house. It blocks the player and takes the interact trace.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> House;

	// The stone it stands on.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Base;

	// The hub on the front that the four plank sails hang from. It turns.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SailHub;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Sails;
};
