// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "TileGrid.generated.h"

UCLASS()
class ANIMALFARM_API ATileGrid : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ATileGrid();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid")
	float CellSize = 100.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid", meta=(ClampMin="1"))
	int32 MaxHeight = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid")
    TObjectPtr<UStaticMesh> TileMesh;

    UFUNCTION(BlueprintCallable)
    bool PlaceTile(FIntVector Cell);

    UFUNCTION(BlueprintCallable)
    bool RemoveTile(FIntVector Cell);

	UFUNCTION(BlueprintPure)
	bool HasTile(FIntVector Cell) const { return OccupiedCells.Contains(Cell); }

    FIntVector WorldToCellPos(const FVector& WorldPos) const;
    FVector CellToLocalPos(const FIntVector& Cell) const;

    FIntVector HitToPlaceCell(const FHitResult& Hit) const;
    FIntVector HitToRemoveCell(const FHitResult& Hit) const;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> InstancedStaticMesh;
	
	TSet<FIntVector> OccupiedCells;

	FIntVector ClampToHeight(const FIntVector& Cell) const;
	
public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;
};
