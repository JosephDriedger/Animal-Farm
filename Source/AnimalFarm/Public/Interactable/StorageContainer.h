#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "StorageContainer.generated.h"

class UStorageComponent;
class UStaticMeshComponent;

// Placeable storage. Interacting opens the storage panel beside the player's inventory.
// Building Blueprints (warehouse, barn) can subclass this or add a UStorageComponent and
// call APlayerCharacter::OpenStorage from their own interaction.
UCLASS()
class ANIMALFARM_API AStorageContainer : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AStorageContainer();
	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStorageComponent> Storage;
};
