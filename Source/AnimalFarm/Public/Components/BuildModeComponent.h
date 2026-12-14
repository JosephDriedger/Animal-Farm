#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/BuildCostData.h"
#include "BuildModeComponent.generated.h"

class UDataTable;
class UInventoryComponent;
class UItemCatalog;
class UItemDataAsset;

UENUM(BlueprintType)
enum class EBuildModeState : uint8
{
	Inactive,
	Selecting UMETA(ToolTip = "Build menu open, nothing chosen yet."),
	Placing UMETA(ToolTip = "An option is chosen; the placement preview is showing.")
};

// What confirming an option does (#30, #31).
UENUM(BlueprintType)
enum class EBuildTool : uint8
{
	Build UMETA(ToolTip = "Place a new plot or building."),
	Move UMETA(ToolTip = "Pick up a plot or building and set it down somewhere else."),
	Remove UMETA(ToolTip = "Take down a plot or building and free its tiles.")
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

	// Roads and decorations: always on offer, listed under their own heading.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	bool bDecoration = false;

	// Footprint in tiles. For plots this is the starting size.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	FIntPoint Size = FIntPoint(1, 1);

	// The blueprint item that unlocks this building; null for plots.
	UPROPERTY(BlueprintReadOnly, Category = "Build")
	TObjectPtr<UItemDataAsset> Blueprint = nullptr;

	// Build for plots and buildings. The Move and Remove tools act on what is already built;
	// while something is carried, the option is that thing with Tool set to Move.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	EBuildTool Tool = EBuildTool::Build;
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

	// With the Move tool chosen, picks up What (a plot or building whose footprint starts at
	// From) so the preview carries it. Confirming then fires OnConfirmed with What (Tool Move)
	// while GetCarryFrom still says where it came from. Its size can't change on the way.
	UFUNCTION(BlueprintCallable, Category = "Build")
	bool StartCarrying(const FBuildOption& What, FIntPoint InSize, FIntPoint From);

	UFUNCTION(BlueprintPure, Category = "Build")
	bool IsCarrying() const { return bCarrying; }

	// Where the carried thing's footprint started.
	UFUNCTION(BlueprintPure, Category = "Build")
	FIntPoint GetCarryFrom() const { return CarryFrom; }

	// The build option for an ID, as the menu would offer it, or a bare one if it isn't on offer
	// (a blueprint the player no longer holds). Used to name what the Move tool picks up.
	UFUNCTION(BlueprintPure, Category = "Build")
	FBuildOption FindOption(FName OptionID) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	TArray<FBuildOption> PlotOptions;

	// Roads (resizable, like plots) and decorations (fixed size), listed after the buildings.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	TArray<FBuildOption> DecorOptions;

	// Move and Remove, listed after the plots and buildings.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build")
	TArray<FBuildOption> ToolOptions;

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

	// --- Costs (design doc: materials from clearing pay for plots and buildings). ---

	// What each option costs in wood and stone (FBuildCostRow). Defaults to DT_BuildCosts.
	// An option with no row is free.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build|Cost")
	TObjectPtr<UDataTable> CostTable;

	// Where Wood and Stone come from. Defaults to DA_ItemCatalog.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build|Cost")
	TObjectPtr<UItemCatalog> ItemCatalog;

	// What placing Option at InSize costs. Moving and removing cost nothing.
	UFUNCTION(BlueprintPure, Category = "Build|Cost")
	FBuildCost GetCost(const FBuildOption& Option, FIntPoint InSize) const;

	// What a build option ID costs at InSize, whatever the tool.
	FBuildCost GetCostFor(FName OptionID, FIntPoint InSize) const;

	// Whether the inventory holds enough wood and stone. OutReason names what's missing.
	UFUNCTION(BlueprintPure, Category = "Build|Cost")
	bool CanAfford(const FBuildOption& Option, FIntPoint InSize, FText& OutReason) const;

	// Takes the cost out of the inventory. False, taking nothing, if it can't be afforded.
	UFUNCTION(BlueprintCallable, Category = "Build|Cost")
	bool Pay(const FBuildOption& Option, FIntPoint InSize);

	// Gives back what OptionID at InSize cost, when it's removed. Returns what didn't fit in
	// the inventory, for the caller to drop on the ground.
	FBuildCost Refund(FName OptionID, FIntPoint InSize);

	// The Wood or Stone item, or null.
	UItemDataAsset* FindMaterial(FName ItemID) const;

	// "10 wood, 6 stone", or "Free".
	static FText DescribeCost(const FBuildCost& Cost);

private:
	EBuildModeState State = EBuildModeState::Inactive;
	FBuildOption Selected;
	FIntPoint Size = FIntPoint(1, 1);
	bool bPlacementValid = true;
	FText InvalidReason;
	bool bCarrying = false;
	FIntPoint CarryFrom = FIntPoint::NoneValue;

	void SetState(EBuildModeState NewState);
	void ClearSelection();
	UInventoryComponent* ResolveInventory() const;
};
