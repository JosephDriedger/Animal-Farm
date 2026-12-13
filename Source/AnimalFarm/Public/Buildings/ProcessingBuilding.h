#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "ProcessingBuilding.generated.h"

class UItemCatalog;
class UItemDataAsset;
class UStorageComponent;

// One thing a processing building makes: InputCount of the input item become OutputCount of the output.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FProcessingRecipe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Processing")
	FName InputID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Processing", meta = (ClampMin = "1"))
	int32 InputCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Processing")
	FName OutputID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Processing", meta = (ClampMin = "1"))
	int32 OutputCount = 1;
};

// A building that turns one item into a better one overnight, like the mill (wheat to flour)
// and the cheese press (milk to cheese). Put the input in it (press E to open it) and at the
// start of each day it makes what it can. The output waits inside to be taken out, or the
// shipping cart can sell it.
UCLASS(Abstract)
class ANIMALFARM_API AProcessingBuilding : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AProcessingBuilding();

	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStorageComponent> Storage;

	// What it makes. Each building sets its own.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Processing")
	TArray<FProcessingRecipe> Recipes;

	// The most it makes in a day, over all recipes, so a building only does a day's work.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Processing", meta = (ClampMin = "1"))
	int32 MaxOutputPerDay = 10;

	// Where the recipe items come from. Defaults to DA_ItemCatalog.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Processing")
	TObjectPtr<UItemCatalog> ItemCatalog;

	// Turns inputs into outputs, up to MaxOutputPerDay and as far as there's room. Returns how
	// many outputs it made. Runs at the start of every day.
	UFUNCTION(BlueprintCallable, Category = "Processing")
	int32 Process();

	// Whether a recipe could run on what's in the building now.
	UFUNCTION(BlueprintPure, Category = "Processing")
	bool HasWork() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	UItemDataAsset* FindItem(FName ItemID) const;

private:
	UFUNCTION()
	void HandleNewDay(int32 Day);
};
