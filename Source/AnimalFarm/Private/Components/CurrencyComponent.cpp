// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/CurrencyComponent.h"


// Sets default values for this component's properties
UCurrencyComponent::UCurrencyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// Called when the game starts
void UCurrencyComponent::BeginPlay()
{
	Super::BeginPlay();

	Money = StartingMoney;
	OnMoneyChanged.Broadcast(Money);
}

void UCurrencyComponent::AddMoney(int32 Amount)
{
	if (Amount == 0) return;

	Money = FMath::Max(0, Money + Amount);
	OnMoneyChanged.Broadcast(Money);
}

bool UCurrencyComponent::TrySpend(int32 Amount)
{
	if (Amount <= 0) return false;
	if (Money < Amount) return false;

	Money -= Amount;
	OnMoneyChanged.Broadcast(Money);
	return true;
}
