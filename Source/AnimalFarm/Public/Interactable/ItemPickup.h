#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "ItemPickup.generated.h"

class UItemDataAsset;
class USphereComponent;
class UStaticMeshComponent;

// World pickup granting items and/or money. Collected by interacting with it or, when
// bCollectOnOverlap is set, by walking into it. Anything that doesn't fit stays in the world.
UCLASS()
class ANIMALFARM_API AItemPickup : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AItemPickup();
	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	// Grants what the collector can accept. Returns true if anything was collected.
	UFUNCTION(BlueprintCallable, Category = "Item")
	bool Collect(AActor* Collector);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ExposeOnSpawn = "true"))
	TObjectPtr<UItemDataAsset> Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0", ExposeOnSpawn = "true"))
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0", ExposeOnSpawn = "true"))
	int32 MoneyValue = 0;

	// Placed pickups collect on contact. Items the player drops turn this off so they
	// aren't picked straight back up.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ExposeOnSpawn = "true"))
	bool bCollectOnOverlap = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollectionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

protected:
	virtual void BeginPlay() override;

	// Shows the item's own model when it has one.
	void ApplyItemMesh();

	// Longest side of the model on the ground, in centimetres.
	static constexpr float PickupSize = 45.0f;

private:
	UFUNCTION()
	void OnCollectionOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
