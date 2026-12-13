#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "Mill.generated.h"

class UItemCatalog;
class UItemDataAsset;
class UStaticMeshComponent;
class UStorageComponent;

// One thing the mill makes: InputCount of the input item become OutputCount of the output.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FMillRecipe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill")
	FName InputID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill", meta = (ClampMin = "1"))
	int32 InputCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill")
	FName OutputID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill", meta = (ClampMin = "1"))
	int32 OutputCount = 1;
};

// The mill: the farm's first processing step. Put wheat in it (press E to open it) and at the
// start of each day it grinds what it can into flour, which sells for more than the wheat it
// took. The flour waits in the mill to be taken out, or the shipping cart can sell it.
// Its sails turn while it has something to grind.
//
// Bought as a blueprint in the shop and placed in build mode on a 2x2 foundation.
UCLASS()
class ANIMALFARM_API AMill : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AMill();

	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStorageComponent> Storage;

	// What it makes. Two wheat make one flour by default.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill")
	TArray<FMillRecipe> Recipes;

	// The most it makes in a day, over all recipes, so a mill only does a day's work.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill", meta = (ClampMin = "1"))
	int32 MaxOutputPerDay = 10;

	// Where the recipe items come from. Defaults to DA_ItemCatalog.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill")
	TObjectPtr<UItemCatalog> ItemCatalog;

	// Turns inputs into outputs, up to MaxOutputPerDay and as far as there's room. Returns how
	// many outputs it made. Runs at the start of every day.
	UFUNCTION(BlueprintCallable, Category = "Mill")
	int32 Grind();

	// Whether a recipe could run on what's in the mill now.
	UFUNCTION(BlueprintPure, Category = "Mill")
	bool HasWork() const;

	// Degrees a second the sails turn while there's work.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mill")
	float SailSpeed = 45.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// A crate, tall and narrow: the mill house. It blocks the player and takes the interact trace.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> House;

	// The stone it stands on.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Base;

	// The hub on the front that the four plank sails hang from. It turns.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SailHub;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Sails;

private:
	UFUNCTION()
	void HandleNewDay(int32 Day);

	UItemDataAsset* FindItem(FName ItemID) const;
};
