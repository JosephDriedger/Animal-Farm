#include "Components/CurrencyComponent.h"

UCurrencyComponent::UCurrencyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCurrencyComponent::BeginPlay()
{
	Super::BeginPlay();
	Money = FMath::Max(0, StartingMoney);
	OnMoneyChanged.Broadcast(Money);
}

bool UCurrencyComponent::AddMoney(int64 Amount)
{
	if (Amount <= 0 || !CanReceive(Amount)) return false;
	Money += static_cast<int32>(Amount);
	OnMoneyChanged.Broadcast(Money);
	return true;
}

bool UCurrencyComponent::TrySpend(int64 Amount)
{
	if (Amount <= 0 || !CanAfford(Amount)) return false;
	Money -= static_cast<int32>(Amount);
	OnMoneyChanged.Broadcast(Money);
	return true;
}
