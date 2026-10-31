// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"


class UItemDataAsset;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEquippedItemChanged, UItemDataAsset*, NewEquippedItem);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UInventoryComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 Capacity = 20;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TArray<TObjectPtr<UItemDataAsset>> Items;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UItemDataAsset> EquippedItem;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryUpdated OnInventoryUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnEquippedItemChanged OnEquippedItemChanged;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(UItemDataAsset* Item);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItem(UItemDataAsset* Item);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetQuantity(UItemDataAsset* TargetItem) const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	TArray<UItemDataAsset*> GetItems() const{ return Items; };

	// Marks Item as the currently held/active item, shown highlighted in the HUD.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetEquippedItem(UItemDataAsset* Item);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	UItemDataAsset* GetEquippedItem() const { return EquippedItem; }
};
