#include "Buildings/Warehouse.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Warehouse"

namespace
{
	// Scales Mesh to Size and stands it on Z = 0 at Centre, as a relative transform.
	FTransform FitMesh(const UStaticMesh* Mesh, const FVector& Size, const FVector& Centre, float Yaw = 0.0f)
	{
		const FBox Bounds = Mesh->GetBoundingBox();
		const FVector MeshSize = Bounds.GetSize();
		const FVector Scale(Size.X / FMath::Max(MeshSize.X, 1.0), Size.Y / FMath::Max(MeshSize.Y, 1.0), Size.Z / FMath::Max(MeshSize.Z, 1.0));
		const FVector Pivot(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);
		const FRotator Rotation(0.0f, Yaw, 0.0f);
		return FTransform(Rotation, Centre - Rotation.RotateVector(Pivot * Scale), Scale);
	}

	// How tall each pile is, in crates, going round the deck. Fixed so every warehouse looks alike.
	constexpr int32 PileHeights[] = { 2, 1, 3, 2, 1, 2, 3, 1, 2, 2, 1, 3 };
}

AWarehouse::AWarehouse()
{
	// A plain root, so the deck's flat scale doesn't squash the crates on it.
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Mesh->SetupAttachment(Root);
	Mesh->CanCharacterStepUpOn = ECB_No;

	Storage->SetDefaultCapacity(60);
	Storage->StorageName = LOCTEXT("Name", "Warehouse");

	// The farm pack's crates (Stylized Farm Objects, CC BY 4.0): a long plank board for the
	// deck, and plain crates for the piles.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DeckMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate_side_long.Crate_side_long"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PileMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	if (DeckMesh.Succeeded()) Mesh->SetStaticMesh(DeckMesh.Object);
	if (PileMesh.Succeeded()) CrateMesh = PileMesh.Object;

	Crates = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Crates"));
	Crates->SetupAttachment(Root);
	Crates->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Crates->CanCharacterStepUpOn = ECB_No;
	if (CrateMesh) Crates->SetStaticMesh(CrateMesh);

	// A sensible look before placement sizes it (e.g. dropped into a level by hand).
	LayOut(FVector2D(500.0f, 400.0f));
}

void AWarehouse::LayOut(FVector2D Footprint, float CellSize)
{
	CellSize = FMath::Max(CellSize, 10.0f);
	Footprint = FVector2D(FMath::Max(Footprint.X, CellSize), FMath::Max(Footprint.Y, CellSize));

	// The deck covers most of the footprint, ankle high.
	if (UStaticMesh* Deck = Mesh ? Mesh->GetStaticMesh() : nullptr)
	{
		const FTransform DeckTransform = FitMesh(Deck, FVector(Footprint.X * 0.92f, Footprint.Y * 0.92f, CellSize * 0.12f), FVector::ZeroVector);
		Mesh->SetRelativeTransform(DeckTransform);
	}

	if (!Crates) return;
	Crates->ClearInstances();
	if (!CrateMesh) return;

	// Piles on a grid of roughly crate-sized spots, leaving a walkway gap between them.
	const float Spot = CellSize * 0.95f;
	const float CrateSize = CellSize * 0.7f;
	const int32 Columns = FMath::Max(FMath::FloorToInt(Footprint.X * 0.85f / Spot), 1);
	const int32 Rows = FMath::Max(FMath::FloorToInt(Footprint.Y * 0.85f / Spot), 1);
	const FVector2D Start(-(Columns - 1) * Spot * 0.5f, -(Rows - 1) * Spot * 0.5f);
	int32 Pile = 0;
	for (int32 Y = 0; Y < Rows; ++Y)
	{
		for (int32 X = 0; X < Columns; ++X)
		{
			// Every few spots stays empty, so it reads as piles, not one block.
			if ((X + 2 * Y) % 4 == 3) continue;
			const int32 Height = PileHeights[Pile++ % UE_ARRAY_COUNT(PileHeights)];
			for (int32 Level = 0; Level < Height; ++Level)
			{
				// Upper crates sit a touch turned, so the stacks look handled.
				const float Yaw = Level == 0 ? 0.0f : ((X + Y + Level) % 2 == 0 ? 8.0f : -6.0f);
				const FVector Centre(Start.X + X * Spot, Start.Y + Y * Spot, CellSize * 0.12f + Level * CrateSize);
				Crates->AddInstance(FitMesh(CrateMesh, FVector(CrateSize), Centre, Yaw));
			}
		}
	}
}

int32 AWarehouse::GetCrateCount() const
{
	return Crates ? Crates->GetInstanceCount() : 0;
}

#undef LOCTEXT_NAMESPACE
