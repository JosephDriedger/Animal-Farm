// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "UI/FarmMenuTypes.h"
#include "PlayerCharacter.generated.h"

class UBuildModeComponent;
class UCurrencyComponent;
class UFirstDayGuideComponent;
class UInventoryComponent;
class UShopComponent;
class UStorageComponent;
class UUserWidget;
class UItemDataAsset;
struct FInputActionValue;
struct FAnchors;
class UInputAction;
class UCameraComponent;
class USpringArmComponent;
class ATileGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeldItemUseRequested, UItemDataAsset*, Item);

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

	// Tile/tool handlers validate their action, then consume a held unit only on success.
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnHeldItemUseRequested OnHeldItemUseRequested;
	
	// Opens the storage panel beside the player inventory (building/container interaction).
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void OpenStorage(UStorageComponent* Storage);

	// Opens the shop screen for a shop actor (stall or shopkeeper).
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void OpenShop(UShopComponent* Shop);

	// B: opens or closes the build panel (plots and unlocked buildings).
	UFUNCTION(BlueprintCallable, Category = "Build")
	void ToggleBuildMode();

	// F1: hides the first-day prompts for the rest of the game.
	UFUNCTION(BlueprintCallable, Category = "Guide")
	void SkipGuide();

	// F10: opens or closes the settings menu. The pause and main menus open it too.
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ToggleSettings();

	// Esc: opens or closes the pause menu.
	UFUNCTION(BlueprintCallable, Category = "Menus")
	void TogglePauseMenu();

	// Shows the title screen, with the farm paused behind it.
	UFUNCTION(BlueprintCallable, Category = "Menus")
	void ShowMainMenu();

	UFUNCTION(BlueprintCallable, Category = "Menus")
	void ShowPauseMenu();

	// Closes whatever menu is open and hands control back to the player.
	UFUNCTION(BlueprintCallable, Category = "Menus")
	void CloseMenus();

	// Opens the slot list to write (bSaving) or read a save. Origin is the menu that
	// Back returns to.
	void OpenSaveSlots(bool bSaving, EFarmMenu Origin);

	// Opens settings so closing it returns to Origin instead of to the farm.
	void OpenSettingsFrom(EFarmMenu Origin);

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

protected:
	
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> LookAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> MoveAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> JumpAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> InteractAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> UseItemAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> PlaceTileAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> RemoveTileAction;
	
	void Look(const FInputActionValue& Value);
	
	void Move(const FInputActionValue& Value);
	
	void Interact();
	
	void UseItem(const FInputActionValue& Value);

	void PlaceTile(const FInputActionValue& Value);
	
	void RemoveTile(const FInputActionValue& Value);
	
	UPROPERTY()
	TObjectPtr<ATileGrid> Grid;
	
	bool TraceFromView(FHitResult& OutHit, float Distance = 1000.f) const;
	
private:
	// The inventory or storage panel currently on screen, if any.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> OpenPanel;

	// Dims the world behind panels that stop the player moving.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> PanelBackdrop;

	bool bPanelBlocksMovement = false;

	// Which menu a sub-screen should reopen when it closes.
	EFarmMenu MenuOrigin = EFarmMenu::None;

	void SetFarmPaused(bool bPaused);

	void ShowPanel(UUserWidget* Panel, const FVector2D& Size, const FAnchors& Anchors, const FVector2D& Alignment,
		const FVector2D& Offset, bool bBlockMovement);
	void ClosePanel();
	
};
