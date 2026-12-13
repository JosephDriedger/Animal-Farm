#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmMilestonesComponent.h"
#include "Components/FarmOrdersComponent.h"
#include "Components/FarmProgressComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UI/FarmJournalWidget.h"

// Milestones and ranks: reaching them, what they pay, and loading a farm without paying again.

namespace MilestoneTests
{
	// A farmer with a wallet, progress, orders and milestones, in a world of their own.
	struct FFarmer
	{
		UWorld* World = nullptr;
		AActor* Actor = nullptr;
		UFarmMilestonesComponent* Milestones = nullptr;
		UFarmProgressComponent* Progress = nullptr;
		UFarmOrdersComponent* Orders = nullptr;
		UCurrencyComponent* Wallet = nullptr;

		FFarmer()
		{
			UWorld::InitializationValues Values;
			Values.AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			Actor = World->SpawnActor<AActor>();
			if (!Actor) return;
			Progress = NewObject<UFarmProgressComponent>(Actor);
			Wallet = NewObject<UCurrencyComponent>(Actor);
			Orders = NewObject<UFarmOrdersComponent>(Actor);
			Milestones = NewObject<UFarmMilestonesComponent>(Actor);
		}

		~FFarmer()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}

		int32 IndexOf(const TCHAR* ID) const
		{
			return Milestones->Milestones.IndexOfByPredicate([ID](const FFarmMilestone& Milestone) { return Milestone.ID == FName(ID); });
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilestoneTest, "AnimalFarm.Milestones.Ranks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMilestoneTest::RunTest(const FString& Parameters)
{
	using namespace MilestoneTests;
	FFarmer Farmer;
	if (!TestNotNull(TEXT("The farmer spawns"), Farmer.Milestones)) return false;
	UFarmMilestonesComponent* Milestones = Farmer.Milestones;

	// Every milestone can be told apart and pays something; the top rank needs all of them.
	TSet<FName> Seen;
	for (const FFarmMilestone& Milestone : Milestones->Milestones)
	{
		TestFalse(*FString::Printf(TEXT("%s is the only one with its ID"), *Milestone.ID.ToString()), Seen.Contains(Milestone.ID));
		Seen.Add(Milestone.ID);
		TestFalse(TEXT("Has a title"), Milestone.Title.IsEmpty());
		TestTrue(TEXT("Pays a reward"), Milestone.Reward > 0);
	}
	for (const EFarmStat Stat : UFarmMilestonesComponent::AllStats())
	{
		TestTrue(TEXT("Every stat has a ladder of at least three"), Milestones->GetLadder(Stat).Num() >= 3);
	}
	for (int32 Index = 1; Index < Milestones->Ranks.Num(); ++Index)
	{
		TestTrue(TEXT("Each rank needs more than the last"), Milestones->Ranks[Index].MilestonesNeeded > Milestones->Ranks[Index - 1].MilestonesNeeded);
	}
	TestEqual(TEXT("The top rank needs every milestone"), Milestones->Ranks.Last().MilestonesNeeded, Milestones->Milestones.Num());

	// A new farm has nothing yet.
	TestEqual(TEXT("Nothing reached on a new farm"), Milestones->CheckMilestones(), 0);
	TestEqual(TEXT("A new farm is a greenhorn"), Milestones->GetRank(), 0);
	TestEqual(TEXT("Three to the next rank"), Milestones->GetMilestonesToNextRank(), 3);

	// Ten crops reach the first crop milestone, and it pays.
	const int32 Start = Farmer.Wallet->GetMoney();
	Milestones->AddStat(EFarmStat::CropsHarvested, 9);
	TestFalse(TEXT("Nine crops aren't enough"), Milestones->IsReached(Farmer.IndexOf(TEXT("Crops1"))));
	Milestones->AddStat(EFarmStat::CropsHarvested, 1);
	TestTrue(TEXT("Ten crops reach Green Thumb"), Milestones->IsReached(Farmer.IndexOf(TEXT("Crops1"))));
	TestEqual(TEXT("Green Thumb pays"), Farmer.Wallet->GetMoney(), Start + 50);
	TestEqual(TEXT("The next crop milestone is Field Hand"), Milestones->GetNextMilestone(EFarmStat::CropsHarvested), Farmer.IndexOf(TEXT("Crops2")));
	TestEqual(TEXT("Reaching it again pays nothing more"), Milestones->CheckMilestones(), 0);

	// Money earned and orders filled are read from the farm's own counts.
	Farmer.Progress->AddMoneyEarned(600);
	Farmer.Orders->RestoreState({}, 10, 0, 1, 1);
	TestEqual(TEXT("Money and orders are counted"), Milestones->GetStat(EFarmStat::MoneyEarned), int64(600));
	TestEqual(TEXT("Pocket Money and two order milestones"), Milestones->CheckMilestones(), 3);
	TestEqual(TEXT("Four reached"), Milestones->GetReachedCount(), 4);
	TestEqual(TEXT("Rank up to Hobby Farmer"), Milestones->GetRank(), 1);
	TestEqual(TEXT("All four paid"), Farmer.Wallet->GetMoney(), Start + 50 + 50 + 50 + 200);

	// Saving and loading: reached milestones stay reached and aren't paid again.
	TMap<EFarmStat, int64> Counts;
	TArray<FName> Reached;
	Milestones->GetSaveState(Counts, Reached);
	FFarmer Loaded;
	const int32 LoadedStart = Loaded.Wallet->GetMoney();
	Loaded.Milestones->RestoreState(Counts, Reached);
	TestEqual(TEXT("Loaded reached"), Loaded.Milestones->GetReachedCount(), 4);
	TestEqual(TEXT("Loaded crops"), Loaded.Milestones->GetStat(EFarmStat::CropsHarvested), int64(10));
	TestEqual(TEXT("Loading pays nothing"), Loaded.Wallet->GetMoney(), LoadedStart);

	// A farm saved before milestones quietly reaches what it already meets.
	FFarmer Old;
	const int32 OldStart = Old.Wallet->GetMoney();
	Old.Milestones->SetQuiet(true);
	Old.Progress->SetProgress(120, 6000);
	Old.Milestones->RestoreState({}, {});
	TestTrue(TEXT("An old farm has its money milestones"), Old.Milestones->IsReached(Old.IndexOf(TEXT("Money2"))));
	TestTrue(TEXT("and its land ones"), Old.Milestones->IsReached(Old.IndexOf(TEXT("Land2"))));
	TestEqual(TEXT("without being paid for them"), Old.Wallet->GetMoney(), OldStart);
	Old.Milestones->AddStat(EFarmStat::BuildingsPlaced);
	TestEqual(TEXT("After loading, milestones pay again"), Old.Wallet->GetMoney(), OldStart + 50);

	// Reports from the world need a player; without one they do nothing.
	UFarmMilestonesComponent::Report(Farmer.World, EFarmStat::GoodsMade, 5);
	TestEqual(TEXT("No player, no count"), Milestones->GetStat(EFarmStat::GoodsMade), int64(0));

	// The journal shows the rank and a row per stat.
	UFarmJournalWidget* Journal = NewObject<UFarmJournalWidget>(GetTransientPackage());
	Journal->Initialize();
	Journal->SetMilestones(Milestones);
	TestTrue(TEXT("The journal builds"), Journal->TakeWidget() != SNullWidget::NullWidget);
	TestEqual(TEXT("A row per stat"), Journal->GetRowCount(), UFarmMilestonesComponent::AllStats().Num());
	TestEqual(TEXT("Shows the rank"), Journal->GetRankText().ToString(), FString(TEXT("Hobby Farmer")));
	Journal->ReleaseSlateResources(true);
	return true;
}

#endif
