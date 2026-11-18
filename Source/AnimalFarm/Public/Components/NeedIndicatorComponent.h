#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "NeedIndicatorComponent.generated.h"

class UNeedIndicatorWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNeedsChanged, bool, bNeedsWater, bool, bNeedsFood);

// Floating badge above a crop or animal showing whether it has been cared for today.
// Add it to the crop/animal actor, then call SetNeedsWater / SetNeedsFood (or SetNeeds)
// from the growth or animal code whenever the need state changes.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UNeedIndicatorComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UNeedIndicatorComponent();

	UPROPERTY(BlueprintAssignable, Category = "Needs")
	FOnNeedsChanged OnNeedsChanged;

	UFUNCTION(BlueprintCallable, Category = "Needs")
	void SetNeeds(bool bInNeedsWater, bool bInNeedsFood);

	UFUNCTION(BlueprintCallable, Category = "Needs")
	void SetNeedsWater(bool bInNeedsWater) { SetNeeds(bInNeedsWater, NeedsFood()); }

	UFUNCTION(BlueprintCallable, Category = "Needs")
	void SetNeedsFood(bool bInNeedsFood) { SetNeeds(NeedsWater(), bInNeedsFood); }

	UFUNCTION(BlueprintPure, Category = "Needs")
	bool NeedsWater() const { return bNeedsWater && bTracksWater; }

	UFUNCTION(BlueprintPure, Category = "Needs")
	bool NeedsFood() const { return bNeedsFood && bTracksFood; }

	UFUNCTION(BlueprintPure, Category = "Needs")
	bool IsCaredFor() const { return !NeedsWater() && !NeedsFood(); }

	// Crops track water, animals track food. An untracked need is never shown.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs")
	bool bTracksWater = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs")
	bool bTracksFood = false;

	// Hide the badge entirely once everything is cared for, instead of showing a green tick.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs")
	bool bHideWhenCaredFor = false;

	UNeedIndicatorWidget* GetIndicatorWidget() const;

protected:
	virtual void BeginPlay() override;

private:
	// Start needing care so a fresh crop/animal asks to be looked after.
	bool bNeedsWater = true;
	bool bNeedsFood = true;

	void Refresh();
};
