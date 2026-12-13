#pragma once

#include "CoreMinimal.h"
#include "Buildings/ProcessingBuilding.h"
#include "CheesePress.generated.h"

class UStaticMeshComponent;

// The cheese press: what the cows' milk is for. Put milk in it (press E to open it) and at the
// start of each day it presses three milk into one cheese, which sells for more than the milk
// it took. Its stone weight works up and down while it has milk to press.
//
// Bought as a blueprint in the shop and placed in build mode on a single tile.
UCLASS()
class ANIMALFARM_API ACheesePress : public AProcessingBuilding
{
	GENERATED_BODY()

public:
	ACheesePress();

	virtual void Tick(float DeltaSeconds) override;

	// Presses a second the weight makes while there's work.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheese Press")
	float PressRate = 0.5f;

	// How far the weight travels on each press.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheese Press")
	float PressTravel = 14.0f;

	// How far the weight is from where it rests: 0 at rest, up to PressTravel.
	UFUNCTION(BlueprintPure, Category = "Cheese Press")
	float GetWeightLift() const;

protected:
	// A crate: the vat the curds sit in. It blocks the player and takes the interact trace.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Vat;

	// The two uprights and the beam across them that the screw hangs from.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Frame;

	// The flat stone that presses down on the vat. It moves.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Weight;

private:
	FVector WeightRest = FVector::ZeroVector;
	float PressTime = 0.0f;
};
