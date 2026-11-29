#pragma once

#include "CoreMinimal.h"

class ATileGrid;

// The geometry behind top-down movement (#9), the camera (#13) and picking what the player
// is facing (#11). Kept free of the pawn so tests can check it without a world.
namespace FarmTargeting
{
	// World-space direction for a move input (X right, Y forward) under a camera looking
	// along CameraYaw. Length is at most 1.
	ANIMALFARM_API FVector MoveDirection(const FVector2D& Input, float CameraYaw);

	// Picks the candidate the player at Origin, facing Forward, most plausibly means: the
	// nearest within MaxDistance that is roughly in front, weighting distance by how far off
	// to the side it is. Anything within CloseDistance counts whatever the angle, so a thing
	// the player is standing on still gets picked. Returns INDEX_NONE if none qualifies.
	ANIMALFARM_API int32 PickTarget(const FVector& Origin, const FVector& Forward, const TArray<FVector>& Candidates,
		float MaxDistance, float CloseDistance = 60.0f);

	// The grid column one cell in front of Origin. Z is left at 0; use the column helpers to
	// find a height.
	ANIMALFARM_API FIntVector FacingColumn(const ATileGrid& Grid, const FVector& Origin, const FVector& Forward);

	// The highest occupied cell in Column, or false when the column is clear.
	ANIMALFARM_API bool TopTile(const ATileGrid& Grid, const FIntVector& Column, FIntVector& OutCell);

	// The lowest free cell in Column, or false when the column is full.
	ANIMALFARM_API bool FirstFreeCell(const ATileGrid& Grid, const FIntVector& Column, FIntVector& OutCell);
}
