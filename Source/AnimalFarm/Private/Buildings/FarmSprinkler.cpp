#include "Buildings/FarmSprinkler.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Tilemap/TileGrid.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "VFX/FarmEffectsSubsystem.h"

namespace
{
	// Sits Mesh so the middle of its bottom is at Base. The farm pack keeps its pivots where
	// the pieces stood in the pack's layout, so they are re-centred here.
	void PlaceOn(UStaticMeshComponent* Part, UStaticMesh* Mesh, const FVector& Base, const FRotator& Rotation, float Scale)
	{
		FVector Pivot = FVector::ZeroVector;
		if (Mesh)
		{
			Part->SetStaticMesh(Mesh);
			const FBox Bounds = Mesh->GetBoundingBox();
			Pivot = FVector(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);
		}
		Part->SetRelativeScale3D(FVector(Scale));
		Part->SetRelativeRotation(Rotation);
		Part->SetRelativeLocation(Base - Rotation.RotateVector(Pivot * Scale));
	}
}

AFarmSprinkler::AFarmSprinkler()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_post.Fence_post"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CanMesh(TEXT("/Game/_Main/Environment/FarmProps/Watering_can.Watering_can"));

	Post = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Post"));
	Post->SetupAttachment(RootComponent);
	Post->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Post->CanCharacterStepUpOn = ECB_No;
	constexpr float PostScale = 0.6f;
	PlaceOn(Post, PostMesh.Object, FVector::ZeroVector, FRotator::ZeroRotator, PostScale);

	// The can sits on top of the post, tipped forward as if pouring.
	const float PostHeight = PostMesh.Object ? PostMesh.Object->GetBoundingBox().GetSize().Z * PostScale : 80.0f;
	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(RootComponent);
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceOn(Head, CanMesh.Object, FVector(0.0f, 0.0f, PostHeight), FRotator(-20.0f, 0.0f, 0.0f), 0.8f);
}

void AFarmSprinkler::BeginPlay()
{
	Super::BeginPlay();
	GetWorldTimerManager().SetTimer(CheckTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { WaterCropsInRange(); }),
		CheckInterval, true, FMath::FRandRange(0.0f, CheckInterval));
}

ATileGrid* AFarmSprinkler::ResolveGrid()
{
	if (!Grid && GetWorld())
	{
		for (TActorIterator<ATileGrid> It(GetWorld()); It; ++It)
		{
			Grid = *It;
			break;
		}
	}
	return Grid;
}

FIntPoint AFarmSprinkler::GetCell()
{
	ATileGrid* Found = ResolveGrid();
	return Found ? Found->WorldPositionToGrid(GetActorLocation()) : FIntPoint::ZeroValue;
}

bool AFarmSprinkler::IsInRange(FIntPoint Cell) const
{
	const ATileGrid* Found = Grid;
	if (!Found) return false;
	const FIntPoint Own = Found->WorldPositionToGrid(GetActorLocation());
	return FMath::Abs(Cell.X - Own.X) <= RangeTiles && FMath::Abs(Cell.Y - Own.Y) <= RangeTiles;
}

int32 AFarmSprinkler::WaterCropsInRange()
{
	ATileGrid* Found = ResolveGrid();
	if (!Found) return 0;
	const FIntPoint Own = GetCell();
	// Water a crop that will run dry before the next check, so growth never stalls.
	const float LowWater = CheckInterval * 1.5f;
	int32 Watered = 0;
	for (int32 X = -RangeTiles; X <= RangeTiles; ++X)
	{
		for (int32 Y = -RangeTiles; Y <= RangeTiles; ++Y)
		{
			const FIntPoint Cell = Own + FIntPoint(X, Y);
			const FTileData* Tile = Found->GetTile(Cell);
			if (!Tile || Tile->PlantType == NoPlant || Tile->Growth >= 1.0f || Tile->WaterRemaining > LowWater) continue;
			if (!Found->WaterAt(Cell)) continue;
			++Watered;
			FVector Where = Found->GridToWorldPosition(Cell);
			Where.Z = Found->GetSurfaceHeight(Cell);
			UFarmEffectsSubsystem::PlayAtLocation(this, EFarmEffect::Water, Where);
		}
	}
	return Watered;
}
