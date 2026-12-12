#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "FeedTrough.generated.h"

class AAnimalPen;
class UStaticMeshComponent;
class UStorageComponent;

// A feed trough (#33). The player fills it with food (press E to open it); it feeds every
// hungry animal in the pens beside it from that food, once a day each, so the animals keep
// growing and producing without being fed by hand.
//
// Bought as a blueprint in the shop and placed in build mode on a 2x1 foundation next to a pen.
UCLASS()
class ANIMALFARM_API AFeedTrough : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AFeedTrough();

	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStorageComponent> Storage;

	// A pen is in reach when the flat gap between it and the trough is at most this.
	// 150 is a tile and a half, so the trough has to stand against the pen.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trough", meta = (ClampMin = "0"))
	float AdjacentDistance = 150.0f;

	// Seconds between checks for hungry animals.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trough", meta = (ClampMin = "0.25"))
	float CheckInterval = 2.0f;

	// True when Pen is close enough to feed.
	UFUNCTION(BlueprintPure, Category = "Trough")
	bool IsNextTo(const AAnimalPen* Pen) const;

	// Feeds every hungry animal in reach that eats something in the trough, one item each.
	// Returns how many it fed.
	UFUNCTION(BlueprintCallable, Category = "Trough")
	int32 FeedAnimalsInRange();

protected:
	virtual void BeginPlay() override;

	// A crate stretched long and low: the trough itself. It blocks the player and takes the
	// interact trace.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;

private:
	FTimerHandle CheckTimer;

	FBox2D GetFootprint() const;
};
