#include "Components/FarmOrdersComponent.h"

#include "Components/CurrencyComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "GameFramework/Actor.h"
#include "UObject/ConstructorHelpers.h"

UFarmOrdersComponent::UFarmOrdersComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// Each thing the farm makes, and what the shop has to have unlocked before it can be made.
	OrderSources.Add(TEXT("Wheat"), TEXT("WheatSeed"));
	OrderSources.Add(TEXT("Carrot"), TEXT("CarrotSeed"));
	OrderSources.Add(TEXT("Potato"), TEXT("PotatoSeed"));
	OrderSources.Add(TEXT("Wool"), TEXT("SheepCrate"));
	OrderSources.Add(TEXT("Milk"), TEXT("CowCrate"));
	OrderSources.Add(TEXT("Flour"), TEXT("MillBlueprint"));
	OrderSources.Add(TEXT("Cheese"), TEXT("CheesePressBlueprint"));
	OrderSources.Add(TEXT("Cloth"), TEXT("LoomBlueprint"));

	Customers = {
		TEXT("Rosa the baker"), TEXT("Old Tom"), TEXT("The village inn"), TEXT("Mayor Hilde"),
		TEXT("Pip at the market"), TEXT("The tailor"), TEXT("The school kitchen"), TEXT("Granny Mae"),
	};

	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) ItemCatalog = DefaultCatalog.Object;
}

void UFarmOrdersComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Seed == 0) Seed = FMath::Rand() | 1;
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this))
	{
		Cycle->OnNewDay.AddUniqueDynamic(this, &UFarmOrdersComponent::HandleNewDay);
		// The first morning's orders. Loading a farm replaces them with the saved ones.
		PostOrders(Cycle->GetDay());
	}
}

void UFarmOrdersComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this)) Cycle->OnNewDay.RemoveDynamic(this, &UFarmOrdersComponent::HandleNewDay);
	Super::EndPlay(Reason);
}

void UFarmOrdersComponent::HandleNewDay(int32 Day)
{
	PostOrders(Day);
}

UFarmOrdersComponent* UFarmOrdersComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UFarmOrdersComponent>() : nullptr;
}

UItemDataAsset* UFarmOrdersComponent::FindItem(FName ItemID) const
{
	return ItemCatalog ? ItemCatalog->FindItem(ItemID) : nullptr;
}

bool UFarmOrdersComponent::IsSourceUnlocked(FName SourceID) const
{
	if (SourceID.IsNone()) return true;
	const UItemDataAsset* Source = FindItem(SourceID);
	if (!Source) return false;
	const FItemData Data = Source->GetItemData();
	if (const UFarmProgressComponent* Progress = UFarmProgressComponent::Find(GetOwner())) return Progress->IsUnlocked(Data);
	return Data.UnlockTilesCleared <= 0 && Data.UnlockMoneyEarned <= 0;
}

TArray<UItemDataAsset*> UFarmOrdersComponent::GetOrderableItems() const
{
	TArray<UItemDataAsset*> Items;
	for (const TPair<FName, FName>& Source : OrderSources)
	{
		UItemDataAsset* Item = FindItem(Source.Key);
		if (Item && Item->GetItemData().SellPrice > 0 && IsSourceUnlocked(Source.Value)) Items.Add(Item);
	}
	// Map order isn't fixed; sort so the same seed always picks the same items.
	Items.Sort([](const UItemDataAsset& A, const UItemDataAsset& B) { return A.GetItemData().ItemID.LexicalLess(B.GetItemData().ItemID); });
	return Items;
}

int32 UFarmOrdersComponent::GetTargetOrderValue() const
{
	const UFarmProgressComponent* Progress = UFarmProgressComponent::Find(GetOwner());
	const float Earned = Progress ? Progress->GetMoneyEarned() : 0.0f;
	return FMath::Clamp(FMath::RoundToInt(BaseOrderValue + Earned * OrderValuePerMoneyEarned), BaseOrderValue, FMath::Max(MaxOrderValue, BaseOrderValue));
}

int32 UFarmOrdersComponent::PostOrders(int32 Day)
{
	if (Day <= PostedDay) return 0;
	PostedDay = Day;

	// Orders past their last day leave. Whatever was already handed over is paid for at the
	// shop's price, so a part-filled order isn't wasted.
	int32 Expired = 0;
	int64 PartPay = 0;
	for (int32 Index = Orders.Num() - 1; Index >= 0; --Index)
	{
		if (Orders[Index].DueDay >= Day) continue;
		if (const UItemDataAsset* Item = FindItem(Orders[Index].ItemID)) PartPay += static_cast<int64>(Item->GetItemData().SellPrice) * Orders[Index].Delivered;
		++Expired;
		Orders.RemoveAt(Index);
	}
	UCurrencyComponent* Wallet = GetOwner() ? GetOwner()->FindComponentByClass<UCurrencyComponent>() : nullptr;
	if (PartPay > 0 && Wallet && Wallet->AddMoney(PartPay)) UFarmProgressComponent::ReportMoneyEarned(GetOwner(), PartPay);
	MissedOrders += Expired;

	TArray<UItemDataAsset*> Choices = GetOrderableItems();
	FRandomStream Stream(static_cast<int32>(HashCombine(GetTypeHash(Seed), GetTypeHash(Day))));
	int32 Posted = 0;
	// One order per kind of thing, so the board grows as the farm learns to make more.
	while (Orders.Num() < FMath::Min(MaxOrders, Choices.Num()))
	{
		TArray<UItemDataAsset*> Fresh = Choices.FilterByPredicate([this](const UItemDataAsset* Item)
		{
			return !Orders.ContainsByPredicate([Item](const FFarmOrder& Order) { return Order.ItemID == Item->GetItemData().ItemID; });
		});
		if (Fresh.IsEmpty()) break;
		const FItemData Data = Fresh[Stream.RandRange(0, Fresh.Num() - 1)]->GetItemData();

		const float Value = GetTargetOrderValue() * Stream.FRandRange(0.7f, 1.3f);
		const int32 MaxQuantity = FMath::Clamp(Data.MaxStackSize, 1, 40);
		FFarmOrder Order;
		Order.ItemID = Data.ItemID;
		Order.Quantity = FMath::Clamp(FMath::RoundToInt(Value / FMath::Max(Data.SellPrice, 1)), 1, MaxQuantity);
		// Rounded to $5 so rewards read cleanly.
		Order.Reward = FMath::Max(5, FMath::RoundToInt(Data.SellPrice * Order.Quantity * RewardMultiplier / 5.0f) * 5);
		Order.DueDay = Day + Stream.RandRange(FMath::Max(MinDaysToFill, 1), FMath::Max(MaxDaysToFill, MinDaysToFill)) - 1;
		// Someone not already waiting on an order, while there's anyone left.
		TArray<FString> Free = Customers.FilterByPredicate([this](const FString& Name)
		{
			return !Orders.ContainsByPredicate([&Name](const FFarmOrder& Other) { return Other.Customer == Name; });
		});
		const TArray<FString>& Callers = Free.IsEmpty() ? Customers : Free;
		Order.Customer = Callers.IsEmpty() ? FString(TEXT("A neighbour")) : Callers[Stream.RandRange(0, Callers.Num() - 1)];
		Orders.Add(Order);
		++Posted;
	}

	LastPosted = Posted;
	LastExpired = Expired;
	if (Posted > 0 || Expired > 0)
	{
		OnOrdersPosted.Broadcast(Posted, Expired);
		OnOrdersChanged.Broadcast();
	}
	return Posted;
}

int32 UFarmOrdersComponent::GetDeliverableCount(int32 Index, const UInventoryComponent* Inventory) const
{
	if (!Orders.IsValidIndex(Index) || !Inventory) return 0;
	UItemDataAsset* Item = FindItem(Orders[Index].ItemID);
	return Item ? FMath::Min(Orders[Index].GetRemaining(), Inventory->GetQuantity(Item)) : 0;
}

EOrderDeliveryResult UFarmOrdersComponent::Deliver(int32 Index, UInventoryComponent* Inventory, UCurrencyComponent* Wallet)
{
	if (!Orders.IsValidIndex(Index)) return EOrderDeliveryResult::NoOrder;
	FFarmOrder& Order = Orders[Index];
	UItemDataAsset* Item = FindItem(Order.ItemID);
	const int32 Give = GetDeliverableCount(Index, Inventory);
	if (!Item || Give <= 0) return EOrderDeliveryResult::NothingToGive;

	const bool bFills = Give >= Order.GetRemaining();
	if (bFills && Wallet && !Wallet->CanReceive(Order.Reward)) return EOrderDeliveryResult::WalletFull;
	if (!Inventory->RemoveItems(Item, Give)) return EOrderDeliveryResult::NothingToGive;
	Order.Delivered += Give;
	if (!bFills)
	{
		OnOrdersChanged.Broadcast();
		return EOrderDeliveryResult::Delivered;
	}

	const int32 Reward = Order.Reward;
	Orders.RemoveAt(Index);
	++CompletedOrders;
	if (Wallet) Wallet->AddMoney(Reward);
	UFarmProgressComponent::ReportMoneyEarned(GetOwner(), Reward);
	OnOrdersChanged.Broadcast();
	return EOrderDeliveryResult::Completed;
}

void UFarmOrdersComponent::GetSaveState(TArray<FFarmOrder>& OutOrders, int32& OutCompleted, int32& OutMissed, int32& OutSeed, int32& OutPostedDay) const
{
	OutOrders = Orders;
	OutCompleted = CompletedOrders;
	OutMissed = MissedOrders;
	OutSeed = Seed;
	OutPostedDay = PostedDay;
}

void UFarmOrdersComponent::RestoreState(const TArray<FFarmOrder>& InOrders, int32 InCompleted, int32 InMissed, int32 InSeed, int32 InPostedDay)
{
	Orders = InOrders;
	CompletedOrders = InCompleted;
	MissedOrders = InMissed;
	if (InSeed != 0) Seed = InSeed;
	PostedDay = InPostedDay;
	OnOrdersChanged.Broadcast();
}
