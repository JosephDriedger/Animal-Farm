#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FarmProgressComponent.generated.h"

struct FItemData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFarmProgressChanged);

// How far the player has come (#50): tiles of land cleared and money earned from sales. Shop
// items can ask for some of each (FItemData::UnlockTilesCleared and UnlockMoneyEarned) before
// the shop will sell them, which is how building blueprints are gated.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UFarmProgressComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFarmProgressComponent();

	UPROPERTY(BlueprintAssignable, Category = "Progress")
	FOnFarmProgressChanged OnProgressChanged;

	UFUNCTION(BlueprintPure, Category = "Progress")
	int32 GetTilesCleared() const { return TilesCleared; }

	// Lifetime money from selling to the shop. Spending never lowers it.
	UFUNCTION(BlueprintPure, Category = "Progress")
	int32 GetMoneyEarned() const { return MoneyEarned; }

	UFUNCTION(BlueprintCallable, Category = "Progress")
	void AddTilesCleared(int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Progress")
	void AddMoneyEarned(int64 Amount);

	// Replaces both counts, for loading a save.
	UFUNCTION(BlueprintCallable, Category = "Progress")
	void SetProgress(int32 InTilesCleared, int32 InMoneyEarned);

	// True when the player has met everything Item asks for.
	bool IsUnlocked(const FItemData& Item) const;

	// What is still missing, e.g. "Clear 6 more tiles and earn $120 more". Empty when unlocked.
	FText DescribeMissing(const FItemData& Item) const;

	// The progress component on Actor, if it has one.
	static UFarmProgressComponent* Find(const AActor* Actor);

	// Adds to the progress on Actor; does nothing if it has none.
	static void ReportTilesCleared(const AActor* Actor, int32 Count = 1);
	static void ReportMoneyEarned(const AActor* Actor, int64 Amount);

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Progress")
	int32 TilesCleared = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Progress")
	int32 MoneyEarned = 0;
};
