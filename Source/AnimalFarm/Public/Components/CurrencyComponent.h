#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CurrencyComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoneyChanged, int32, NewTotal);

// Whole-unit wallet. Every successful change broadcasts OnMoneyChanged immediately.
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UCurrencyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCurrencyComponent();

	UPROPERTY(BlueprintAssignable, Category = "Currency")
	FOnMoneyChanged OnMoneyChanged;

	// Adds a positive amount. Fails without change if the total would exceed MAX_int32.
	UFUNCTION(BlueprintCallable, Category = "Currency")
	bool AddMoney(int64 Amount);

	// Spends a positive amount. Fails without change when funds are insufficient.
	UFUNCTION(BlueprintCallable, Category = "Currency")
	bool TrySpend(int64 Amount);

	UFUNCTION(BlueprintPure, Category = "Currency")
	bool CanAfford(int64 Amount) const { return Amount >= 0 && Amount <= Money; }

	UFUNCTION(BlueprintPure, Category = "Currency")
	bool CanReceive(int64 Amount) const { return Amount >= 0 && Amount <= static_cast<int64>(MAX_int32) - Money; }

	UFUNCTION(BlueprintPure, Category = "Currency")
	int32 GetMoney() const { return Money; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Currency", meta = (ClampMin = "0"))
	int32 StartingMoney = 100;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Currency")
	int32 Money = 0;
};
