#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "ShippingCart.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UStorageComponent;
class UItemDataAsset;

// What a cart sold overnight. Several carts' sales add up into one.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FShipment
{
	GENERATED_BODY()

	// Units sold.
	UPROPERTY(BlueprintReadOnly, Category = "Shipping")
	int32 Items = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Shipping")
	int64 Money = 0;

	bool IsEmpty() const { return Items <= 0; }
};

// The shipping cart: put crops, grown animals and animal products in it (press E to open it),
// and it sells them at the shop's prices at the start of the next day, so the player doesn't
// have to walk them to the shop. What the shop won't buy stays in the cart.
//
// Bought as a blueprint in the shop and placed in build mode on a 2x1 foundation.
UCLASS()
class ANIMALFARM_API AShippingCart : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AShippingCart();

	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	// Fired by every cart after it sells, with what it sold. The HUD shows it.
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnShipped, AShippingCart* /*Cart*/, const FShipment& /*Sold*/);
	static FOnShipped OnShipped;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStorageComponent> Storage;

	// Whether the shop buys Item (crops, grown animals, animal products) at a price above zero.
	UFUNCTION(BlueprintPure, Category = "Shipping")
	static bool CanShip(const UItemDataAsset* Item);

	// Sells everything shippable in the cart and pays Seller: the money goes into its wallet and
	// counts towards what it has earned. Returns what was sold. Nothing happens without a wallet.
	UFUNCTION(BlueprintCallable, Category = "Shipping")
	FShipment Ship(AActor* Seller);

	// What Ship would pay right now.
	UFUNCTION(BlueprintPure, Category = "Shipping")
	FShipment GetPendingShipment() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// A crate stretched into the cart's box. It blocks the player and takes the interact trace.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LeftWheel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RightWheel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Handle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shipping")
	TObjectPtr<UMaterialInterface> WheelMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shipping")
	FLinearColor WheelColor = FLinearColor(0.12f, 0.07f, 0.04f);

private:
	UFUNCTION()
	void HandleNewDay(int32 Day);
};
