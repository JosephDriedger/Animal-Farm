// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Interactable.h"
#include "GameFramework/Actor.h"
#include "ItemPickup.generated.h"

class UItemDataAsset;
class USphereComponent;

UCLASS()
class ANIMALFARM_API AItemPickup : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AItemPickup();

	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnCollectionSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	                                     UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                                     const FHitResult& SweepResult);

	// Attempts to give this pickup's contents to Collector. Destroys the pickup once everything has been collected.
	bool Collect(AActor* Collector);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PickupMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollectionSphere;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<UItemDataAsset> Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	int32 Quantity = 1;

	// If greater than zero, this pickup also (or instead) grants money on collection.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	int32 MoneyValue = 0;
};
