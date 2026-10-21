// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/AnimalFarmPlayerController.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"


void AAnimalFarmPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	
	if (IsLocalController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				// walking/ground context will be priority 0 (wasd)
				// looking around with mouse will be priority 0
				Subsystem->AddMappingContext(CurrentContext, 0);
			}
		}
	}
}

void AAnimalFarmPlayerController::AddInputFlyingContext()
{
	if (!IsLocalController()) return;
	
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(FlyingMappingContext, 1);
	}
}

void AAnimalFarmPlayerController::RemoveInputFlyingContext()
{
	if (!IsLocalController()) return;
	
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->RemoveMappingContext(FlyingMappingContext);
	}
}
