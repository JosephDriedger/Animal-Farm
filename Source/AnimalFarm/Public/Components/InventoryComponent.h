#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

class AItemPickup;
class UItemDataAsset;

USTRUCT(BlueprintType)
struct ANIMALFARM_API FInventoryStack
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UItemDataAsset> Item = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Quantity = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHeldItemChanged, int32, SlotIndex, UItemDataAsset*, Item, int32, Quantity);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryUpdated OnInventoryUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnHeldItemChanged OnHeldItemChanged;

	// Single-item compatibility wrappers used by existing pickup Blueprints.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(UItemDataAsset* Item);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItem(UItemDataAsset* Item);

	// Returns the accepted quantity. The caller retains any remainder.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 AddItems(UItemDataAsset* Item, int32 Quantity);

	// Removal is atomic: insufficient quantity leaves inventory unchanged.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItems(UItemDataAsset* Item, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveFromSlot(int32 SlotIndex, int32 Quantity);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetQuantity(UItemDataAsset* TargetItem) const;

	// Units of Item that AddItems would accept right now (partial stacks plus empty slots).
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetAddableQuantity(UItemDataAsset* Item) const;

	// Moves up to Quantity units from one of this inventory's slots into Target.
	// Returns the units moved; anything Target cannot accept stays in the source slot.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 TransferTo(UInventoryComponent* Target, int32 SlotIndex, int32 Quantity);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	TArray<FInventoryStack> GetSlots() const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	FInventoryStack GetSlot(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetCapacity() const { return FMath::Max(0, Capacity); }

	// Legacy view: one entry per unit, matching the previous GetItems contract.
	UFUNCTION(BlueprintPure, Category = "Inventory")
	TArray<UItemDataAsset*> GetItems() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool SelectSlot(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ClearSelection();

	// The first slots, shown on the HUD hotbar and picked with the number keys.
	static constexpr int32 HotbarSize = 8;

	// Holds what is in hotbar slot HotbarIndex, or nothing when it is empty. False when out of range.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool SelectHotbarSlot(int32 HotbarIndex);

	// Holds the next (Direction > 0) or previous filled hotbar slot, wrapping around. False when
	// the hotbar is empty.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool CycleHotbar(int32 Direction);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetSelectedSlot() const { return SelectedSlot; }

	UFUNCTION(BlueprintPure, Category = "Inventory")
	UItemDataAsset* GetHeldItem() const { return GetSlot(SelectedSlot).Item; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool ConsumeHeldItem(int32 Quantity = 1);

	// A failed spawn/removal leaves contents unchanged.
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	AItemPickup* DropItem(int32 SlotIndex, int32 Quantity = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	AItemPickup* DropHeldItem(int32 Quantity = 1);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "0", ClampMax = "200"))
	int32 Capacity = 20;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<AItemPickup> PickupClass;

	// Retain serialized starting items from existing character Blueprints.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	TArray<TObjectPtr<UItemDataAsset>> Items;

private:
	UPROPERTY(Transient)
	TArray<FInventoryStack> Slots;

	UPROPERTY(Transient)
	int32 SelectedSlot = INDEX_NONE;

	void InitializeSlots();
	void NotifyChanged();
};
