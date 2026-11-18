// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "PlayerCharacter.generated.h"

class UBuildModeComponent;
class UCurrencyComponent;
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

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEnergyChanged, float, CurrentEnergy, float, MaxEnergy);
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
	
	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category = "Events")
	FOnEnergyChanged OnEnergyChanged;
	
	UFUNCTION(BlueprintCallable, Category = "Energy")
	void RestoreEnergy(float Amount);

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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCurrencyComponent> CurrencyComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBuildModeComponent> BuildModeComponent;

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
	TObjectPtr<UInputAction> FlyAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> LandAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> InteractAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> UseItemAction;
	
	void Look(const FInputActionValue& Value);
	
	void Move(const FInputActionValue& Value);
	
	void Interact();
	
	void OnJumpStart();
	void OnJumpOngoing();
	void OnJumpCanceled();
	void OnJumpCompleted();
	
	void Fly(const FInputActionValue& Value);
	void Land();
	
	void UseItem(const FInputActionValue& Value);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Energy")
	float Energy = 20.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Energy")
	float MaxEnergy = 100.0f;
	
private:
	// The inventory or storage panel currently on screen, if any.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> OpenPanel;

	bool bPanelBlocksMovement = false;

	void ShowPanel(UUserWidget* Panel, const FVector2D& Size, const FAnchors& Anchors, const FVector2D& Alignment,
		const FVector2D& Offset, bool bBlockMovement);
	void ClosePanel();

	bool bIsPoweringUp = false;
	
};
