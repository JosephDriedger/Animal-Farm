#include "Core/FarmNavigationSubsystem.h"

#include "Components/BrushComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "PhysicsEngine/BodySetup.h"
#include "Tilemap/TileGrid.h"

bool UFarmNavigationSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

FBox UFarmNavigationSubsystem::GetGridBounds(const ATileGrid& Grid)
{
	// The grid's cells run from its origin along +X and +Y.
	const FVector Far(Grid.Width * Grid.CellSize, Grid.Length * Grid.CellSize, 0.0f);
	const FTransform& Transform = Grid.GetActorTransform();
	FBox Box(ForceInit);
	Box += Transform.TransformPosition(FVector::ZeroVector);
	Box += Transform.TransformPosition(FVector(Far.X, 0.0f, 0.0f));
	Box += Transform.TransformPosition(FVector(0.0f, Far.Y, 0.0f));
	Box += Transform.TransformPosition(Far);
	return Box.ExpandBy(FVector(Margin, Margin, HalfHeight));
}

ANavMeshBoundsVolume* UFarmNavigationSubsystem::SpawnBounds(UWorld& World, const FBox& Box)
{
	if (!Box.IsValid) return nullptr;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ANavMeshBoundsVolume* Volume = World.SpawnActor<ANavMeshBoundsVolume>(ANavMeshBoundsVolume::StaticClass(),
		FTransform(Box.GetCenter()), Params);
	if (!Volume) return nullptr;

	// A brush component with a box body setup reports that box as its bounds. The volume
	// registered with the navigation system while it was still empty, so tell it again.
	UBrushComponent* Brush = Volume->GetBrushComponent();
	UBodySetup* Shape = NewObject<UBodySetup>(Brush);
	const FVector Size = Box.GetSize();
	Shape->AggGeom.BoxElems.Add(FKBoxElem(Size.X, Size.Y, Size.Z));
	Brush->BrushBodySetup = Shape;
	Brush->UpdateBounds();
	if (UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World))
	{
		Navigation->OnNavigationBoundsUpdated(Volume);
	}
	return Volume;
}

void UFarmNavigationSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	for (TActorIterator<ANavMeshBoundsVolume> It(&InWorld); It; ++It)
	{
		// The level brings its own navmesh.
		return;
	}

	FBox Farm(ForceInit);
	for (TActorIterator<ATileGrid> It(&InWorld); It; ++It)
	{
		Farm += GetGridBounds(**It);
	}
	SpawnedBounds = SpawnBounds(InWorld, Farm);
}
