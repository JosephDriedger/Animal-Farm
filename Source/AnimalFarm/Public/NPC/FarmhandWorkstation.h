#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "FarmhandWorkstation.generated.h"

class AFarmhand;
class UStaticMeshComponent;
class UStorageComponent;

// The farmhand workstation (#20, stretch goal): a tool crate that brings farmhands to work.
// Place it next to a plot (an animal pen now, farmland once crops exist) and its farmhands
// harvest whatever is ready on every plot within AdjacentDistance. The harvest goes into the
// workstation's storage; the player presses E on it to take it out.
//
// Bought as a blueprint in the shop and placed in build mode like the other buildings. Until
// the placement system (#29) spawns buildings, drop BP_FarmhandWorkstation into a level.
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

	// A plot counts as next to the workstation when the gap between them, measured flat, is at
	// most this. 200 is two tiles.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Workstation", meta = (ClampMin = "0"))
	float AdjacentDistance = 200.0f;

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

	// Lets go of a claim so another farmhand can take it.
	void ReleaseWork(AFarmhand* Worker);

	// Whether another farmhand already claimed Target.
	bool IsClaimed(const AActor* Target) const;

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

	void PruneClaims();
};
