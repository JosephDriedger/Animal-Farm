// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "AnimalFarmGameInstance.generated.h"

struct FTileGridSaveData;
class UAnimalFarmSaveGame;

/**
 * 
 */
UCLASS()
class ANIMALFARM_API UAnimalFarmGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
protected:
	UFUNCTION(BlueprintCallable, Category="SaveGame")
	void SaveTileGridData();
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SaveGame")
	TObjectPtr<UAnimalFarmSaveGame> SaveData;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SaveGame")
	FString Slot = TEXT("SaveSlot_01");
};
