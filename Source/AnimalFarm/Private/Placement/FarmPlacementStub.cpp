#include "Placement/FarmPlacementStub.h"

#include "Animals/AnimalPen.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "FarmPlacement"

AFarmPlacementStub::AFarmPlacementStub()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	PlacedClasses.Add(TEXT("AnimalPen"), AAnimalPen::StaticClass());
}

bool AFarmPlacementStub::IsInside(FIntPoint Cell) const
{
	const FIntPoint Centre = WorldToCell(GetActorLocation());
	return FMath::Abs(Cell.X - Centre.X) <= HalfExtent && FMath::Abs(Cell.Y - Centre.Y) <= HalfExtent;
}

FIntPoint AFarmPlacementStub::WorldToCell(const FVector& Location) const
{
	return FIntPoint(FMath::FloorToInt(Location.X / CellSize), FMath::FloorToInt(Location.Y / CellSize));
}

FVector AFarmPlacementStub::CellToWorld(FIntPoint Cell) const
{
	return FVector((Cell.X + 0.5f) * CellSize, (Cell.Y + 0.5f) * CellSize, GetActorLocation().Z);
}

EFarmTileState AFarmPlacementStub::GetTileState(FIntPoint Cell) const
{
	if (!IsInside(Cell)) return EFarmTileState::None;
	return Overgrown.Contains(Cell) ? EFarmTileState::Overgrown : EFarmTileState::Cleared;
}

bool AFarmPlacementStub::ClearTile(FIntPoint Cell, AActor* ByWhom)
{
	return IsInside(Cell) && Overgrown.Remove(Cell) > 0;
}

bool AFarmPlacementStub::CanPlace(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size, FText& OutReason) const
{
	if (Size.X < 1 || Size.Y < 1)
	{
		OutReason = LOCTEXT("NoSize", "Nothing to place");
		return false;
	}
	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			const FIntPoint Cell = Origin + FIntPoint(X, Y);
			switch (GetTileState(Cell))
			{
			case EFarmTileState::None:
				OutReason = LOCTEXT("Outside", "Outside the farm");
				return false;
			case EFarmTileState::Overgrown:
				OutReason = LOCTEXT("Overgrown", "Tiles are overgrown");
				return false;
			default:
				break;
			}
			if (GetOccupant(Cell))
			{
				OutReason = LOCTEXT("Occupied", "Something is already here");
				return false;
			}
		}
	}
	OutReason = FText::GetEmpty();
	return true;
}

AActor* AFarmPlacementStub::Place(const FBuildOption& Option, FIntPoint Origin, FIntPoint Size)
{
	FText Reason;
	if (!CanPlace(Option, Origin, Size, Reason)) return nullptr;
	const TSubclassOf<AActor>* Class = PlacedClasses.Find(Option.ID);
	if (!Class || !*Class || !GetWorld()) return nullptr;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Placed = GetWorld()->SpawnActor<AActor>(*Class, FarmPlacement::FootprintCentre(*this, Origin, Size), FRotator::ZeroRotator, Params);
	if (!Placed) return nullptr;
	if (AAnimalPen* Pen = Cast<AAnimalPen>(Placed))
	{
		Pen->SetHalfSize(FVector2D(Size.X, Size.Y) * CellSize * 0.5f);
	}

	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			Occupants.Add(Origin + FIntPoint(X, Y), Placed);
		}
	}
	return Placed;
}

AActor* AFarmPlacementStub::GetOccupant(FIntPoint Cell) const
{
	const TWeakObjectPtr<AActor>* Found = Occupants.Find(Cell);
	return Found ? Found->Get() : nullptr;
}

bool AFarmPlacementStub::Remove(AActor* Placed)
{
	if (!Placed) return false;
	TArray<FIntPoint> Cells;
	for (const TPair<FIntPoint, TWeakObjectPtr<AActor>>& Entry : Occupants)
	{
		if (Entry.Value.Get() == Placed) Cells.Add(Entry.Key);
	}
	if (Cells.IsEmpty()) return false;
	for (const FIntPoint& Cell : Cells) Occupants.Remove(Cell);
	Placed->Destroy();
	return true;
}

#undef LOCTEXT_NAMESPACE
