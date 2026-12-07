// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/AnimalFarmGameInstance.h"

#include "Core/AnimalFarmSaveGame.h"
#include "Kismet/GameplayStatics.h"

void UAnimalFarmGameInstance::SaveTileGridData()
{
	if (!IsValid(SaveData)) { return; }
	ATileGrid* TileGrid = Cast<ATileGrid>(UGameplayStatics::GetActorOfClass(GetWorld(), ATileGrid::StaticClass()));
	if (!IsValid(TileGrid))
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, TEXT("SaveTileGridData: no TileGrid found."));
		}
		return;
	}
	SaveData->TileGridSaveData = TileGrid->SaveTileGrid();
	UE_LOG(LogTemp, Warning, TEXT("SaveTileGridData: copied %d tiles."), SaveData->TileGridSaveData.Tiles.Num());
}
