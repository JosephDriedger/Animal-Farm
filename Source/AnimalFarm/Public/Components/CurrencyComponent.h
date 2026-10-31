// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CurrencyComponent.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoneyChanged, int32, NewTotal);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ANIMALFARM_API UCurrencyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UCurrencyComponent();

	UPROPERTY(BlueprintAssignable, Category = "Currency")
	FOnMoneyChanged OnMoneyChanged;

	UFUNCTION(BlueprintCallable, Category = "Currency")
	void AddMoney(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Currency")
	bool TrySpend(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Currency")
	int32 GetMoney() const { return Money; }

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Currency")
	int32 StartingMoney = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Currency")
	int32 Money = 0;
};
