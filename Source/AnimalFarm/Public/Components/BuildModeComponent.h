#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BuildModeComponent.generated.h"

class UInventoryComponent;
class UItemDataAsset;

UENUM(BlueprintType)
enum class EBuildModeState : uint8
{
	Inactive,
	Selecting UMETA(ToolTip = "Build menu open, nothing chosen yet."),
	Placing UMETA(ToolTip = "An option is chosen; the placement preview is showing.")
};

// Something the player can build. Plots are always available and resizable; buildings
// come from blueprint items the player owns and have a fixed footprint.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FBuildOption
{
	GENERATED_BODY()

	// Stable ID the placement system dispatches on (e.g. Farmland, AnimalPen, BarnBlueprint).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	FName ID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	bool bIsPlot = false;

	// Footprint in tiles. For plots this is the starting size.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	FIntPoint Size = FIntPoint(1, 1);

	// The blueprint item that unlocks this building; null for plots.
	UPROPERTY(BlueprintReadOnly, Category = "Build")
	TObjectPtr<UItemDataAsset> Blueprint = nullptr;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBuildModeStateChanged, EBuildModeState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBuildPreviewChanged, const FBuildOption&, Option, FIntPoint, Size);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBuildConfirmed, const FBuildOption&, Option, FIntPoint, Size);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBuildCancelled);

// Build-mode state for the player: choose a plot or building, size plots, then confirm or
// cancel. It doesn't touch the world. The placement system (#27-#29) listens to the events,
// moves its preview, reports validity back through SetPlacementValidity, and builds on
// OnBuildConfirmed.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UBuildModeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBuildModeComponent();

	UPROPERTY(BlueprintAssignable, Category = "Build")
	FOnBuildModeStateChanged OnStateChanged;

	// Fires when an option is chosen or the plot is resized: show or update the preview.
	UPROPERTY(BlueprintAssignable, Category = "Build")
	FOnBuildPreviewChanged OnPreviewChanged;

	// Fires on confirm while the placement is valid: place the plot/building now.
	UPROPERTY(BlueprintAssignable, Category = "Build")
	FOnBuildConfirmed OnConfirmed;

	// Fires when a placement is abandoned: hide the preview.
	UPROPERTY(BlueprintAssignable, Category = "Build")
	FOnBuildCancelled OnCancelled;

	UFUNCTION(BlueprintCallable, Category = "Build")
	void Enter();

	// Leaves build mode from any state, cancelling a placement in progress.
	UFUNCTION(BlueprintCallable, Category = "Build")
	void Exit();

	UFUNCTION(BlueprintPure, Category = "Build")
	EBuildModeState GetState() const { return State; }

	// Plots plus a building for each blueprint item in the player's inventory.
	UFUNCTION(BlueprintPure, Category = "Build")
	TArray<FBuildOption> GetAvailableOptions() const;

	UFUNCTION(BlueprintCallable, Category = "Build")
	bool SelectOption(FName OptionID);

	UFUNCTION(BlueprintPure, Category = "Build")
	FBuildOption GetSelectedOption() const { return Selected; }

	UFUNCTION(BlueprintPure, Category = "Build")
	FIntPoint GetSize() const { return Size; }

	// Plots only; clamped to MinPlotSize..MaxPlotSize. Returns false for buildings.
	UFUNCTION(BlueprintCallable, Category = "Build")
	bool SetPlotSize(FIntPoint NewSize);

	// Called by the placement system whenever the preview's spot changes.
	UFUNCTION(BlueprintCallable, Category = "Build")
	void SetPlacementValidity(bool bValid, FText Reason);

	UFUNCTION(BlueprintPure, Category = "Build")
	bool IsPlacementValid() const { return bPlacementValid; }

	UFUNCTION(BlueprintPure, Category = "Build")
	FText GetInvalidReason() const { return InvalidReason; }

	// Places the current option if the preview is valid; stays in Placing otherwise.
	UFUNCTION(BlueprintCallable, Category = "Build")
	bool Confirm();

	// Abandons the current placement and returns to the build menu.
	UFUNCTION(BlueprintCallable, Category = "Build")
	void Cancel();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	TArray<FBuildOption> PlotOptions;

	// Footprints for blueprint buildings, by item ID. Unlisted buildings use 1x1.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	TMap<FName, FIntPoint> BuildingFootprints;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	FIntPoint MinPlotSize = FIntPoint(1, 1);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	FIntPoint MaxPlotSize = FIntPoint(12, 12);

	// Defaults to the owner's inventory; set it explicitly when the owner has none.
	UPROPERTY(BlueprintReadWrite, Category = "Build")
	TObjectPtr<UInventoryComponent> Inventory;

private:
	EBuildModeState State = EBuildModeState::Inactive;
	FBuildOption Selected;
	FIntPoint Size = FIntPoint(1, 1);
	bool bPlacementValid = false;
	FText InvalidReason;

	void SetState(EBuildModeState NewState);
	void ClearSelection();
	UInventoryComponent* ResolveInventory() const;
};
