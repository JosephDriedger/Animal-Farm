// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Tilemap/TileGrid.h"
#include "AnimalFarmSaveGame.generated.h"

/**
 * 
 */
UCLASS()
class ANIMALFARM_API UAnimalFarmSaveGame : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="SaveGame")
	FTileGridSaveData TileGridSaveData;
};
