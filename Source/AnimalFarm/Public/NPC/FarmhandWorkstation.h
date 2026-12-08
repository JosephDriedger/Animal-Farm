#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "FarmhandWorkstation.generated.h"

class AFarmhand;
class ATileGrid;
class UItemCatalog;
class UItemDataAsset;
class UStaticMeshComponent;
class UStorageComponent;

// The farmhand workstation (#20, stretch goal): a tool crate that brings farmhands to work.
// Place it next to a plot (an animal pen or farmland) and its farmhands harvest whatever is
// ready on every plot within AdjacentDistance: animal products and ripe crops. The harvest goes
// into the workstation's storage; the player presses E on it to take it out.
//
// Bought as a blueprint in the shop and placed in build mode like the other buildings.
UCLASS()
class ANIMALFARM_API AFarmhandWorkstation : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AFarmhandWorkstation();

	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStorageComponent> Storage;

	// How many farmhands work here.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workstation", meta = (ClampMin = "0", ClampMax = "8"))
	int32 FarmhandCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workstation")
	TSubclassOf<AFarmhand> FarmhandClass;

	// A plot counts as in reach when the gap between it and the workstation, measured flat, is
	// at most this. 1000 is ten tiles, so one workstation covers the pens and fields around it.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workstation", meta = (ClampMin = "0"))
	float AdjacentDistance = 1000.0f;

	// Spawns FarmhandCount farmhands beside the workstation. BeginPlay does this.
	UFUNCTION(BlueprintCallable, Category = "Workstation")
	void SpawnFarmhands();

	UFUNCTION(BlueprintPure, Category = "Workstation")
	TArray<AFarmhand*> GetFarmhands() const;

	// True when Plot is close enough to work.
	UFUNCTION(BlueprintPure, Category = "Workstation")
	bool IsNextTo(const AActor* Plot) const;

	// The nearest ready harvestable on a plot next to the workstation that no other farmhand
	// has claimed. Claims it for Worker. Null when there is nothing to do.
	AActor* ClaimWork(AFarmhand* Worker);

	// The nearest ripe crop next to the workstation that no other farmhand has claimed: on
	// farmland next to it, or a lone tilled tile within reach. Claims it for Worker. False when
	// there is none.
	bool ClaimCrop(AFarmhand* Worker, ATileGrid*& OutGrid, FIntPoint& OutCell);

	// Lets go of a claim (animal or crop) so another farmhand can take it.
	void ReleaseWork(AFarmhand* Worker);

	// Whether another farmhand already claimed Target.
	bool IsClaimed(const AActor* Target) const;

	// Whether a farmhand already claimed the crop at Cell.
	bool IsCropClaimed(FIntPoint Cell) const;

	// Whether the crop at Cell (or the farmland it grows in) is close enough to work.
	bool IsCropNextTo(ATileGrid* Grid, FIntPoint Cell) const;

	// The item a crop is harvested as, from ItemCatalog. Null if there is none.
	UItemDataAsset* FindCropItem(ATileGrid* Grid, FIntPoint Cell) const;

	// Where crop items come from. Defaults to DA_ItemCatalog.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workstation")
	TObjectPtr<UItemCatalog> ItemCatalog;

	// Where farmhands stand to drop off the harvest: just in front of the crate.
	FVector GetDropOffLocation() const;

protected:
	virtual void BeginPlay() override;
	virtual void Destroyed() override;

	// The crate the tools lean on. It also blocks the player and takes the interact trace.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Crate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Fork;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Shovel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Hoe;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<AFarmhand>> Farmhands;

	// Target -> the farmhand going for it.
	TMap<TWeakObjectPtr<AActor>, TWeakObjectPtr<AFarmhand>> Claims;

	// Crop cell -> the farmhand going for it.
	TMap<FIntPoint, TWeakObjectPtr<AFarmhand>> CropClaims;

	// The flat box the workstation takes up.
	FBox2D GetFootprint() const;

	void PruneClaims();
};
