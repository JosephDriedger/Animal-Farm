#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "ShopStall.generated.h"

class AShopkeeper;
class UShopComponent;
class UStaticMeshComponent;

// Shop counter: interacting opens the shop screen, through the shopkeeper behind it if one
// is set (AShopkeeper, #18).
UCLASS()
class ANIMALFARM_API AShopStall : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AShopStall();
	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	// A market stand built from the Stylized Farm Objects pack: stacked crates for the counter,
	// a plank top, four posts and a plank roof, with harvested crops on show. The actor's
	// origin is the middle of the counter, BaseHeight above the ground.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UShopComponent> Shop;

	// The shopkeeper behind this counter. Set: using the counter talks to them, so they greet
	// the player and their shop opens (#18). Unset: the counter opens its own shop.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Shop")
	TObjectPtr<AShopkeeper> Shopkeeper;

	// How far the stall's origin sits above the ground, so it stands where the old 1 m cube did.
	static constexpr float BaseHeight = 50.0f;
};
