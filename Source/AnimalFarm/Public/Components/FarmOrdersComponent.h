#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FarmOrdersComponent.generated.h"

class UCurrencyComponent;
class UInventoryComponent;
class UItemCatalog;
class UItemDataAsset;

// One request on the order board: a customer wants Quantity of an item by the end of DueDay,
// and pays Reward for the lot, well over the shop's price.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FFarmOrder
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Orders")
	FName ItemID;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Orders")
	int32 Quantity = 1;

	// How many have been handed over so far. Orders can be filled a few at a time.
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Orders")
	int32 Delivered = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Orders")
	int32 Reward = 0;

	// The last day it can be filled.
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Orders")
	int32 DueDay = 1;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Orders")
	FString Customer;

	int32 GetRemaining() const { return FMath::Max(Quantity - Delivered, 0); }
};

UENUM(BlueprintType)
enum class EOrderDeliveryResult : uint8
{
	// Some handed over; the order still wants more.
	Delivered,
	// The last of it handed over and the reward paid.
	Completed,
	// The player has none of what it wants.
	NothingToGive,
	// No order at that index.
	NoOrder,
	// The reward wouldn't fit in the wallet, so nothing was handed over.
	WalletFull,
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFarmOrdersChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFarmOrdersPosted, int32, Posted, int32, Expired);

// The farm's order board: townsfolk ask for things the farm makes, a few at a time, and pay
// well for them. Each morning orders past their day leave, and new ones fill the board up to
// MaxOrders. They only ask for what the player can make, judged by what the shop has unlocked
// (OrderSources), and ask for more as the farm earns more, so there's always a goal for the day.
//
// Lives on the player beside the progress component, and is saved with the farm.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UFarmOrdersComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFarmOrdersComponent();

	// Any change: posted, delivered, completed, expired or loaded.
	UPROPERTY(BlueprintAssignable, Category = "Orders")
	FOnFarmOrdersChanged OnOrdersChanged;

	// A morning's new orders, and how many old ones ran out unfilled.
	UPROPERTY(BlueprintAssignable, Category = "Orders")
	FOnFarmOrdersPosted OnOrdersPosted;

	// The most orders the board holds at once. It never holds more than the kinds of thing the
	// farm can make, one order each, so a new farm sees fewer.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders", meta = (ClampMin = "1"))
	int32 MaxOrders = 3;

	// Days a new order gives, counting the day it's posted: 2 means "by the end of tomorrow".
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders", meta = (ClampMin = "1"))
	int32 MinDaysToFill = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders", meta = (ClampMin = "1"))
	int32 MaxDaysToFill = 4;

	// The reward over what the shop would pay for the same items.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders", meta = (ClampMin = "1.0"))
	float RewardMultiplier = 1.6f;

	// Shop value of a new farm's orders, and how much it grows with money earned.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders", meta = (ClampMin = "1"))
	int32 BaseOrderValue = 60;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders", meta = (ClampMin = "0.0"))
	float OrderValuePerMoneyEarned = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders", meta = (ClampMin = "1"))
	int32 MaxOrderValue = 1500;

	// What can be ordered, and the shop item that has to be unlocked first: an item's seed, the
	// crate of the animal that gives it, or the blueprint of the building that makes it.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	TMap<FName, FName> OrderSources;

	// Who places orders.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	TArray<FString> Customers;

	// Defaults to DA_ItemCatalog.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	TObjectPtr<UItemCatalog> ItemCatalog;

	UFUNCTION(BlueprintPure, Category = "Orders")
	const TArray<FFarmOrder>& GetOrders() const { return Orders; }

	UFUNCTION(BlueprintPure, Category = "Orders")
	int32 GetCompletedOrders() const { return CompletedOrders; }

	UFUNCTION(BlueprintPure, Category = "Orders")
	int32 GetMissedOrders() const { return MissedOrders; }

	// The last morning's posting: which day, how many new orders and how many ran out.
	int32 GetPostedDay() const { return PostedDay; }
	int32 GetLastPosted() const { return LastPosted; }
	int32 GetLastExpired() const { return LastExpired; }

	// The morning's work for Day: drops orders past their day, then fills the board. Does
	// nothing if Day's orders are already posted. Returns how many were posted.
	UFUNCTION(BlueprintCallable, Category = "Orders")
	int32 PostOrders(int32 Day);

	// Items an order can ask for now, given what the player has unlocked.
	UFUNCTION(BlueprintCallable, Category = "Orders")
	TArray<UItemDataAsset*> GetOrderableItems() const;

	UItemDataAsset* FindItem(FName ItemID) const;

	// How many of order Index the player could hand over from Inventory right now.
	UFUNCTION(BlueprintPure, Category = "Orders")
	int32 GetDeliverableCount(int32 Index, const UInventoryComponent* Inventory) const;

	// Hands over as much of order Index as Inventory has. Filling it pays the reward into
	// Wallet, counts as money earned and takes it off the board.
	UFUNCTION(BlueprintCallable, Category = "Orders")
	EOrderDeliveryResult Deliver(int32 Index, UInventoryComponent* Inventory, UCurrencyComponent* Wallet);

	// The orders as saved, and back again.
	void GetSaveState(TArray<FFarmOrder>& OutOrders, int32& OutCompleted, int32& OutMissed, int32& OutSeed, int32& OutPostedDay) const;
	void RestoreState(const TArray<FFarmOrder>& InOrders, int32 InCompleted, int32 InMissed, int32 InSeed, int32 InPostedDay);

	// Picks the orders; the same seed and day always post the same ones. Random for a new farm.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orders")
	int32 Seed = 0;

	// The orders component on Actor, if it has one.
	static UFarmOrdersComponent* Find(const AActor* Actor);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Orders")
	TArray<FFarmOrder> Orders;

	UPROPERTY(VisibleInstanceOnly, Category = "Orders")
	int32 CompletedOrders = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Orders")
	int32 MissedOrders = 0;

	// The day orders were last posted, so a day never posts twice.
	int32 PostedDay = 0;
	int32 LastPosted = 0;
	int32 LastExpired = 0;

	UFUNCTION()
	void HandleNewDay(int32 Day);

	// The shop value a new order aims for, from money earned so far.
	int32 GetTargetOrderValue() const;

	bool IsSourceUnlocked(FName SourceID) const;
};
