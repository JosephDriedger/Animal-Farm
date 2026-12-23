// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "Engine/TimerHandle.h"
#include "Interactable/FarmToolTarget.h"
#include "PlayerCharacter.generated.h"

class AFarmAnimal;
class UFarmInputConfig;
class UStaticMeshComponent;
class UPrimitiveComponent;

class UBuildModeComponent;
struct FBuildOption;
class UCurrencyComponent;
class UFarmMenuSubsystem;
class UFarmProgressComponent;
class UFarmOrdersComponent;
class UFirstDayGuideComponent;
class UInventoryComponent;
class UShopComponent;
class UStorageComponent;
class UUserWidget;
class UItemDataAsset;
class UItemCatalog;
struct FInputActionValue;
struct FAnchors;
class UInputAction;
class UCameraComponent;
class USpringArmComponent;
class ATileGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeldItemUseRequested, UItemDataAsset*, Item);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPlotAreaSelected, FIntPoint, Min, FIntPoint, Max, int32, CellCount);

UCLASS()
class ANIMALFARM_API APlayerCharacter : public ABaseCharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	APlayerCharacter();
	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ToggleInventory();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void DropHeldItem();

	// Hotbar keys: hold the item in slot Index (0-based), or step to the next or previous filled slot.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SelectHotbarSlot(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void HotbarNext();
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void HotbarPrevious();

	// The mouse wheel: steps the hotbar by Notches, down (negative) to the next filled slot and
	// up to the previous one. A touchpad's small amounts add up to a whole notch.
	void ScrollHotbar(float Notches);

	// Tile/tool handlers validate their action, then consume a held unit only on success.
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnHeldItemUseRequested OnHeldItemUseRequested;
	
	// Fired when both plot corners have been placed. Min/Max are the inclusive corners of the
	// rectangle (in either order of placement) and CellCount is its area in cells.
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnPlotAreaSelected OnPlotAreaSelected;
	
	// Opens the storage panel beside the player inventory (building/container interaction).
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void OpenStorage(UStorageComponent* Storage);

	// Opens the shop screen for a shop actor (stall or shopkeeper).
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void OpenShop(UShopComponent* Shop);

	// Opens the order board: the townsfolk's requests, and a button to hand each one over.
	UFUNCTION(BlueprintCallable, Category = "Orders")
	void OpenOrders();

	// J: opens or closes the farm journal: the rank, and progress toward every milestone.
	UFUNCTION(BlueprintCallable, Category = "Milestones")
	void ToggleJournal();

	// B: opens or closes the build panel (plots and unlocked buildings).
	UFUNCTION(BlueprintCallable, Category = "Build")
	void ToggleBuildMode();

	// F1: hides the first-day prompts for the rest of the game.
	UFUNCTION(BlueprintCallable, Category = "Guide")
	void SkipGuide();

	// F10: opens the settings menu, or closes it again. The pause and title screens open it
	// too, and closing returns to whichever one did.
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ToggleSettings();

	// Esc and P: opens or closes the pause menu.
	UFUNCTION(BlueprintCallable, Category = "Menus")
	void TogglePauseMenu();

	// Shows the title screen, with the farm paused behind it.
	UFUNCTION(BlueprintCallable, Category = "Menus")
	void ShowMainMenu();

	// Closes whatever menu is open and hands control back to the player.
	UFUNCTION(BlueprintCallable, Category = "Menus")
	void CloseMenus();

	// Drops the inventory, shop or build panel if one is up. The menu system calls this
	// before it takes the screen, since those panels are not part of the menu stack.
	void CloseGameplayPanel();

	// Off: drop straight into the farm without the title screen, which is easier in PIE.
	UPROPERTY(EditAnywhere, Category = "Menus")
	bool bShowMainMenuOnStart = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCurrencyComponent> CurrencyComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBuildModeComponent> BuildModeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UFirstDayGuideComponent> GuideComponent;

	// Land cleared and money earned, which unlock building blueprints in the shop (#50).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UFarmProgressComponent> ProgressComponent;

	// The order board's requests: what the townsfolk want, delivered at the board.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UFarmOrdersComponent> OrdersComponent;

	// Long-term goals and the farm's rank.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UFarmMilestonesComponent> MilestonesComponent;

	// Where harvested crops come from: the crop item for a plant is looked up here by ID.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Items")
	TObjectPtr<UItemCatalog> ItemCatalog;

protected:
	
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	// Sits under whatever the player would interact with: the object in front of them, or
	// otherwise the tile in front of them.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> TargetMarker;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> PlotStartMarker;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> PlotEndMarker;

	// Footprint of the plot or building being placed in build mode: green where it fits,
	// red where it doesn't.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> BuildPreview;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction|Materials")
	TObjectPtr<UMaterialInterface> TargetMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction|Materials")
	TObjectPtr<UMaterialInterface> PlotStartMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction|Materials")
	TObjectPtr<UMaterialInterface> PlotEndMaterial;

public:
	// --- Camera (#13): a fixed-angle camera that follows the player. ---

	// Degrees below the horizon the camera looks down at the player.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "10", ClampMax = "89"))
	float CameraPitch = 55.0f;

	// Compass direction the camera faces. Movement is relative to this.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "100"))
	float MinZoom = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "100"))
	float MaxZoom = 1800.0f;

	// Arm length at the start of the game.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "100"))
	float DefaultZoom = 1100.0f;

	// Arm length change per mouse-wheel notch (with Ctrl held).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "1"))
	float ZoomStep = 150.0f;

	// On: the point the camera looks at stays inside CameraBounds, so walking to the edge of
	// the farm does not show the void past it. Off until a level sets bounds.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	bool bClampCameraToBounds = false;

	// World-space XY rectangle the camera's focus point is kept inside.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (EditCondition = "bClampCameraToBounds"))
	FBox2D CameraBounds = FBox2D(FVector2D(-5000.0f, -5000.0f), FVector2D(5000.0f, 5000.0f));

	// Arm length to ease towards, after clamping. Exposed for tests.
	float GetTargetZoom() const { return TargetZoom; }

	// Zooms in (positive) or out by Notches wheel steps.
	void ZoomCamera(float Notches);

	// The camera focus for a player standing at PlayerLocation, after bounds.
	FVector CameraFocusFor(const FVector& PlayerLocation) const;

	// --- Interaction (#11) and tools (#12). ---

	// How far in front of the player an object can be and still be the target.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "50"))
	float InteractReach = 220.0f;

	// The object the player would act on, or null when the tile in front is the target.
	UFUNCTION(BlueprintPure, Category = "Interaction")
	AActor* GetInteractTarget() const { return InteractTarget.Get(); }

	// Re-picks the target now rather than waiting for the next tick.
	void RefreshInteractTarget();

	// E: interacts with the target. An object that only takes tools gets an empty-handed
	// Harvest, so picking a ripe crop needs nothing in hand. A grown animal with nothing to
	// collect asks whether to take it instead (OfferToTakeAnimal).
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void Interact();

	// Asks the player to confirm, then takes Animal (TakeAnimal). With no menus to ask on, as in
	// a test world with no local player, it takes it straight away. Does nothing to a baby or
	// to an adult with its product waiting, and buzzes if the bag has no room.
	void OfferToTakeAnimal(AFarmAnimal* Animal);

	// Puts a grown animal into the inventory as its grown item (Grown Sheep), to sell or put in
	// another pen. Returns true if it was taken.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool TakeAnimal(AFarmAnimal* Animal);

	// Left click: uses the held item on the target. Returns true if it did something.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool UseTool();

	// Applies Action with Item to Target, or to the tile in front for Clear. Consumes one
	// Item if the action uses it up. Returns true if it happened.
	bool ApplyTool(EFarmToolAction Action, UItemDataAsset* Item, AActor* Target);

	// Lets a test or a level hand the player its grid instead of the first one in the level.
	void SetTileGrid(ATileGrid* InGrid) { Grid = InGrid; }

	// Animation for each tool action (#21), played once over the walk and idle
	// after the action succeeds. Swing for the hoe, watering can and seeds; reach for feeding,
	// harvesting and placing animals.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TMap<EFarmToolAction, TObjectPtr<UAnimSequenceBase>> ActionAnimations;

	// Played when pressing E on something: storage, the shop, the shopkeeper, a pickup.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> InteractAnimation;

	// Played by speed, and in the air (UFarmerAnimInstance blends them).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> WalkAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> RunAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> FallAnimation;

	// The slot action animations play on if the mesh uses an animation Blueprint instead of
	// UFarmerAnimInstance.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	FName ActionSlot = TEXT("DefaultSlot");

	// Speed-up for action animations. The library clips are paced for cutscenes (watering
	// runs almost 4 s), so they play faster in game.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.1"))
	float ActionAnimationRate = 1.6f;

	// Ignore movement input while an action animation plays.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	bool bHoldStillDuringAction = true;

	UFUNCTION(BlueprintPure, Category = "Animation")
	bool IsActionInProgress() const { return bActionInProgress; }

	// Plays Animation once as an action. Returns false if there is nothing to play or the mesh
	// has no animation instance running.
	UFUNCTION(BlueprintCallable, Category = "Animation")
	bool PlayActionAnimation(UAnimSequenceBase* Animation);
	
	UFUNCTION(BlueprintCallable, Category = "Grid")
	void CreateField(FIntPoint Start, FIntPoint End);

protected:
	void Move(const FInputActionValue& Value);

	void Zoom(const FInputActionValue& Value);

	void HotbarScroll(const FInputActionValue& Value);

	void OnUseTool();

	UPROPERTY(BlueprintReadOnly, Category = "Grid")
	TObjectPtr<ATileGrid> Grid;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
	FIntPoint PlotStart = FIntPoint::NoneValue;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
	FIntPoint PlotEnd = FIntPoint::NoneValue;
	
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void SetPlotStart();
	
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void SetPlotEnd();

private:
	UPROPERTY(Transient)
	TObjectPtr<UFarmInputConfig> FarmInput;

	TWeakObjectPtr<AActor> InteractTarget;
	TWeakObjectPtr<AActor> PlotStartTarget;
	TWeakObjectPtr<AActor> PlotEndTarget;
	
	bool bHasPlotStart = false;
	bool bHasPlotEnd = false;

	// Primitives on the target that have custom depth turned on for the outline.
	TArray<TWeakObjectPtr<UPrimitiveComponent>> HighlightedPrimitives;

	float TargetZoom = 1100.0f;

	// Wheel movement not yet worth a whole hotbar step.
	float HotbarScrollRemainder = 0.0f;

	bool bActionInProgress = false;
	FTimerHandle ActionTimer;

	void ApplyCameraSettings();
	void SetHighlight(AActor* NewTarget);
	void UpdateTargetMarker();
	void UpdatePlotMarkers();
	
	void FinishPlotIfComplete();

	// Build mode: keeps the preview in front of the player and tells build mode whether it fits.
	void UpdateBuildPreview();
	UFUNCTION()
	void OnBuildConfirmed(const FBuildOption& Option, FIntPoint Size);
	FIntPoint BuildOrigin = FIntPoint::NoneValue;
	// The tile the Move or Remove tool faces.
	FIntPoint BuildTargetCell = FIntPoint::NoneValue;
	FIntPoint BuildPreviewSize = FIntPoint::ZeroValue;
	FName BuildPreviewOption;
	int8 BuildPreviewValid = -1;
	// Whether the previewed build was affordable last frame, to notice materials arriving.
	bool bBuildAffordable = true;

	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> BuildPreviewMaterial;
	
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool ClearFacingTile();
	// Ground under the tile in front, where tile effects play.
	FVector FacingTileLocation() const;

	// Leaves a little wood or stone where overgrown ground was cleared.
	void DropClearedMaterial(FIntPoint Cell);
	// Drops refunded wood and stone that didn't fit in the inventory at the player's feet.
	void DropBuildMaterials(const struct FBuildCost& Materials);
	int32 ClearedDropCount = 0;

	// Plants, waters or harvests the crop tile in front of the player.
	bool UseToolOnFacingTile(EFarmToolAction Action, UItemDataAsset* Item);

	// The inventory or storage panel currently on screen, if any.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> OpenPanel;

	// Dims the world behind panels that stop the player moving.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> PanelBackdrop;

	bool bPanelBlocksMovement = false;

	// The menu system on this pawn's local player, or null for a remote or unpossessed pawn.
	UFarmMenuSubsystem* Menus() const;

	void ShowPanel(UUserWidget* Panel, const FVector2D& Size, const FAnchors& Anchors, const FVector2D& Alignment,
		const FVector2D& Offset, bool bBlockMovement);
	void ClosePanel();
	
};
