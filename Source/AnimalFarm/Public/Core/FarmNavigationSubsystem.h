#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FarmNavigationSubsystem.generated.h"

class ANavMeshBoundsVolume;
class ATileGrid;

// Gives a game world a navmesh over the farm, so farmhands path around buildings.
//
// At begin play it spawns a navmesh bounds volume covering every tile grid (plus a margin),
// and the navigation system builds the navmesh at runtime. RuntimeGeneration is Dynamic
// (Config/DefaultEngine.ini), so the navmesh updates as buildings are placed and removed.
// Doing this in code keeps the level (Lvl_Main) untouched. A level that already has its
// own navmesh bounds volume is left alone.
UCLASS()
class ANIMALFARM_API UFarmNavigationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// Extra space around the grid, so paths can go round its edge (cm).
	static constexpr float Margin = 500.0f;
	// Height the volume covers above and below the grid (cm).
	static constexpr float HalfHeight = 1000.0f;

	// The volume it spawned, or null if the level had one already or there is no grid.
	ANavMeshBoundsVolume* GetSpawnedBounds() const { return SpawnedBounds.Get(); }

	// The world-space box a grid's navmesh should cover.
	static FBox GetGridBounds(const ATileGrid& Grid);

	// Spawns a navmesh bounds volume filling Box. Its brush is a box collision shape set up
	// in code, since brushes can only be built in the editor.
	static ANavMeshBoundsVolume* SpawnBounds(UWorld& World, const FBox& Box);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	TWeakObjectPtr<ANavMeshBoundsVolume> SpawnedBounds;
};
