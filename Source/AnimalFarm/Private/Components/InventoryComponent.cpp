#include "Components/InventoryComponent.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Data/ItemDataAsset.h"
#include "Engine/World.h"
#include "Interactable/ItemPickup.h"
#include "Kismet/GameplayStatics.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	PickupClass = AItemPickup::StaticClass();
}

void UInventoryComponent::InitializeSlots()
{
	if (Slots.IsEmpty()) Slots.SetNum(GetCapacity());
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	InitializeSlots();
	for (UItemDataAsset* Item : Items)
	{
		if (!AddItem(Item))
		{
			UE_LOG(LogTemp, Warning, TEXT("Starting item does not fit in inventory on %s"), *GetNameSafe(GetOwner()));
		}
	}
}

bool UInventoryComponent::AddItem(UItemDataAsset* Item)
{
	return AddItems(Item, 1) == 1;
}

int32 UInventoryComponent::AddItems(UItemDataAsset* Item, int32 Quantity)
{
	if (!IsValid(Item) || Quantity <= 0) return 0;
	const FItemData Data = Item->GetItemData();
	if (Data.ItemID.IsNone() || Data.MaxStackSize < 1) return 0;
	InitializeSlots();
	int32 Remaining = Quantity;
	// Fill existing stacks before allocating empty slots.
	for (FInventoryStack& Stack : Slots)
	{
		if (Stack.Item != Item || Stack.Quantity >= Data.MaxStackSize) continue;
		const int32 Added = FMath::Min(Remaining, Data.MaxStackSize - Stack.Quantity);
		Stack.Quantity += Added;
		Remaining -= Added;
		if (Remaining == 0) break;
	}
	for (int32 Index = 0; Remaining > 0 && Index < Slots.Num(); ++Index)
	{
		FInventoryStack& Stack = Slots[Index];
		if (Stack.Item) continue;
		Stack.Item = Item;
		Stack.Quantity = FMath::Min(Remaining, Data.MaxStackSize);
		Remaining -= Stack.Quantity;
	}
	const int32 Added = Quantity - Remaining;
	if (Added > 0)
	{
		if (SelectedSlot == INDEX_NONE)
		{
			for (int32 Index = 0; Index < Slots.Num(); ++Index)
			{
				if (Slots[Index].Item) { SelectedSlot = Index; break; }
			}
		}
		NotifyChanged();
	}
	return Added;
}

bool UInventoryComponent::RemoveItem(UItemDataAsset* Item)
{
	return RemoveItems(Item, 1);
}

bool UInventoryComponent::RemoveItems(UItemDataAsset* Item, int32 Quantity)
{
	if (!IsValid(Item) || Quantity <= 0 || GetQuantity(Item) < Quantity) return false;
	int32 Remaining = Quantity;
	for (FInventoryStack& Stack : Slots)
	{
		if (Stack.Item != Item) continue;
		const int32 Removed = FMath::Min(Remaining, Stack.Quantity);
		Stack.Quantity -= Removed;
		Remaining -= Removed;
		if (Stack.Quantity == 0) Stack = FInventoryStack();
		if (Remaining == 0) break;
	}
	NotifyChanged();
	return true;
}

bool UInventoryComponent::RemoveFromSlot(int32 SlotIndex, int32 Quantity)
{
	if (!Slots.IsValidIndex(SlotIndex) || Quantity <= 0 || Slots[SlotIndex].Quantity < Quantity) return false;
	FInventoryStack& Stack = Slots[SlotIndex];
	Stack.Quantity -= Quantity;
	if (Stack.Quantity == 0) Stack = FInventoryStack();
	NotifyChanged();
	return true;
}

int32 UInventoryComponent::GetQuantity(UItemDataAsset* TargetItem) const
{
	if (!TargetItem) return 0;
	int64 Total = 0;
	for (const FInventoryStack& Stack : Slots)
	{
		if (Stack.Item == TargetItem) Total += Stack.Quantity;
	}
	return static_cast<int32>(FMath::Min<int64>(Total, MAX_int32));
}

int32 UInventoryComponent::GetAddableQuantity(UItemDataAsset* Item) const
{
	if (!IsValid(Item)) return 0;
	const FItemData Data = Item->GetItemData();
	if (Data.ItemID.IsNone() || Data.MaxStackSize < 1) return 0;
	const TArray<FInventoryStack> View = GetSlots();
	int64 Space = 0;
	for (const FInventoryStack& Stack : View)
	{
		if (!Stack.Item) Space += Data.MaxStackSize;
		else if (Stack.Item == Item) Space += FMath::Max(0, Data.MaxStackSize - Stack.Quantity);
	}
	return static_cast<int32>(FMath::Min<int64>(Space, MAX_int32));
}

int32 UInventoryComponent::TransferTo(UInventoryComponent* Target, int32 SlotIndex, int32 Quantity)
{
	const FInventoryStack Stack = GetSlot(SlotIndex);
	if (!IsValid(Target) || Target == this || !Stack.Item || Quantity <= 0) return 0;
	const int32 Moved = Target->AddItems(Stack.Item, FMath::Min(Quantity, Stack.Quantity));
	// The source slot held at least Moved units, so this removal cannot fail.
	if (Moved > 0) RemoveFromSlot(SlotIndex, Moved);
	return Moved;
}

namespace InventorySlots
{
	int32 MaxStack(const UItemDataAsset* Item)
	{
		return Item ? FMath::Max(1, Item->GetItemData().MaxStackSize) : 0;
	}
}

int32 UInventoryComponent::MoveSlot(int32 From, int32 To, int32 Quantity)
{
	InitializeSlots();
	if (!Slots.IsValidIndex(From) || !Slots.IsValidIndex(To) || From == To || Quantity <= 0) return 0;
	FInventoryStack& Source = Slots[From];
	FInventoryStack& Target = Slots[To];
	if (!Source.Item) return 0;
	const int32 Wanted = FMath::Min(Quantity, Source.Quantity);
	const bool bWhole = Wanted == Source.Quantity;
	int32 Moved = 0;
	if (!Target.Item || Target.Item == Source.Item)
	{
		const int32 Room = InventorySlots::MaxStack(Source.Item) - Target.Quantity;
		Moved = FMath::Clamp(Wanted, 0, Room);
		if (Moved == 0) return 0;
		Target.Item = Source.Item;
		Target.Quantity += Moved;
		Source.Quantity -= Moved;
		if (Source.Quantity == 0) Source = FInventoryStack();
		if (SelectedSlot == From && Source.Quantity == 0) SelectedSlot = To;
	}
	else if (bWhole)
	{
		// A different item: the two stacks change places, and the hand follows the held one.
		Swap(Source, Target);
		Moved = Target.Quantity;
		if (SelectedSlot == From) SelectedSlot = To;
		else if (SelectedSlot == To) SelectedSlot = From;
	}
	if (Moved > 0) NotifyChanged();
	return Moved;
}

int32 UInventoryComponent::QuickMove(int32 SlotIndex)
{
	InitializeSlots();
	if (!Slots.IsValidIndex(SlotIndex) || !Slots[SlotIndex].Item) return 0;
	const int32 HotbarEnd = FMath::Min(HotbarSize, Slots.Num());
	// The other part of the inventory: the bag for a hotbar slot, the hotbar for a bag slot.
	const int32 First = IsHotbarSlot(SlotIndex) ? HotbarEnd : 0;
	const int32 Last = IsHotbarSlot(SlotIndex) ? Slots.Num() : HotbarEnd;
	UItemDataAsset* Item = Slots[SlotIndex].Item;
	const int32 Start = Slots[SlotIndex].Quantity;
	// Matching stacks first, then empty slots.
	for (int32 Pass = 0; Pass < 2 && Slots[SlotIndex].Item == Item; ++Pass)
	{
		for (int32 Index = First; Index < Last && Slots[SlotIndex].Item == Item; ++Index)
		{
			const bool bMatch = Slots[Index].Item == Item;
			if ((Pass == 0 && bMatch) || (Pass == 1 && !Slots[Index].Item)) MoveSlot(SlotIndex, Index, Slots[SlotIndex].Quantity);
		}
	}
	return Start - (Slots[SlotIndex].Item == Item ? Slots[SlotIndex].Quantity : 0);
}

bool UInventoryComponent::SwapWithHotbar(int32 SlotIndex, int32 HotbarIndex)
{
	InitializeSlots();
	if (!Slots.IsValidIndex(SlotIndex) || !IsHotbarSlot(HotbarIndex) || !Slots.IsValidIndex(HotbarIndex)) return false;
	if (SlotIndex == HotbarIndex) return true;
	if (!Slots[SlotIndex].Item && !Slots[HotbarIndex].Item) return false;
	Swap(Slots[SlotIndex], Slots[HotbarIndex]);
	if (SelectedSlot == SlotIndex) SelectedSlot = HotbarIndex;
	else if (SelectedSlot == HotbarIndex) SelectedSlot = SlotIndex;
	NotifyChanged();
	return true;
}

int32 UInventoryComponent::AddItemsToSlot(int32 SlotIndex, UItemDataAsset* Item, int32 Quantity)
{
	InitializeSlots();
	if (!IsValid(Item) || Quantity <= 0 || !Slots.IsValidIndex(SlotIndex)) return 0;
	if (Item->GetItemData().ItemID.IsNone()) return 0;
	FInventoryStack& Stack = Slots[SlotIndex];
	if (Stack.Item && Stack.Item != Item) return 0;
	const int32 Added = FMath::Clamp(Quantity, 0, InventorySlots::MaxStack(Item) - Stack.Quantity);
	if (Added == 0) return 0;
	Stack.Item = Item;
	Stack.Quantity += Added;
	NotifyChanged();
	return Added;
}

void UInventoryComponent::SetCapacity(int32 NewCapacity)
{
	if (Slots.IsEmpty()) Capacity = FMath::Clamp(NewCapacity, 0, 200);
}

TArray<FInventoryStack> UInventoryComponent::GetSlots() const
{
	TArray<FInventoryStack> Result = Slots;
	if (Result.IsEmpty()) Result.SetNum(GetCapacity());
	return Result;
}

FInventoryStack UInventoryComponent::GetSlot(int32 SlotIndex) const
{
	return Slots.IsValidIndex(SlotIndex) ? Slots[SlotIndex] : FInventoryStack();
}

TArray<UItemDataAsset*> UInventoryComponent::GetItems() const
{
	TArray<UItemDataAsset*> Result;
	for (const FInventoryStack& Stack : Slots)
	{
		for (int32 Count = 0; Count < Stack.Quantity; ++Count) Result.Add(Stack.Item);
	}
	return Result;
}

bool UInventoryComponent::SelectSlot(int32 SlotIndex)
{
	if (!GetSlot(SlotIndex).Item) return false;
	if (SelectedSlot != SlotIndex)
	{
		SelectedSlot = SlotIndex;
		OnHeldItemChanged.Broadcast(SelectedSlot, GetHeldItem(), GetSlot(SelectedSlot).Quantity);
	}
	return true;
}

void UInventoryComponent::ClearSelection()
{
	if (SelectedSlot == INDEX_NONE) return;
	SelectedSlot = INDEX_NONE;
	OnHeldItemChanged.Broadcast(INDEX_NONE, nullptr, 0);
}

bool UInventoryComponent::SelectHotbarSlot(int32 HotbarIndex)
{
	if (HotbarIndex < 0 || HotbarIndex >= FMath::Min(HotbarSize, GetCapacity())) return false;
	if (!SelectSlot(HotbarIndex)) ClearSelection();
	return true;
}

bool UInventoryComponent::CycleHotbar(int32 Direction)
{
	const int32 Count = FMath::Min(HotbarSize, GetCapacity());
	if (Count <= 0) return false;
	const int32 Step = Direction < 0 ? -1 : 1;
	// From the held hotbar slot, or from just outside the bar when nothing in it is held.
	int32 Index = (SelectedSlot >= 0 && SelectedSlot < Count) ? SelectedSlot : (Step > 0 ? -1 : Count);
	for (int32 Tries = 0; Tries < Count; ++Tries)
	{
		Index = (Index + Step + Count) % Count;
		if (GetSlot(Index).Item) return SelectSlot(Index);
	}
	return false;
}

bool UInventoryComponent::ConsumeHeldItem(int32 Quantity)
{
	return RemoveFromSlot(SelectedSlot, Quantity);
}

void UInventoryComponent::NotifyChanged()
{
	if (!GetSlot(SelectedSlot).Item) SelectedSlot = INDEX_NONE;
	OnInventoryUpdated.Broadcast();
	OnHeldItemChanged.Broadcast(SelectedSlot, GetHeldItem(), GetSlot(SelectedSlot).Quantity);
}

AItemPickup* UInventoryComponent::DropItem(int32 SlotIndex, int32 Quantity)
{
	const FInventoryStack Stack = GetSlot(SlotIndex);
	AActor* Owner = GetOwner();
	if (!Stack.Item || Quantity <= 0 || Quantity > Stack.Quantity || !Owner || !GetWorld() || !PickupClass) return nullptr;
	const FVector Location = Owner->GetActorLocation() + Owner->GetActorForwardVector() * 120.0f;
	const FTransform Transform(Owner->GetActorRotation(), Location);
	AItemPickup* Pickup = GetWorld()->SpawnActorDeferred<AItemPickup>(PickupClass, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
	if (!Pickup) return nullptr;
	Pickup->Item = Stack.Item;
	Pickup->Quantity = Quantity;
	Pickup->bCollectOnOverlap = false;
	UGameplayStatics::FinishSpawningActor(Pickup, Transform);
	if (!IsValid(Pickup) || Pickup->IsActorBeingDestroyed() || GetSlot(SlotIndex).Item != Stack.Item || !RemoveFromSlot(SlotIndex, Quantity))
	{
		if (IsValid(Pickup)) Pickup->Destroy();
		return nullptr;
	}
	UFarmAudioSubsystem::PlayAtLocation(this, EFarmSound::Drop, Location);
	return Pickup;
}

AItemPickup* UInventoryComponent::DropHeldItem(int32 Quantity)
{
	return DropItem(SelectedSlot, Quantity);
}
