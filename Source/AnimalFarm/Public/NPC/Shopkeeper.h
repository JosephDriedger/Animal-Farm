#pragma once

#include "CoreMinimal.h"
#include "Character/BaseCharacter.h"
#include "Engine/TimerHandle.h"
#include "Interactable/Interactable.h"
#include "Shopkeeper.generated.h"

class APlayerCharacter;
class UAnimSequenceBase;
class UShopComponent;
class UStaticMeshComponent;

// How the farm is doing, as far as the shopkeeper's small talk goes (#19).
UENUM(BlueprintType)
enum class EShopkeeperMood : uint8
{
	// Almost no money left.
	Broke,
	// No animals yet.
	NewFarm,
	// An adult has its product waiting to be collected.
	ProductsReady,
	// Some animals have not eaten today.
	HungryAnimals,
	// Plenty of money and grown animals.
	Thriving,
	// Everything else: the farm is getting along.
	Growing
};

// What the shopkeeper knows about the farm when the shop opens. The crop system (#35) can add
// its own counts here and a mood for them.
USTRUCT(BlueprintType)
struct ANIMALFARM_API FFarmSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Shopkeeper")
	int32 Money = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Shopkeeper")
	int32 Animals = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Shopkeeper")
	int32 AdultAnimals = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Shopkeeper")
	int32 HungryAnimals = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Shopkeeper")
	int32 ProductsReady = 0;
};

USTRUCT(BlueprintType)
struct ANIMALFARM_API FShopkeeperLines
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shopkeeper")
	TArray<FText> Lines;
};

// The shopkeeper NPC (#18). Talking to them (E) opens the shop screen with a short line about
// how the farm is doing (#19). The lines are flavour only: the shop works the same whatever
// they say.
UCLASS()
class ANIMALFARM_API AShopkeeper : public ABaseCharacter, public IInteractable
{
	GENERATED_BODY()

public:
	AShopkeeper();

	virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UShopComponent> Shop;

	// Shown as the shop screen's heading.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shopkeeper")
	FText ShopkeeperName;

	// What they might say in each mood. One line is picked at random, never the same one twice
	// in a row. A mood with no lines falls back to Growing.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shopkeeper")
	TMap<EShopkeeperMood, FShopkeeperLines> Lines;

	// Below this much money the farm counts as broke.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shopkeeper", meta = (ClampMin = "0"))
	int32 BrokeBelow = 20;

	// At this much money, with a grown animal, the farm counts as thriving.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shopkeeper", meta = (ClampMin = "0"))
	int32 ThrivingAt = 1000;

	// Reads the farm as Player sees it: their money and every animal in the world.
	UFUNCTION(BlueprintPure, Category = "Shopkeeper")
	FFarmSnapshot TakeSnapshot(const APlayerCharacter* Player) const;

	UFUNCTION(BlueprintPure, Category = "Shopkeeper")
	EShopkeeperMood MoodFor(const FFarmSnapshot& Farm) const;

	// Picks a line for Farm and remembers it so the next pick differs.
	UFUNCTION(BlueprintCallable, Category = "Shopkeeper")
	FText PickLine(const FFarmSnapshot& Farm);

	// Turns to face Player, says a line and opens the shop for them.
	UFUNCTION(BlueprintCallable, Category = "Shopkeeper")
	void Greet(APlayerCharacter* Player);

	// Seed for line picks; 0 picks one at random. Fixed seeds make tests repeatable.
	UPROPERTY(EditAnywhere, Category = "Shopkeeper")
	int32 LineSeed = 0;

	// Looped while waiting behind the counter (#22).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shopkeeper|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	// Played once when the player talks to them (a wave), then back to IdleAnimation.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shopkeeper|Animation")
	TObjectPtr<UAnimSequenceBase> GreetAnimation;

	UFUNCTION(BlueprintCallable, Category = "Shopkeeper|Animation")
	void PlayGreeting();

protected:
	// Plain shapes so the shopkeeper shows up before they have a mesh (#22). Hidden once the
	// skeletal mesh is set.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderHead;

	// Worn on the Farmer's hat bone.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Hat;

	virtual void BeginPlay() override;

private:
	FText LastLine;
	FTimerHandle GreetTimer;
	FRandomStream LineStream;
	bool bStreamSeeded = false;
};
