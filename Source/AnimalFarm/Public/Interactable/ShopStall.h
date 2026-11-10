#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "ShopStall.generated.h"

class UShopComponent;
class UStaticMeshComponent;

// Placeholder shop counter: interacting opens the shop screen. The shopkeeper NPC (#18)
// can replace this by adding a UShopComponent and calling APlayerCharacter::OpenShop.
UCLASS()
class ANIMALFARM_API AShopStall : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AShopStall();
	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UShopComponent> Shop;
};
