#include "Placement/FarmPlacement.h"

#include "Engine/World.h"
#include "EngineUtils.h"

IFarmPlacement* FarmPlacement::Find(const UWorld* World)
{
	if (!World) return nullptr;
	for (TActorIterator<AActor> It(const_cast<UWorld*>(World)); It; ++It)
	{
		if (IFarmPlacement* Placement = Cast<IFarmPlacement>(*It)) return Placement;
	}
	return nullptr;
}

FIntPoint FarmPlacement::OriginFor(const IFarmPlacement& Placement, const FVector& Location, FIntPoint Size)
{
	const float Cell = FMath::Max(Placement.GetCellSize(), 1.0f);
	// Shift by half the footprint so Location ends up nearest its centre.
	const FVector Corner = Location - FVector((Size.X - 1) * Cell * 0.5f, (Size.Y - 1) * Cell * 0.5f, 0.0f);
	return Placement.WorldToCell(Corner);
}

FVector FarmPlacement::FootprintCentre(const IFarmPlacement& Placement, FIntPoint Origin, FIntPoint Size)
{
	const FVector First = Placement.CellToWorld(Origin);
	const FVector Last = Placement.CellToWorld(Origin + FIntPoint(FMath::Max(Size.X, 1) - 1, FMath::Max(Size.Y, 1) - 1));
	return (First + Last) * 0.5f;
}
