// Fill out your copyright notice in the Description page of Project Settings.


#include "Tilemap/TileGrid.h"


// Sets default values
ATileGrid::ATileGrid()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	InstancedStaticMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("InstancedStaticMesh"));
	SetRootComponent(InstancedStaticMesh);
	InstancedStaticMesh->SetCollisionProfileName(TEXT("BlockAll"));
}

bool ATileGrid::PlaceTile(const FIntVector Cell)
{
	if (Cell.Z < 0 || Cell.Z >= MaxHeight) return false;
	if (OccupiedCells.Contains(Cell)) return false;

	InstancedStaticMesh->AddInstance(FTransform(CellToLocalPos(Cell)), false);
	OccupiedCells.Add(Cell);
	return true;
}

bool ATileGrid::RemoveTile(const FIntVector Cell)
{
	if (!OccupiedCells.Contains(Cell)) return false;

	const FVector WorldCenter = GetActorTransform().TransformPosition(CellToLocalPos(Cell));
	TArray<int32> Instances = InstancedStaticMesh->GetInstancesOverlappingSphere(
		WorldCenter, CellSize * 0.25f, /*bSphereInWorldSpace=*/false);

	if (Instances.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("TileGrid: cell %s marked occupied but no instance found"), *Cell.ToString());
		OccupiedCells.Remove(Cell);
		return false;
	}

	Instances.Sort(TGreater<int32>());
	for (const int32 InstanceIndex : Instances)
	{
		InstancedStaticMesh->RemoveInstance(InstanceIndex);
	}

	OccupiedCells.Remove(Cell);
	return true;
}

FIntVector ATileGrid::WorldToCellPos(const FVector& WorldPos) const
{
	const FVector L = GetActorTransform().InverseTransformPosition(WorldPos) / CellSize;
	return FIntVector(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y), FMath::FloorToInt(L.Z));
}

FVector ATileGrid::CellToLocalPos(const FIntVector& Cell) const
{
	return (FVector(Cell) + FVector(0.5f)) * CellSize;
}

FIntVector ATileGrid::HitToPlaceCell(const FHitResult& Hit) const
{
	return ClampToHeight(WorldToCellPos(Hit.ImpactPoint + Hit.ImpactNormal * (CellSize * 0.5f)));
}

FIntVector ATileGrid::HitToRemoveCell(const FHitResult& Hit) const
{
	return ClampToHeight(WorldToCellPos(Hit.ImpactPoint - Hit.ImpactNormal * (CellSize * 0.5f)));
}

// Called when the game starts or when spawned
void ATileGrid::BeginPlay()
{
	Super::BeginPlay();
	if (TileMesh)
	{
		InstancedStaticMesh->SetStaticMesh(TileMesh);
	}
}

// Called every frame
void ATileGrid::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

FIntVector ATileGrid::ClampToHeight(const FIntVector& Cell) const
{
	return FIntVector(Cell.X, Cell.Y, FMath::Clamp(Cell.Z, 0, MaxHeight - 1));
}
