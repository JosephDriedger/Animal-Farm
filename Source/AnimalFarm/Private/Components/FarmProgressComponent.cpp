#include "Components/FarmProgressComponent.h"

#include "Data/ItemDataAsset.h"
#include "GameFramework/Actor.h"

#define LOCTEXT_NAMESPACE "FarmProgress"

namespace
{
	int32 AddClamped(int32 Current, int64 Amount)
	{
		return static_cast<int32>(FMath::Min<int64>(static_cast<int64>(Current) + Amount, MAX_int32));
	}
}

UFarmProgressComponent::UFarmProgressComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UFarmProgressComponent::AddTilesCleared(int32 Count)
{
	if (Count <= 0) return;
	TilesCleared = AddClamped(TilesCleared, Count);
	OnProgressChanged.Broadcast();
}

void UFarmProgressComponent::AddMoneyEarned(int64 Amount)
{
	if (Amount <= 0) return;
	MoneyEarned = AddClamped(MoneyEarned, Amount);
	OnProgressChanged.Broadcast();
}

void UFarmProgressComponent::SetProgress(int32 InTilesCleared, int32 InMoneyEarned)
{
	TilesCleared = FMath::Max(0, InTilesCleared);
	MoneyEarned = FMath::Max(0, InMoneyEarned);
	OnProgressChanged.Broadcast();
}

bool UFarmProgressComponent::IsUnlocked(const FItemData& Item) const
{
	return TilesCleared >= Item.UnlockTilesCleared && MoneyEarned >= Item.UnlockMoneyEarned;
}

FText UFarmProgressComponent::DescribeMissing(const FItemData& Item) const
{
	const int32 TilesLeft = Item.UnlockTilesCleared - TilesCleared;
	const int32 MoneyLeft = Item.UnlockMoneyEarned - MoneyEarned;
	const FText Tiles = FText::Format(LOCTEXT("Tiles", "clear {0} more {0}|plural(one=tile,other=tiles)"), FText::AsNumber(TilesLeft));
	const FText Money = FText::Format(LOCTEXT("Money", "earn ${0} more"), FText::AsNumber(MoneyLeft));
	FText Missing;
	if (TilesLeft > 0 && MoneyLeft > 0) Missing = FText::Format(LOCTEXT("Both", "{0} and {1}"), Tiles, Money);
	else if (TilesLeft > 0) Missing = Tiles;
	else if (MoneyLeft > 0) Missing = Money;
	else return FText::GetEmpty();
	// Capitalise the first letter: "Clear 6 more tiles", "Earn $120 more".
	FString Sentence = Missing.ToString();
	Sentence[0] = FChar::ToUpper(Sentence[0]);
	return FText::FromString(Sentence);
}

UFarmProgressComponent* UFarmProgressComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UFarmProgressComponent>() : nullptr;
}

void UFarmProgressComponent::ReportTilesCleared(const AActor* Actor, int32 Count)
{
	if (UFarmProgressComponent* Progress = Find(Actor)) Progress->AddTilesCleared(Count);
}

void UFarmProgressComponent::ReportMoneyEarned(const AActor* Actor, int64 Amount)
{
	if (UFarmProgressComponent* Progress = Find(Actor)) Progress->AddMoneyEarned(Amount);
}

#undef LOCTEXT_NAMESPACE
