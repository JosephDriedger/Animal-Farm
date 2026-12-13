#include "Buildings/Loom.h"

#include "Buildings/FarmBuildingParts.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Loom"

namespace LoomShape
{
	// The loom's shape on its 2x1 foundation: long along X.
	const float HalfLength = 70.0f; // The corner posts' distance from the middle, along X.
	const float HalfDepth = 30.0f;  // ... and along Y.
	const FVector PostSize(12.0f, 12.0f, 95.0f);
	const FVector BeamSize(160.0f, 12.0f, 8.0f);
	const FVector WarpSize(140.0f, 52.0f, 5.0f);
	const float WarpHeight = 55.0f;
	const FVector ShuttleSize(22.0f, 12.0f, 9.0f);
	const float ShuttleTravel = 55.0f; // The farthest the shuttle goes from the middle.
}

ALoom::ALoom()
{
	using namespace LoomShape;
	PrimaryActorTick.bCanEverTick = true;
	Storage->SetDefaultCapacity(6);
	Storage->StorageName = LOCTEXT("Name", "Loom");
	MaxOutputPerDay = 6;

	FProcessingRecipe Cloth;
	Cloth.InputID = TEXT("Wool");
	Cloth.InputCount = 2;
	Cloth.OutputID = TEXT("Cloth");
	Cloth.OutputCount = 1;
	Recipes.Add(Cloth);

	// The farm pack (Stylized Farm Objects, CC BY 4.0): fence posts and planks for the frame,
	// a plank for the warp and a small crate for the shuttle.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_post.Fence_post"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlankMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_plank_long.Fence_plank_long"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));

	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const FVector Spot((Corner & 1) ? HalfLength : -HalfLength, (Corner & 2) ? HalfDepth : -HalfDepth, PostSize.Z * 0.5f);
		UStaticMeshComponent* Post = FarmBuildingParts::MakePart(this, *FString::Printf(TEXT("Post%d"), Corner), RootComponent, PostMesh.Object, true);
		FarmBuildingParts::FitMesh(Post, PostSize, Spot);
		Frame.Add(Post);
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FVector Spot(0.0f, Side == 0 ? -HalfDepth : HalfDepth, PostSize.Z - BeamSize.Z * 0.5f);
		UStaticMeshComponent* Beam = FarmBuildingParts::MakePart(this, *FString::Printf(TEXT("Beam%d"), Side), RootComponent, PlankMesh.Object, false);
		FarmBuildingParts::FitMesh(Beam, BeamSize, Spot);
		Frame.Add(Beam);
	}

	Warp = FarmBuildingParts::MakePart(this, TEXT("Warp"), RootComponent, PlankMesh.Object, true);
	FarmBuildingParts::FitMesh(Warp, WarpSize, FVector(0.0f, 0.0f, WarpHeight));

	Shuttle = FarmBuildingParts::MakePart(this, TEXT("Shuttle"), RootComponent, CrateMesh.Object, false);
	FarmBuildingParts::FitMesh(Shuttle, ShuttleSize, FVector(0.0f, 0.0f, WarpHeight + WarpSize.Z * 0.5f + ShuttleSize.Z * 0.5f));
	ShuttleRest = Shuttle->GetRelativeLocation();
}

float ALoom::GetShuttleOffset() const
{
	return Shuttle ? Shuttle->GetRelativeLocation().X - ShuttleRest.X : 0.0f;
}

void ALoom::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Shuttle) return;
	if (HasWork())
	{
		// Side to side across the warp: one trip every 1/ShuttleRate seconds.
		WeaveTime += DeltaSeconds * ShuttleRate;
		Shuttle->SetRelativeLocation(ShuttleRest + FVector(LoomShape::ShuttleTravel * FMath::Sin(PI * WeaveTime), 0.0f, 0.0f));
	}
	else if (WeaveTime != 0.0f)
	{
		WeaveTime = 0.0f;
		Shuttle->SetRelativeLocation(ShuttleRest);
	}
}

#undef LOCTEXT_NAMESPACE
