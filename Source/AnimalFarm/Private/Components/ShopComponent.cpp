#include "Components/ShopComponent.h"

#include "Audio/FarmAudioSubsystem.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Components/FirstDayGuideComponent.h"
#include "Components/InventoryComponent.h"
#include "Data/ItemCatalog.h"

UShopComponent::UShopComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	BuyableTypes = { EItemType::Seed, EItemType::AnimalCrate, EItemType::BuildingMaterial, EItemType::BuildingBlueprint };
	SellableTypes = { EItemType::Crop, EItemType::GrownAnimal, EItemType::AnimalProduct, EItemType::Goods };
}

int64 UShopComponent::GetBuyTotal(const UItemDataAsset* Item, int32 Quantity)
{
	if (!IsValid(Item) || Quantity <= 0) return 0;
	return static_cast<int64>(Item->GetItemData().BuyPrice) * Quantity;
}

int64 UShopComponent::GetSellTotal(const UItemDataAsset* Item, int32 Quantity)
{
	if (!IsValid(Item) || Quantity <= 0) return 0;
	return static_cast<int64>(Item->GetItemData().SellPrice) * Quantity;
}

TArray<UItemDataAsset*> UShopComponent::GetBuyableItems() const
{
	TArray<UItemDataAsset*> Result;
	if (!Stock.IsEmpty())
	{
		for (UItemDataAsset* Item : Stock)
		{
			if (IsValid(Item)) Result.AddUnique(Item);
		}
		return Result;
	}
	if (Catalog)
	{
		for (UItemDataAsset* Item : Catalog->Items)
		{
			if (IsValid(Item) && BuyableTypes.Contains(Item->GetItemData().ItemType)) Result.Add(Item);
		}
	}
	return Result;
}

bool UShopComponent::IsForSale(const UItemDataAsset* Item) const
{
	if (!IsValid(Item) || !BuyableTypes.Contains(Item->GetItemData().ItemType)) return false;
	auto Matches = [Item](const TObjectPtr<UItemDataAsset>& Entry) { return Entry.Get() == Item; };
	if (!Stock.IsEmpty()) return Stock.ContainsByPredicate(Matches);
	return Catalog && Catalog->Items.ContainsByPredicate(Matches);
}

bool UShopComponent::WillBuy(const UItemDataAsset* Item) const
{
	return IsValid(Item) && SellableTypes.Contains(Item->GetItemData().ItemType);
}

bool UShopComponent::IsUnlockedFor(const AActor* Buyer, const UItemDataAsset* Item)
{
	if (!IsValid(Item)) return false;
	const UFarmProgressComponent* Progress = UFarmProgressComponent::Find(Buyer);
	return !Progress || Progress->IsUnlocked(Item->GetItemData());
}

EShopResult UShopComponent::CanBuy(const UInventoryComponent* Inventory, const UCurrencyComponent* Wallet, UItemDataAsset* Item, int32 Quantity) const
{
	if (!Inventory || !Wallet || !IsValid(Item) || Quantity <= 0) return EShopResult::InvalidRequest;
	if (!IsForSale(Item)) return EShopResult::NotForSale;
	if (!IsUnlockedFor(Inventory->GetOwner(), Item)) return EShopResult::Locked;
	if (!Wallet->CanAfford(GetBuyTotal(Item, Quantity))) return EShopResult::InsufficientFunds;
	if (Inventory->GetAddableQuantity(Item) < Quantity) return EShopResult::InsufficientSpace;
	return EShopResult::Success;
}

EShopResult UShopComponent::CanSell(const UInventoryComponent* Inventory, const UCurrencyComponent* Wallet, UItemDataAsset* Item, int32 Quantity) const
{
	if (!Inventory || !Wallet || !IsValid(Item) || Quantity <= 0) return EShopResult::InvalidRequest;
	if (!WillBuy(Item)) return EShopResult::NotSellable;
	if (Inventory->GetQuantity(Item) < Quantity) return EShopResult::InsufficientItems;
	if (!Wallet->CanReceive(GetSellTotal(Item, Quantity))) return EShopResult::WalletFull;
	return EShopResult::Success;
}

EShopResult UShopComponent::Buy(UInventoryComponent* Inventory, UCurrencyComponent* Wallet, UItemDataAsset* Item, int32 Quantity)
{
	const EShopResult Result = CanBuy(Inventory, Wallet, Item, Quantity);
	if (Result != EShopResult::Success) return Result;
	const int64 Total = GetBuyTotal(Item, Quantity);
	// Free items (price 0) skip the wallet; TrySpend rejects zero amounts.
	if (Total > 0 && !Wallet->TrySpend(Total)) return EShopResult::InsufficientFunds;
	const int32 Added = Inventory->AddItems(Item, Quantity);
	if (Added != Quantity)
	{
		// Space was checked above, so this only guards against a misbehaving override.
		if (Added > 0) Inventory->RemoveItems(Item, Added);
		if (Total > 0) Wallet->AddMoney(Total);
		return EShopResult::InsufficientSpace;
	}
	UFarmAudioSubsystem::Play(this, EFarmSound::Buy);
	if (Item->GetItemData().ItemType == EItemType::Seed) UFirstDayGuideComponent::Report(Inventory->GetOwner(), EGuideStep::BuySeeds);
	OnTransaction.Broadcast(Item, Quantity, Total, true);
	return EShopResult::Success;
}

EShopResult UShopComponent::Sell(UInventoryComponent* Inventory, UCurrencyComponent* Wallet, UItemDataAsset* Item, int32 Quantity)
{
	const EShopResult Result = CanSell(Inventory, Wallet, Item, Quantity);
	if (Result != EShopResult::Success) return Result;
	if (!Inventory->RemoveItems(Item, Quantity)) return EShopResult::InsufficientItems;
	const int64 Total = GetSellTotal(Item, Quantity);
	if (Total > 0) Wallet->AddMoney(Total);
	UFarmProgressComponent::ReportMoneyEarned(Inventory->GetOwner(), Total);
	UFarmAudioSubsystem::Play(this, EFarmSound::Sell);
	UFirstDayGuideComponent::Report(Inventory->GetOwner(), EGuideStep::Sell);
	OnTransaction.Broadcast(Item, Quantity, Total, false);
	return EShopResult::Success;
}
