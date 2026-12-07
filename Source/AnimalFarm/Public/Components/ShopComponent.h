#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/ItemDataAsset.h"
#include "ShopComponent.generated.h"

class UCurrencyComponent;
class UInventoryComponent;
class UItemCatalog;

UENUM(BlueprintType)
enum class EShopResult : uint8
{
	Success,
	InvalidRequest UMETA(ToolTip = "Missing item/inventory/wallet, or a nonpositive quantity."),
	NotForSale UMETA(ToolTip = "The shop does not stock this item."),
	NotSellable UMETA(ToolTip = "The shop does not buy this item type."),
	InsufficientFunds,
	InsufficientSpace,
	InsufficientItems,
	WalletFull UMETA(ToolTip = "The sale would push money past the maximum total."),
	Locked UMETA(ToolTip = "The buyer has not cleared enough land or earned enough yet (#50).")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnShopTransaction, UItemDataAsset*, Item, int32, Quantity, int64, Total, bool, bBought);

// Buy/sell rules for a shop actor. Prices come from each item's DT_Items row
// (UItemDataAsset::GetItemData). Every transaction is validated before anything changes,
// so a failed call leaves inventory and money untouched.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UShopComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShopComponent();

	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FOnShopTransaction OnTransaction;

	UFUNCTION(BlueprintCallable, Category = "Shop")
	EShopResult Buy(UInventoryComponent* Inventory, UCurrencyComponent* Wallet, UItemDataAsset* Item, int32 Quantity = 1);

	UFUNCTION(BlueprintCallable, Category = "Shop")
	EShopResult Sell(UInventoryComponent* Inventory, UCurrencyComponent* Wallet, UItemDataAsset* Item, int32 Quantity = 1);

	// Same validation as Buy/Sell without changing anything; use it to grey out UI buttons.
	UFUNCTION(BlueprintPure, Category = "Shop")
	EShopResult CanBuy(const UInventoryComponent* Inventory, const UCurrencyComponent* Wallet, UItemDataAsset* Item, int32 Quantity = 1) const;

	UFUNCTION(BlueprintPure, Category = "Shop")
	EShopResult CanSell(const UInventoryComponent* Inventory, const UCurrencyComponent* Wallet, UItemDataAsset* Item, int32 Quantity = 1) const;

	UFUNCTION(BlueprintPure, Category = "Shop")
	static int64 GetBuyTotal(const UItemDataAsset* Item, int32 Quantity = 1);

	UFUNCTION(BlueprintPure, Category = "Shop")
	static int64 GetSellTotal(const UItemDataAsset* Item, int32 Quantity = 1);

	// Explicit Stock, or every catalog item of a buyable type when Stock is empty.
	UFUNCTION(BlueprintPure, Category = "Shop")
	TArray<UItemDataAsset*> GetBuyableItems() const;

	UFUNCTION(BlueprintPure, Category = "Shop")
	bool IsForSale(const UItemDataAsset* Item) const;

	UFUNCTION(BlueprintPure, Category = "Shop")
	bool WillBuy(const UItemDataAsset* Item) const;

	// False while Item's unlock requirements are not met by the progress on Buyer. A buyer with
	// no UFarmProgressComponent is never locked out.
	UFUNCTION(BlueprintPure, Category = "Shop")
	static bool IsUnlockedFor(const AActor* Buyer, const UItemDataAsset* Item);

	// Optional explicit list of items for sale. Leave empty to sell from Catalog by type.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TArray<TObjectPtr<UItemDataAsset>> Stock;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TObjectPtr<UItemCatalog> Catalog;

	// Types the player can buy here: seeds, baby animals, building materials, blueprints.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TSet<EItemType> BuyableTypes;

	// Types the shop buys back: grown crops, grown animals and their products.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TSet<EItemType> SellableTypes;

	// Heading on the shop screen. Empty: "Shop".
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	FText ShopTitle;

	// Line under the heading. The shopkeeper sets it each time the shop opens (#19). Empty:
	// the usual tagline.
	UPROPERTY(Transient, BlueprintReadWrite, Category = "Shop")
	FText Greeting;
};
