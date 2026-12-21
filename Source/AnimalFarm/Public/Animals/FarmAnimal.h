#pragma once

#include "CoreMinimal.h"
#include "Character/BaseCharacter.h"
#include "Interactable/FarmHarvestable.h"
#include "Interactable/FarmToolTarget.h"
#include "FarmAnimal.generated.h"

class AAnimalPen;
class UInventoryComponent;
class UItemCatalog;
class UItemDataAsset;
class UNeedIndicatorComponent;
class UProceduralMotionComponent;
class UAnimSequenceBase;
class UDataTable;
struct FAnimalGrowthRow;
class UStaticMeshComponent;
class USkeletalMesh;

UENUM(BlueprintType)
enum class EAnimalStage : uint8
{
	Baby,
	Adult
};

class AFarmAnimal;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAnimalFed, AFarmAnimal*, Animal, UItemDataAsset*, Food);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAnimalStageChanged, AFarmAnimal*, Animal, EAnimalStage, NewStage);

// A farm animal (#14). It arrives from a crate as a baby (#15), eats once a day (#16), grows
// into an adult after the fed days its row of DT_AnimalGrowth asks for (#36), and wanders
// inside its pen (#17).
//
// Make one Blueprint per kind of animal (BP_Sheep) and set its food, product and meshes there.
// The day/night and growth systems (#36, #37) drive it through AdvanceDay and the delegates.
UCLASS()
class ANIMALFARM_API AFarmAnimal : public ABaseCharacter, public IFarmToolTarget, public IFarmHarvestable
{
	GENERATED_BODY()

public:
	AFarmAnimal();

	virtual void Tick(float DeltaTime) override;

	// --- Growth and needs (#14, #16). ---

	UFUNCTION(BlueprintPure, Category = "Animal")
	EAnimalStage GetStage() const { return Stage; }

	// Jumps straight to a stage, for loading a save or a test. Fires OnStageChanged if it changed.
	UFUNCTION(BlueprintCallable, Category = "Animal")
	void SetStage(EAnimalStage NewStage);

	UFUNCTION(BlueprintPure, Category = "Animal")
	bool IsFedToday() const { return bFedToday; }

	// Fed days counted towards growing up.
	UFUNCTION(BlueprintPure, Category = "Animal")
	int32 GetDaysFed() const { return DaysFed; }

	// Whether Food is something this animal eats. With AcceptedFood empty, any crop will do.
	UFUNCTION(BlueprintPure, Category = "Animal")
	bool CanEat(const UItemDataAsset* Food) const;

	// Feeds the animal. False if it has already eaten today or does not eat Food. The caller
	// uses up the food; this only records the meal.
	UFUNCTION(BlueprintCallable, Category = "Animal")
	bool Feed(UItemDataAsset* Food);

	// The start of a new day: a fed day counts towards growing up, and a fed adult has its
	// product ready. Then the animal is hungry again.
	UFUNCTION(BlueprintCallable, Category = "Animal")
	void AdvanceDay();

	UFUNCTION(BlueprintPure, Category = "Animal")
	bool HasProductReady() const { return bProductReady && ProductItem != nullptr; }

	// Puts the ready product into Inventory. False if there is none or it does not fit.
	UFUNCTION(BlueprintCallable, Category = "Animal")
	bool CollectProduct(UInventoryComponent* Inventory);

	// --- Taking a grown animal out of its pen, to sell or move. ---

	// The item a grown animal becomes when taken (Grown Sheep). GrownItem if set, otherwise
	// the catalog's grown-animal item named like the growth row ("Sheep"). Null: it can't be taken.
	UFUNCTION(BlueprintPure, Category = "Animal")
	UItemDataAsset* GetGrownItem() const;

	// The ID of that item, or None. Pens read it off each animal Blueprint's defaults to know
	// which Blueprint a grown animal item becomes.
	FName GetGrownItemID() const;

	// Whether TakeInto can succeed: an adult with a grown item and no product waiting, so
	// taking it never throws away its wool or milk. Room in the inventory is checked by TakeInto.
	UFUNCTION(BlueprintPure, Category = "Animal")
	bool CanBeTaken() const;

	// Puts the animal into Inventory as its grown item, takes it out of its pen and removes it
	// from the world. False, changing nothing, if CanBeTaken is false or the item does not fit.
	UFUNCTION(BlueprintCallable, Category = "Animal")
	bool TakeInto(UInventoryComponent* Inventory);

	// Puts back the state a save recorded. Only an adult can have its product ready.
	void RestoreState(EAnimalStage InStage, int32 InDaysFed, bool bInFedToday, bool bInProductReady, int32 InMealsTowardProduct = 0);

	// --- Growth table (#36). ---

	// Where the growth rules come from. Defaults to DT_AnimalGrowth.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Growth")
	TObjectPtr<UDataTable> GrowthTable;

	// The row to use. None: the Blueprint's name without BP_ (BP_Sheep reads "Sheep").
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Growth")
	FName GrowthRow;

	UFUNCTION(BlueprintPure, Category = "Animal|Growth")
	FName GetGrowthRowName() const;

	// The table row, or null when there is none (then DaysToGrow and BabyScale apply).
	const FAnimalGrowthRow* FindGrowth() const;

	UFUNCTION(BlueprintPure, Category = "Animal|Growth")
	int32 GetMealsToGrow() const;

	UFUNCTION(BlueprintPure, Category = "Animal|Growth")
	float GetBabyScaleForGrowth() const;

	UFUNCTION(BlueprintPure, Category = "Animal|Growth")
	int32 GetMealsPerProduct() const;

	// How grown up it is, 0 (newborn) to 1 (adult).
	UFUNCTION(BlueprintPure, Category = "Animal|Growth")
	float GetGrowthProgress() const;

	// Meals an adult has eaten towards its next product.
	UFUNCTION(BlueprintPure, Category = "Animal|Growth")
	int32 GetMealsTowardProduct() const { return MealsTowardProduct; }

	// Fired after a successful Feed. The growth system listens here (#16).
	UPROPERTY(BlueprintAssignable, Category = "Animal")
	FOnAnimalFed OnFed;

	UPROPERTY(BlueprintAssignable, Category = "Animal")
	FOnAnimalStageChanged OnStageChanged;

	// Fed days a baby needs before it becomes an adult, when the growth table has no row for it.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal", meta = (ClampMin = "1"))
	int32 DaysToGrow = 3;

	// What it eats. Empty: any crop.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal")
	TArray<TObjectPtr<UItemDataAsset>> AcceptedFood;

	// What an adult gives each fed day (wool for a sheep). None: nothing to collect.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal")
	TObjectPtr<UItemDataAsset> ProductItem;

	// What the adult becomes when the player takes it (Grown Sheep), to sell or put in
	// another pen. None: looked up in Catalog by the growth row name (see GetGrownItem).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal")
	TObjectPtr<UItemDataAsset> GrownItem;

	// Where the grown item is looked up when GrownItem is unset. Defaults to DA_ItemCatalog.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal")
	TObjectPtr<UItemCatalog> Catalog;

	// --- Baby and adult looks (#14). ---

	// Size of a baby next to an adult, when the growth table has no row for it.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Look", meta = (ClampMin = "0.1", ClampMax = "1"))
	float BabyScale = 0.6f;

	// Optional meshes per stage. Unset keeps whatever mesh the Blueprint has, scaled.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Look")
	TObjectPtr<USkeletalMesh> BabyMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Look")
	TObjectPtr<USkeletalMesh> AdultMesh;

	// Looped on the mesh while standing still and while walking (#22). With neither set, the
	// mesh (or placeholder) gets the procedural motion instead.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Look")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Look")
	TObjectPtr<UAnimSequenceBase> MoveAnimation;

	// The animation playing now: IdleAnimation, MoveAnimation, or null.
	UFUNCTION(BlueprintPure, Category = "Animal|Look")
	UAnimSequenceBase* GetCurrentAnimation() const { return CurrentAnimation; }

	// Picks the idle or move animation for Speed (cm/s). Tick calls this; exposed for tests.
	void UpdateAnimation(float Speed);

	// --- Pen and wandering (#15, #17). ---

	UFUNCTION(BlueprintPure, Category = "Animal")
	AAnimalPen* GetPen() const { return Pen.Get(); }

	// Sets the pen the animal wanders in and pulls it inside the fence. Call AAnimalPen::AddAnimal
	// rather than this, so the pen counts it too.
	void AssignPen(AAnimalPen* InPen);

	// Seconds the animal stands still between walks, picked at random in this range.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Wander", meta = (ClampMin = "0"))
	FVector2D IdleTime = FVector2D(2.0f, 6.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animal|Wander", meta = (ClampMin = "10"))
	float WalkSpeed = 120.0f;

	// Seed for the wander picks; 0 picks one at random. Fixed seeds make tests repeatable.
	UPROPERTY(EditAnywhere, Category = "Animal|Wander")
	int32 WanderSeed = 0;

	// Steps the wander logic by DeltaTime, without the rest of Tick. Exposed for tests.
	void TickWander(float DeltaTime);

	bool HasWanderGoal() const { return bHasGoal; }
	FVector GetWanderGoal() const { return WanderGoal; }

	// Every animal in World moves on a day. The day/night cycle (#37) calls this at midnight
	// and on Farm.NextDay.
	static void AdvanceDayForAll(UWorld* World);

	// IFarmToolTarget: Feed eats the food, Harvest collects the product, and a crate or grown
	// animal used on an animal goes to its pen.
	virtual bool ApplyFarmTool_Implementation(EFarmToolAction Action, APlayerCharacter* User, UItemDataAsset* Item) override;

	// IFarmHarvestable (#20): farmhands collect the product, the same as the player's Harvest.
	virtual bool IsReadyToHarvest_Implementation() const override { return HasProductReady(); }
	virtual bool HarvestInto_Implementation(UInventoryComponent* Inventory) override { return CollectProduct(Inventory); }
	virtual AActor* GetHarvestPlot_Implementation() const override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNeedIndicatorComponent> NeedIndicator;

	// Idle breathing and a hop while walking, on whichever body is showing (#22).
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMotionComponent> Motion;

	// A plain shape so the animal shows up before it has a mesh. Hidden once it has one.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

private:
	UPROPERTY(EditAnywhere, Category = "Animal")
	EAnimalStage Stage = EAnimalStage::Baby;

	UPROPERTY(VisibleInstanceOnly, Category = "Animal")
	int32 DaysFed = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Animal")
	bool bFedToday = false;

	UPROPERTY(VisibleInstanceOnly, Category = "Animal")
	int32 MealsTowardProduct = 0;

	// Editable so a level can start an adult with its product ready to collect.
	UPROPERTY(EditAnywhere, Category = "Animal")
	bool bProductReady = false;

	TWeakObjectPtr<AAnimalPen> Pen;

	FRandomStream WanderStream;
	bool bStreamSeeded = false;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> CurrentAnimation;
	bool bHasGoal = false;
	FVector WanderGoal = FVector::ZeroVector;
	float IdleLeft = 0.0f;

	void ApplyStageLook();
	void RefreshNeeds();
	FRandomStream& Stream();
};

// The geometry behind wandering (#17), kept free of actors so tests can check it directly.
namespace FarmAnimals
{
	// A random point in Area, at least Margin in from every edge.
	ANIMALFARM_API FVector2D RandomPointInPen(const FBox2D& Area, float Margin, FRandomStream& Stream);

	// Location pulled back inside Area shrunk by Margin, keeping its Z.
	ANIMALFARM_API FVector ClampToPen(const FVector& Location, const FBox2D& Area, float Margin);
}
