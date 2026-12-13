#include "Components/FarmMilestonesComponent.h"

#include "Components/CurrencyComponent.h"
#include "Components/FarmOrdersComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "Milestones"

UFarmMilestonesComponent::UFarmMilestonesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	AddDefaults();
}

void UFarmMilestonesComponent::AddDefaults()
{
	auto Add = [this](const TCHAR* ID, const FText& Title, EFarmStat Stat, int64 Target, int32 Reward)
	{
		FFarmMilestone& Milestone = Milestones.AddDefaulted_GetRef();
		Milestone.ID = ID;
		Milestone.Title = Title;
		Milestone.Stat = Stat;
		Milestone.Target = Target;
		Milestone.Reward = Reward;
	};
	using enum EFarmStat;
	Add(TEXT("Crops1"), LOCTEXT("Crops1", "Green Thumb"), CropsHarvested, 10, 50);
	Add(TEXT("Crops2"), LOCTEXT("Crops2", "Field Hand"), CropsHarvested, 50, 150);
	Add(TEXT("Crops3"), LOCTEXT("Crops3", "Bumper Crop"), CropsHarvested, 250, 500);
	Add(TEXT("Crops4"), LOCTEXT("Crops4", "Breadbasket"), CropsHarvested, 1000, 1500);
	Add(TEXT("Animals1"), LOCTEXT("Animals1", "Animal Friend"), AnimalProducts, 5, 50);
	Add(TEXT("Animals2"), LOCTEXT("Animals2", "Good Shepherd"), AnimalProducts, 25, 150);
	Add(TEXT("Animals3"), LOCTEXT("Animals3", "Full Pail"), AnimalProducts, 100, 500);
	Add(TEXT("Animals4"), LOCTEXT("Animals4", "Herd Keeper"), AnimalProducts, 400, 1500);
	Add(TEXT("Goods1"), LOCTEXT("Goods1", "Tinkerer"), GoodsMade, 5, 75);
	Add(TEXT("Goods2"), LOCTEXT("Goods2", "Artisan"), GoodsMade, 30, 250);
	Add(TEXT("Goods3"), LOCTEXT("Goods3", "Busy Workshop"), GoodsMade, 120, 750);
	Add(TEXT("Goods4"), LOCTEXT("Goods4", "Cottage Industry"), GoodsMade, 500, 2000);
	Add(TEXT("Orders1"), LOCTEXT("Orders1", "Good Neighbour"), OrdersFilled, 1, 50);
	Add(TEXT("Orders2"), LOCTEXT("Orders2", "Reliable Supplier"), OrdersFilled, 10, 200);
	Add(TEXT("Orders3"), LOCTEXT("Orders3", "Town Favourite"), OrdersFilled, 30, 600);
	Add(TEXT("Orders4"), LOCTEXT("Orders4", "Pillar of the Village"), OrdersFilled, 100, 2000);
	Add(TEXT("Money1"), LOCTEXT("Money1", "Pocket Money"), MoneyEarned, 500, 50);
	Add(TEXT("Money2"), LOCTEXT("Money2", "Making a Living"), MoneyEarned, 5000, 250);
	Add(TEXT("Money3"), LOCTEXT("Money3", "Prosperous"), MoneyEarned, 25000, 1000);
	Add(TEXT("Money4"), LOCTEXT("Money4", "Farm Tycoon"), MoneyEarned, 100000, 3000);
	Add(TEXT("Land1"), LOCTEXT("Land1", "Breaking Ground"), TilesCleared, 25, 50);
	Add(TEXT("Land2"), LOCTEXT("Land2", "Homestead"), TilesCleared, 100, 200);
	Add(TEXT("Land3"), LOCTEXT("Land3", "Wide Acres"), TilesCleared, 300, 600);
	Add(TEXT("Build1"), LOCTEXT("Build1", "Builder"), BuildingsPlaced, 1, 50);
	Add(TEXT("Build2"), LOCTEXT("Build2", "Carpenter"), BuildingsPlaced, 5, 200);
	Add(TEXT("Build3"), LOCTEXT("Build3", "Farmstead"), BuildingsPlaced, 15, 750);
	Add(TEXT("Days1"), LOCTEXT("Days1", "First Week"), DaysFarmed, 7, 100);
	Add(TEXT("Days2"), LOCTEXT("Days2", "Seasoned"), DaysFarmed, 28, 400);
	Add(TEXT("Days3"), LOCTEXT("Days3", "Old Hand"), DaysFarmed, 100, 1500);

	auto AddRank = [this](const FText& Title, int32 Needed)
	{
		FFarmRank& Rank = Ranks.AddDefaulted_GetRef();
		Rank.Title = Title;
		Rank.MilestonesNeeded = Needed;
	};
	AddRank(LOCTEXT("Rank0", "Greenhorn"), 0);
	AddRank(LOCTEXT("Rank1", "Hobby Farmer"), 3);
	AddRank(LOCTEXT("Rank2", "Smallholder"), 7);
	AddRank(LOCTEXT("Rank3", "Farmer"), 12);
	AddRank(LOCTEXT("Rank4", "Rancher"), 17);
	AddRank(LOCTEXT("Rank5", "Master Farmer"), 23);
	AddRank(LOCTEXT("Rank6", "Legend of the Valley"), 29);
}

void UFarmMilestonesComponent::BeginPlay()
{
	Super::BeginPlay();
	if (const AActor* Owner = GetOwner())
	{
		if (UFarmProgressComponent* Progress = Owner->FindComponentByClass<UFarmProgressComponent>())
		{
			Progress->OnProgressChanged.AddUniqueDynamic(this, &UFarmMilestonesComponent::HandleSourceChanged);
		}
		if (UFarmOrdersComponent* Orders = Owner->FindComponentByClass<UFarmOrdersComponent>())
		{
			Orders->OnOrdersChanged.AddUniqueDynamic(this, &UFarmMilestonesComponent::HandleSourceChanged);
		}
	}
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this))
	{
		Cycle->OnNewDay.AddUniqueDynamic(this, &UFarmMilestonesComponent::HandleNewDay);
	}
}

void UFarmMilestonesComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this)) Cycle->OnNewDay.RemoveDynamic(this, &UFarmMilestonesComponent::HandleNewDay);
	Super::EndPlay(Reason);
}

void UFarmMilestonesComponent::HandleSourceChanged()
{
	CheckMilestones();
	OnMilestonesChanged.Broadcast();
}

void UFarmMilestonesComponent::HandleNewDay(int32 Day)
{
	HandleSourceChanged();
}

void UFarmMilestonesComponent::AddStat(EFarmStat Stat, int64 Amount)
{
	if (Amount <= 0) return;
	Counts.FindOrAdd(Stat) += Amount;
	CheckMilestones();
	OnMilestonesChanged.Broadcast();
}

int64 UFarmMilestonesComponent::GetStat(EFarmStat Stat) const
{
	// Counts kept elsewhere come from there; with nowhere to read them (a panel preview), from Counts.
	const int64* Kept = Counts.Find(Stat);
	const int64 Own = Kept ? *Kept : 0;
	const AActor* Owner = GetOwner();
	switch (Stat)
	{
	case EFarmStat::MoneyEarned:
	{
		const UFarmProgressComponent* Progress = Owner ? Owner->FindComponentByClass<UFarmProgressComponent>() : nullptr;
		return Progress ? Progress->GetMoneyEarned() : Own;
	}
	case EFarmStat::TilesCleared:
	{
		const UFarmProgressComponent* Progress = Owner ? Owner->FindComponentByClass<UFarmProgressComponent>() : nullptr;
		return Progress ? Progress->GetTilesCleared() : Own;
	}
	case EFarmStat::OrdersFilled:
	{
		const UFarmOrdersComponent* Orders = Owner ? Owner->FindComponentByClass<UFarmOrdersComponent>() : nullptr;
		return Orders ? Orders->GetCompletedOrders() : Own;
	}
	case EFarmStat::DaysFarmed:
	{
		// Whole days behind the farm: day 8 has seven.
		const UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this);
		return Cycle ? FMath::Max(Cycle->GetDay() - 1, 0) : Own;
	}
	default:
		return Own;
	}
}

UCurrencyComponent* UFarmMilestonesComponent::GetWallet() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UCurrencyComponent>() : nullptr;
}

int32 UFarmMilestonesComponent::CheckMilestones()
{
	UCurrencyComponent* Wallet = GetWallet();
	// A reward that didn't fit before is paid as soon as it does.
	if (OwedRewards > 0 && Wallet && Wallet->AddMoney(static_cast<int32>(OwedRewards))) OwedRewards = 0;

	const int32 RankBefore = GetRank();
	int32 NewlyReached = 0;
	for (int32 Index = 0; Index < Milestones.Num(); ++Index)
	{
		const FFarmMilestone& Milestone = Milestones[Index];
		if (Reached.Contains(Milestone.ID) || GetStat(Milestone.Stat) < Milestone.Target) continue;
		Reached.Add(Milestone.ID);
		++NewlyReached;
		if (bQuiet) continue;
		if (Milestone.Reward > 0 && (!Wallet || !Wallet->AddMoney(Milestone.Reward))) OwedRewards += Milestone.Reward;
		OnMilestoneReached.Broadcast(Index);
	}
	const int32 RankAfter = GetRank();
	if (!bQuiet && RankAfter > RankBefore) OnRankReached.Broadcast(RankAfter);
	return NewlyReached;
}

bool UFarmMilestonesComponent::IsReached(int32 MilestoneIndex) const
{
	return Milestones.IsValidIndex(MilestoneIndex) && Reached.Contains(Milestones[MilestoneIndex].ID);
}

int32 UFarmMilestonesComponent::GetRank() const
{
	int32 Rank = 0;
	for (int32 Index = 0; Index < Ranks.Num(); ++Index)
	{
		if (Reached.Num() >= Ranks[Index].MilestonesNeeded) Rank = Index;
	}
	return Rank;
}

int32 UFarmMilestonesComponent::GetMilestonesToNextRank() const
{
	const int32 Next = GetRank() + 1;
	return Ranks.IsValidIndex(Next) ? FMath::Max(Ranks[Next].MilestonesNeeded - Reached.Num(), 0) : 0;
}

TArray<int32> UFarmMilestonesComponent::GetLadder(EFarmStat Stat) const
{
	TArray<int32> Ladder;
	for (int32 Index = 0; Index < Milestones.Num(); ++Index)
	{
		if (Milestones[Index].Stat == Stat) Ladder.Add(Index);
	}
	Ladder.Sort([this](int32 A, int32 B) { return Milestones[A].Target < Milestones[B].Target; });
	return Ladder;
}

int32 UFarmMilestonesComponent::GetNextMilestone(EFarmStat Stat) const
{
	for (const int32 Index : GetLadder(Stat))
	{
		if (!IsReached(Index)) return Index;
	}
	return INDEX_NONE;
}

FText UFarmMilestonesComponent::DescribeGoal(EFarmStat Stat, int64 Target)
{
	const FText Number = FText::AsNumber(Target);
	switch (Stat)
	{
	case EFarmStat::CropsHarvested: return FText::Format(LOCTEXT("GoalCrops", "Harvest {0} {0}|plural(one=crop,other=crops)"), Number);
	case EFarmStat::AnimalProducts: return FText::Format(LOCTEXT("GoalAnimals", "Collect {0} wool or milk"), Number);
	case EFarmStat::GoodsMade: return FText::Format(LOCTEXT("GoalGoods", "Make {0} flour, cheese or cloth"), Number);
	case EFarmStat::OrdersFilled: return FText::Format(LOCTEXT("GoalOrders", "Fill {0} {0}|plural(one=order,other=orders)"), Number);
	case EFarmStat::MoneyEarned: return FText::Format(LOCTEXT("GoalMoney", "Earn ${0}"), Number);
	case EFarmStat::TilesCleared: return FText::Format(LOCTEXT("GoalLand", "Clear {0} {0}|plural(one=tile,other=tiles) of land"), Number);
	case EFarmStat::BuildingsPlaced: return FText::Format(LOCTEXT("GoalBuild", "Build {0} {0}|plural(one=building,other=buildings)"), Number);
	case EFarmStat::DaysFarmed: return FText::Format(LOCTEXT("GoalDays", "Farm for {0} {0}|plural(one=day,other=days)"), Number);
	default: return Number;
	}
}

FText UFarmMilestonesComponent::StatName(EFarmStat Stat)
{
	switch (Stat)
	{
	case EFarmStat::CropsHarvested: return LOCTEXT("StatCrops", "Crops");
	case EFarmStat::AnimalProducts: return LOCTEXT("StatAnimals", "Animals");
	case EFarmStat::GoodsMade: return LOCTEXT("StatGoods", "Workshop");
	case EFarmStat::OrdersFilled: return LOCTEXT("StatOrders", "Orders");
	case EFarmStat::MoneyEarned: return LOCTEXT("StatMoney", "Earnings");
	case EFarmStat::TilesCleared: return LOCTEXT("StatLand", "Land");
	case EFarmStat::BuildingsPlaced: return LOCTEXT("StatBuild", "Buildings");
	case EFarmStat::DaysFarmed: return LOCTEXT("StatDays", "Days");
	default: return FText::GetEmpty();
	}
}

TArray<EFarmStat> UFarmMilestonesComponent::AllStats()
{
	using enum EFarmStat;
	return { CropsHarvested, AnimalProducts, GoodsMade, OrdersFilled, MoneyEarned, TilesCleared, BuildingsPlaced, DaysFarmed };
}

void UFarmMilestonesComponent::GetSaveState(TMap<EFarmStat, int64>& OutCounts, TArray<FName>& OutReached) const
{
	OutCounts = Counts;
	OutReached = Reached.Array();
}

void UFarmMilestonesComponent::SetQuiet(bool bInQuiet)
{
	bQuiet = bInQuiet;
}

void UFarmMilestonesComponent::RestoreState(const TMap<EFarmStat, int64>& InCounts, const TArray<FName>& InReached)
{
	Counts = InCounts;
	Reached = TSet<FName>(InReached);
	OwedRewards = 0;
	// Whatever the loaded farm already meets counts as reached, without paying or announcing.
	bQuiet = true;
	CheckMilestones();
	bQuiet = false;
	OnMilestonesChanged.Broadcast();
}

UFarmMilestonesComponent* UFarmMilestonesComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UFarmMilestonesComponent>() : nullptr;
}

void UFarmMilestonesComponent::Report(const UObject* WorldContext, EFarmStat Stat, int64 Amount)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (UFarmMilestonesComponent* Milestones = Find(PC ? PC->GetPawn() : nullptr)) Milestones->AddStat(Stat, Amount);
}

#undef LOCTEXT_NAMESPACE
