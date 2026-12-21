#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/FarmToolTarget.h"
#include "AnimalPen.generated.h"

class AFarmAnimal;
class UItemDataAsset;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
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
	virtual void BeginPlay() override;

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

	// The animal Blueprint a grown animal item (Grown Sheep) is, out of the classes in
	// AnimalsByCrate and DefaultAnimalClass: the one whose grown item has the same ID. Null if
	// none matches or Item is not a grown animal.
	TSubclassOf<AFarmAnimal> AnimalClassForGrownItem(const UItemDataAsset* Item) const;

	// Whether Item is a grown animal this pen knows and there is room for it.
	UFUNCTION(BlueprintPure, Category = "Pen")
	bool CanTakeGrownAnimal(const UItemDataAsset* Item) const;

	// Puts a grown animal item back into the pen as an adult, hungry for the day. Null if
	// CanTakeGrownAnimal is false or the spawn failed. The caller uses up the item.
	UFUNCTION(BlueprintCallable, Category = "Pen")
	AFarmAnimal* PlaceGrownAnimal(UItemDataAsset* Item);

	// Adds an existing animal (a loaded save) to the pen.
	UFUNCTION(BlueprintCallable, Category = "Pen")
	bool AddAnimal(AFarmAnimal* Animal);

	void RemoveAnimal(AFarmAnimal* Animal);

	// The pen whose floor contains Location, or null.
	static AAnimalPen* FindPenAt(UWorld* World, const FVector& Location);

	// IFarmToolTarget: a crate places a baby animal and a grown animal item an adult. Feeding
	// the pen feeds the first hungry animal that eats the food.
	virtual bool ApplyFarmTool_Implementation(EFarmToolAction Action, APlayerCharacter* User, UItemDataAsset* Item) override;

protected:
	// Fence segments tiled along the four sides, with a post at each corner (#22 art pass:
	// "Stylized farm objects" by LOLIPOP, CC-BY), with a gap for the gate. The meshes have no
	// collision: FenceWalls do the blocking.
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

	// Width of the gap the gate leaves in the middle of its side.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen", meta = (ClampMin = "80"))
	float GateWidth = 140.0f;

	// Which side the gate is on, as a turn from the -X side: 0 is -X, 180 is +X, 90 is -Y and
	// -90 is +Y. FaceGateTowardFarm turns it to open onto the farm.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen")
	float GateYaw = 0.0f;

	// Puts the gate on the side facing the middle of the farm's tile grid, so it opens onto the
	// farm. Pens do this when play begins and when they are moved.
	UFUNCTION(BlueprintCallable, Category = "Pen")
	void FaceGateTowardFarm();

	// Puts the gate on the side facing Point.
	UFUNCTION(BlueprintCallable, Category = "Pen")
	void FaceGateToward(const FVector& Point);

	// How tall the invisible fence walls are.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pen", meta = (ClampMin = "20"))
	float FenceWallHeight = 120.0f;

	// The middle of the gate gap, on the ground, in world space.
	UFUNCTION(BlueprintPure, Category = "Pen")
	FVector GetGateLocation() const;

	// Where to head next on the way from From to Goal when the fence is between them: the
	// spot just outside or just inside the gate, or Goal itself once nothing is in the way.
	FVector GetRouteWaypoint(const FVector& From, const FVector& Goal) const;

	// Whether a fence wall stands at Location (world space, at wall height).
	bool IsFenceAt(const FVector& Location) const;

	// Fence panels around the pen right now, for tests.
	int32 GetFencePanelCount() const;

protected:
	// The open gate, swung out of the gap. Decoration only.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> GateLeaf;

	// Invisible walls along the fence that stop the player, animals and farmhands, and cut the
	// navmesh so farmhands path in through the gate. Two of them flank the gate.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UBoxComponent>> FenceWalls;

private:
	TArray<TWeakObjectPtr<AFarmAnimal>> Animals;

	void LayoutFences();
	void LayoutWalls();
	void PruneAnimals();
	// Spawns an animal of Class somewhere in the pen and adds it. Null if the spawn failed.
	AFarmAnimal* SpawnAnimal(TSubclassOf<AFarmAnimal> Class);
};
