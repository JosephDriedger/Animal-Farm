// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AnimalFarmPlayerController.generated.h"

class UInputMappingContext;
/**
 * 
 */
UCLASS()
class ANIMALFARM_API AAnimalFarmPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	void AddInputFlyingContext();
	void RemoveInputFlyingContext();
	
protected:
	UPROPERTY(EditAnywhere, Category = "Input")
	TArray<UInputMappingContext*> DefaultMappingContexts;
	
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputMappingContext*	FlyingMappingContext;
	
	virtual void SetupInputComponent() override;
};
