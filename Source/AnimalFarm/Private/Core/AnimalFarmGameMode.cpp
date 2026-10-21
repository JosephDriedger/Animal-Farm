// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/AnimalFarmGameMode.h"

#include "Character/BaseCharacter.h"

AAnimalFarmGameMode::AAnimalFarmGameMode()
{
	DefaultPawnClass = ABaseCharacter::StaticClass();
}
