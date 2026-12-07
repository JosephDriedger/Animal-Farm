#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/FarmToolTarget.h"
#include "AnimalPen.generated.h"

class AFarmAnimal;
class UItemDataAsset;
class UInstancedStaticMeshComponent;
class UStaticMesh;

// A fenced area animals live in (#15, #17). Using an animal crate in it puts a baby animal
// inside; the animals wander without leaving it.
//
// The pen is axis-aligned and sits with its origin on the ground in the middle. The
// placement system (#28) spawns one and calls SetHalfSize to match the plot it was given.
UCLASS()
class ANIMALFARM_API AAnimalPen : public AActor, public IFarmToolTarget
{
	GENERATED_BODY()

public:
	AAnimalPen();

	virtual void OnConstruction(const FTransform& Transform) override;

	// Half the pen's width (X) and depth (Y), in world units.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen", meta = (ClampMin = "50"))
	FVector2D HalfSize = FVector2D(300.0f, 300.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen", meta = (ClampMin = "1"))
	int32 Capacity = 4;

	// Which animal each crate holds, by the crate's item ID (SheepCrate -> BP_Sheep).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen")
	TMap<FName, TSubclassOf<AFarmAnimal>> AnimalsByCrate;

	// For a crate missing from AnimalsByCrate.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen")
	TSubclassOf<AFarmAnimal> DefaultAnimalClass;

	// How far animals keep from the fence.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen", meta = (ClampMin = "0"))
	float FenceMargin = 50.0f;

	UFUNCTION(BlueprintCallable, Category = "Pen")
	void SetHalfSize(FVector2D InHalfSize);

	// The pen's floor in world XY.
	UFUNCTION(BlueprintPure, Category = "Pen")
	FBox2D GetArea() const;

	UFUNCTION(BlueprintPure, Category = "Pen")
	bool ContainsPoint(const FVector& Location) const;

	UFUNCTION(BlueprintPure, Category = "Pen")
	TArray<AFarmAnimal*> GetAnimals() const;

	UFUNCTION(BlueprintPure, Category = "Pen")
	bool IsFull() const;

	// Whether Crate is an animal crate and there is room for its animal.
	UFUNCTION(BlueprintPure, Category = "Pen")
	bool CanTakeCrate(const UItemDataAsset* Crate) const;

	// Spawns the crate's animal as a baby somewhere in the pen. Null if CanTakeCrate is false
	// or the spawn failed. The caller uses up the crate.
	UFUNCTION(BlueprintCallable, Category = "Pen")
	AFarmAnimal* PlaceAnimalFromCrate(UItemDataAsset* Crate);

	// Adds an existing animal (a loaded save) to the pen.
	UFUNCTION(BlueprintCallable, Category = "Pen")
	bool AddAnimal(AFarmAnimal* Animal);

	void RemoveAnimal(AFarmAnimal* Animal);

	// The pen whose floor contains Location, or null.
	static AAnimalPen* FindPenAt(UWorld* World, const FVector& Location);

	// IFarmToolTarget: a crate places an animal. Feeding the pen feeds the first hungry animal
	// that eats the food.
	virtual bool ApplyFarmTool_Implementation(EFarmToolAction Action, APlayerCharacter* User, UItemDataAsset* Item) override;

protected:
	// Fence segments tiled along the four sides, with a post at each corner (#22 art pass:
	// "Stylized farm objects" by LOLIPOP, CC-BY). They have no collision: the pen keeps its
	// animals in by itself, and the player can step over.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> FenceSegments;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> FencePosts;

public:
	// One fence panel. Panels are stretched slightly so each side is a whole number of them.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen|Look")
	TObjectPtr<UStaticMesh> FenceMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen|Look")
	TObjectPtr<UStaticMesh> PostMesh;

	// Height of the fence relative to the mesh as modelled (1.4 m), so the top-down camera sees in.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen|Look", meta = (ClampMin = "0.1"))
	float FenceHeightScale = 0.6f;

	// Panels per side right now, for tests.
	int32 GetFencePanelCount() const;

protected:

private:
	TArray<TWeakObjectPtr<AFarmAnimal>> Animals;

	void LayoutFences();
	void PruneAnimals();
};
