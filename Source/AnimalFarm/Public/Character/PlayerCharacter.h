// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "PlayerCharacter.generated.h"

class UInventoryComponent;
struct FInputActionValue;
class UInputAction;
class UCameraComponent;
class USpringArmComponent;
class ATileGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEnergyChanged, float, CurrentEnergy, float, MaxEnergy);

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
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInventoryComponent> InventoryComponent;

protected:
	
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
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
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> PlaceTileAction;
	
	UPROPERTY(EditAnywhere, Category = "Input Actions")
	TObjectPtr<UInputAction> RemoveTileAction;
	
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
	void PlaceTile(const FInputActionValue& Value);
	void RemoveTile(const FInputActionValue& Value);

	UPROPERTY()
	TObjectPtr<ATileGrid> Grid;

	bool TraceFromView(FHitResult& OutHit, float Distance = 1000.f) const;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Energy")
	float Energy = 20.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Energy")
	float MaxEnergy = 100.0f;
	
private:
	bool bIsPoweringUp = false;
	
};
