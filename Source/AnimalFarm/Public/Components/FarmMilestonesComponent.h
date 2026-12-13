#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FarmMilestonesComponent.generated.h"

class UCurrencyComponent;

// What the farm keeps count of for milestones.
UENUM(BlueprintType)
enum class EFarmStat : uint8
{
	CropsHarvested,
	AnimalProducts,
	GoodsMade,
	OrdersFilled,
	MoneyEarned,
	TilesCleared,
	BuildingsPlaced,
	DaysFarmed,
};

// One goal: reach Target in Stat. Each stat has a ladder of these, easiest first.
USTRUCT(BlueprintType)
struct FFarmMilestone
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	FName ID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	EFarmStat Stat = EFarmStat::CropsHarvested;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	int64 Target = 1;

	// Paid into the wallet when it's reached.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	int32 Reward = 0;
};

// A title the farm earns for milestones reached.
USTRUCT(BlueprintType)
struct FFarmRank
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	int32 MilestonesNeeded = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMilestoneReached, int32, MilestoneIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRankReached, int32, RankIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMilestonesChanged);

// Long-term goals: ladders of milestones for crops, animal goods, made goods, orders,
// money, land, buildings and days, each paying a reward, and ranks earned by how many are
// reached. Lives on the player beside the progress and orders components, and reads money
// earned, tiles cleared, orders filled and the day from them; the rest is reported to it.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UFarmMilestonesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFarmMilestonesComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	TArray<FFarmMilestone> Milestones;

	// Easiest first; the first is where every farm starts.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestones")
	TArray<FFarmRank> Ranks;

	UPROPERTY(BlueprintAssignable, Category = "Milestones")
	FOnMilestoneReached OnMilestoneReached;

	UPROPERTY(BlueprintAssignable, Category = "Milestones")
	FOnRankReached OnRankReached;

	// Any count or milestone changed.
	UPROPERTY(BlueprintAssignable, Category = "Milestones")
	FOnMilestonesChanged OnMilestonesChanged;

	// Adds to one of the counts this component keeps itself, then checks the milestones.
	UFUNCTION(BlueprintCallable, Category = "Milestones")
	void AddStat(EFarmStat Stat, int64 Amount = 1);

	// The count for Stat, wherever it's kept.
	UFUNCTION(BlueprintPure, Category = "Milestones")
	int64 GetStat(EFarmStat Stat) const;

	// Marks newly met milestones reached and pays them. Returns how many were reached.
	UFUNCTION(BlueprintCallable, Category = "Milestones")
	int32 CheckMilestones();

	UFUNCTION(BlueprintPure, Category = "Milestones")
	bool IsReached(int32 MilestoneIndex) const;

	UFUNCTION(BlueprintPure, Category = "Milestones")
	int32 GetReachedCount() const { return Reached.Num(); }

	UFUNCTION(BlueprintPure, Category = "Milestones")
	int32 GetRank() const;

	// Milestones still needed for the next rank; 0 at the top.
	UFUNCTION(BlueprintPure, Category = "Milestones")
	int32 GetMilestonesToNextRank() const;

	// The milestones for Stat in ladder order, as indices into Milestones.
	TArray<int32> GetLadder(EFarmStat Stat) const;

	// The first milestone for Stat not yet reached, or INDEX_NONE when all are.
	int32 GetNextMilestone(EFarmStat Stat) const;

	// e.g. "Harvest 50 crops".
	static FText DescribeGoal(EFarmStat Stat, int64 Target);
	// e.g. "Crops harvested".
	static FText StatName(EFarmStat Stat);
	static TArray<EFarmStat> AllStats();

	// Saving: the counts this component keeps, and the IDs of reached milestones.
	void GetSaveState(TMap<EFarmStat, int64>& OutCounts, TArray<FName>& OutReached) const;
	// While a save loads, other counts change before this one is restored: quiet stops them
	// paying or announcing milestones the loaded farm had already reached.
	void SetQuiet(bool bInQuiet);
	// Loading: reached milestones are not paid again, and no banners show.
	void RestoreState(const TMap<EFarmStat, int64>& InCounts, const TArray<FName>& InReached);

	static UFarmMilestonesComponent* Find(const AActor* Actor);
	// Adds to the milestones on the world's player, from anything in the world (a harvested
	// crop, a building's night of work). Does nothing when there's no player.
	static void Report(const UObject* WorldContext, EFarmStat Stat, int64 Amount = 1);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	// Counts kept here: crops, animal goods, made goods, buildings.
	UPROPERTY(VisibleInstanceOnly, Category = "Milestones")
	TMap<EFarmStat, int64> Counts;

	UPROPERTY(VisibleInstanceOnly, Category = "Milestones")
	TSet<FName> Reached;

	// Rewards that didn't fit in the wallet, paid when they do.
	int64 OwedRewards = 0;

	// While restoring a save: reaching milestones pays and announces nothing.
	bool bQuiet = false;

	UFUNCTION()
	void HandleSourceChanged();

	UFUNCTION()
	void HandleNewDay(int32 Day);

	void AddDefaults();
	UCurrencyComponent* GetWallet() const;
};
