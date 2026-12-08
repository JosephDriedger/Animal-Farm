#include "Character/FarmTargeting.h"

#include "Tilemap/TileGrid.h"

FVector FarmTargeting::MoveDirection(const FVector2D& Input, float CameraYaw)
{
	const FRotator Yaw(0.0f, CameraYaw, 0.0f);
	const FVector Forward = Yaw.RotateVector(FVector::ForwardVector);
	const FVector Right = Yaw.RotateVector(FVector::RightVector);
	return (Forward * Input.Y + Right * Input.X).GetClampedToMaxSize(1.0f);
}

int32 FarmTargeting::PickTarget(const FVector& Origin, const FVector& Forward, const TArray<FVector>& Candidates,
	float MaxDistance, float CloseDistance)
{
	const FVector Facing = FVector(Forward.X, Forward.Y, 0.0f).GetSafeNormal();
	int32 Best = INDEX_NONE;
	float BestScore = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		const FVector Offset = FVector(Candidates[Index].X - Origin.X, Candidates[Index].Y - Origin.Y, 0.0f);
		const float Distance = Offset.Size();
		if (Distance > MaxDistance) continue;

		// 1 straight ahead, 0 to the side, negative behind.
		const float Alignment = Distance > KINDA_SMALL_NUMBER ? FVector::DotProduct(Facing, Offset / Distance) : 1.0f;
		if (Distance > CloseDistance && Alignment < 0.25f) continue;

		// Something straight ahead scores its distance; off to the side it counts as up to
		// twice as far, so a nearer thing at an angle loses to one directly in front.
		const float Score = Distance * (2.0f - FMath::Max(Alignment, 0.0f));
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Index;
		}
	}
	return Best;
}

FIntVector FarmTargeting::FacingColumn(const ATileGrid& Grid, const FVector& Origin, const FVector& Forward)
{
	const FVector Facing = FVector(Forward.X, Forward.Y, 0.0f).GetSafeNormal();
	const FIntPoint Cell = Grid.WorldPositionToGrid(Origin + Facing * Grid.CellSize);
	return FIntVector(Cell.X, Cell.Y, 0);
}

bool FarmTargeting::TopTile(const ATileGrid& Grid, const FIntVector& Column, FIntVector& OutCell)
{
	for (int32 Z = Grid.MaxHeight - 1; Z >= 0; --Z)
	{
		const FIntVector Cell(Column.X, Column.Y, Z);
		if (Grid.GetTile(FIntPoint(Cell.X, Cell.Y)))
		{
			OutCell = Cell;
			return true;
		}
	}
	return false;
}

bool FarmTargeting::FirstFreeCell(const ATileGrid& Grid, const FIntVector& Column, FIntVector& OutCell)
{
	for (int32 Z = 0; Z < Grid.MaxHeight; ++Z)
	{
		const FIntVector Cell(Column.X, Column.Y, Z);
		if (!Grid.GetTile(FIntPoint(Cell.X, Cell.Y)))
		{
			OutCell = Cell;
			return true;
		}
	}
	return false;
}
