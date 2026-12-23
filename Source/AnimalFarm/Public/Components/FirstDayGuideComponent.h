#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Tilemap/TileGrid.h"
#include "FirstDayGuideComponent.generated.h"

class UGuidePromptWidget;

// The core loop, in the order the first-day prompts teach it.
UENUM(BlueprintType)
enum class EGuideStep : uint8
{
	ClearTile,
	PickUpMaterials,
	PlacePlot,
	BuySeeds,
	Plant,
	Water,
	WaitForGrowth,
	Sell,
	Finished UMETA(Hidden)
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGuideStepChanged, EGuideStep, NewStep);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGuideFinished);

// First-day guided prompts. Shows one instruction at a time and advances when the player
// does that action. There is no separate tutorial level; the prompts run once in the
// normal game and can be skipped. Gameplay code reports actions with Report(Actor, Step);
// actions out of order are ignored so the player is never pushed ahead by accident.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UFirstDayGuideComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFirstDayGuideComponent();

	UPROPERTY(BlueprintAssignable, Category = "Guide")
	FOnGuideStepChanged OnStepChanged;

	UPROPERTY(BlueprintAssignable, Category = "Guide")
	FOnGuideFinished OnFinished;

	// Reports that the player did Step. Advances only when Step is the current prompt.
	UFUNCTION(BlueprintCallable, Category = "Guide")
	bool ReportAction(EGuideStep Step);

	// Finds the guide on Actor (usually the player pawn) and reports Step. Safe to call
	// with any actor; does nothing if it has no guide.
	UFUNCTION(BlueprintCallable, Category = "Guide")
	static bool Report(AActor* Actor, EGuideStep Step);

	// Ends the prompts immediately.
	UFUNCTION(BlueprintCallable, Category = "Guide")
	void Skip();

	// Starts the prompts again from the first step.
	UFUNCTION(BlueprintCallable, Category = "Guide")
	void Restart();

	// Picks up at a saved step, for a loaded game. Finished puts the prompts away without the
	// closing message or OnFinished: the player already saw them.
	void RestoreStep(EGuideStep Step);

	UFUNCTION(BlueprintPure, Category = "Guide")
	EGuideStep GetCurrentStep() const { return CurrentStep; }

	UFUNCTION(BlueprintPure, Category = "Guide")
	bool IsGuiding() const { return bStarted && CurrentStep != EGuideStep::Finished; }

	// 1-based position of the current prompt, for "Step 3 of 8".
	UFUNCTION(BlueprintPure, Category = "Guide")
	int32 GetStepNumber() const { return static_cast<int32>(CurrentStep) + 1; }

	UFUNCTION(BlueprintPure, Category = "Guide")
	static int32 GetStepCount() { return static_cast<int32>(EGuideStep::Finished); }

	UFUNCTION(BlueprintPure, Category = "Guide")
	static FText GetPromptText(EGuideStep Step);

	// Turn off to start a game with no prompts. A loaded save brings its own step back.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide")
	bool bShowOnStart = true;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	EGuideStep CurrentStep = EGuideStep::ClearTile;
	bool bStarted = false;

	UPROPERTY(Transient)
	TObjectPtr<UGuidePromptWidget> PromptWidget;

	UFUNCTION()
	void OnCropStageChanged(FIntPoint GridPosition, EPlantType Plant, int32 Stage);

	bool OwnerHasSeeds() const;

	UFUNCTION()
	void OnBuildConfirmed(const struct FBuildOption& Option, FIntPoint Size);

	UFUNCTION()
	void OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	void SetStep(EGuideStep NewStep);
	void ShowWidget();
	void HideWidget();
};
