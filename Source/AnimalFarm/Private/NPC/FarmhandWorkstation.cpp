#include "NPC/FarmhandWorkstation.h"

#include "Animals/AnimalPen.h"
#include "Character/PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemCatalog.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interactable/FarmHarvestable.h"
#include "NPC/Farmhand.h"
#include "Tilemap/TileGrid.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Places a prop from the Stylized Farm Objects pack, whose meshes keep their pivots where they
	// sat in the pack's layout. Base is where the middle of the mesh's bottom ends up.
	UStaticMeshComponent* MakeProp(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, UStaticMesh* Mesh,
		const FVector& Base, const FRotator& Rotation, float Scale, bool bCollides)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetCollisionEnabled(bCollides ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (bCollides) Part->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Part->SetGenerateOverlapEvents(false);
		Part->CanCharacterStepUpOn = ECB_No;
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
		return Part;
	}

	// The flat footprint of a plot: a pen's fenced area, or else the actor's bounds.
	FBox2D PlotArea(const AActor* Plot)
	{
		if (const AAnimalPen* Pen = Cast<AAnimalPen>(Plot)) return Pen->GetArea();
		FVector Origin;
		FVector Extent;
		Plot->GetActorBounds(false, Origin, Extent);
		return FBox2D(FVector2D(Origin - Extent), FVector2D(Origin + Extent));
	}

	float FlatGap(const FBox2D& A, const FBox2D& B)
	{
		const float GapX = FMath::Max3(0.0, A.Min.X - B.Max.X, B.Min.X - A.Max.X);
		const float GapY = FMath::Max3(0.0, A.Min.Y - B.Max.Y, B.Min.Y - A.Max.Y);
		return FMath::Sqrt(GapX * GapX + GapY * GapY);
	}
}

AFarmhandWorkstation::AFarmhandWorkstation()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Storage = CreateDefaultSubobject<UStorageComponent>(TEXT("Storage"));
	FarmhandClass = AFarmhand::StaticClass();

	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) ItemCatalog = DefaultCatalog.Object;

	// A tool crate with a fork, shovel and hoe leaning on its back, all from the Stylized Farm
	// Objects pack (CC BY 4.0, see the README credits). Farmhands come and go at the front (+X).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ForkMesh(TEXT("/Game/_Main/Environment/FarmProps/Fork.Fork"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ShovelMesh(TEXT("/Game/_Main/Environment/FarmProps/Shovel.Shovel"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HoeMesh(TEXT("/Game/_Main/Environment/FarmProps/Hoe.Hoe"));
	Crate = MakeProp(this, RootComponent, TEXT("Crate"), CrateMesh.Object, FVector::ZeroVector, FRotator::ZeroRotator, 1.0f, true);
	Fork = MakeProp(this, RootComponent, TEXT("Fork"), ForkMesh.Object, FVector(-62.0f, -28.0f, 0.0f), FRotator(-14.0f, 90.0f, 0.0f), 0.6f, false);
	Shovel = MakeProp(this, RootComponent, TEXT("Shovel"), ShovelMesh.Object, FVector(-62.0f, 8.0f, 0.0f), FRotator(-12.0f, 90.0f, 4.0f), 0.6f, false);
	Hoe = MakeProp(this, RootComponent, TEXT("Hoe"), HoeMesh.Object, FVector(-50.0f, 34.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), 0.8f, false);
}

void AFarmhandWorkstation::BeginPlay()
{
	Super::BeginPlay();
	SpawnFarmhands();
}

void AFarmhandWorkstation::Destroyed()
{
	// Farmhands belong to the workstation: when it is removed (#31), they go too.
	for (AFarmhand* Hand : Farmhands)
	{
		if (IsValid(Hand)) Hand->Destroy();
	}
	Farmhands.Reset();
	Claims.Reset();
	CropClaims.Reset();
	Super::Destroyed();
}

void AFarmhandWorkstation::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Interactor)) Player->OpenStorage(Storage);
}

void AFarmhandWorkstation::SpawnFarmhands()
{
	UWorld* World = GetWorld();
	if (!World || !FarmhandClass) return;
	Farmhands.RemoveAll([](const TObjectPtr<AFarmhand>& Hand) { return !IsValid(Hand); });
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	Params.Owner = this;
	while (Farmhands.Num() < FarmhandCount)
	{
		// In a row in front of the crate, standing on the ground (the capsule's half height up).
		const float Side = (Farmhands.Num() - (FarmhandCount - 1) * 0.5f) * 90.0f;
		const FVector Location = GetActorTransform().TransformPosition(FVector(130.0f, Side, 90.0f));
		AFarmhand* Hand = World->SpawnActor<AFarmhand>(FarmhandClass, Location, GetActorRotation(), Params);
		if (!Hand) break;
		Hand->SetWorkstation(this);
		Farmhands.Add(Hand);
	}
}

TArray<AFarmhand*> AFarmhandWorkstation::GetFarmhands() const
{
	TArray<AFarmhand*> Result;
	for (AFarmhand* Hand : Farmhands)
	{
		if (IsValid(Hand)) Result.Add(Hand);
	}
	return Result;
}

FBox2D AFarmhandWorkstation::GetFootprint() const
{
	FVector Origin;
	FVector Extent;
	GetActorBounds(false, Origin, Extent);
	if (Extent.IsNearlyZero()) Extent = FVector(50.0f);
	return FBox2D(FVector2D(Origin - Extent), FVector2D(Origin + Extent));
}

bool AFarmhandWorkstation::IsNextTo(const AActor* Plot) const
{
	if (!IsValid(Plot)) return false;
	return FlatGap(GetFootprint(), PlotArea(Plot)) <= AdjacentDistance;
}

bool AFarmhandWorkstation::IsCropNextTo(ATileGrid* Grid, const FIntPoint Cell) const
{
	if (!IsValid(Grid)) return false;
	// A crop on farmland counts when the farmland does, so the whole field gets worked. A lone
	// tilled tile counts on its own.
	FIntPoint Min = Cell;
	FIntPoint Max = Cell;
	if (const FPlotData* Plot = Grid->GetPlot(Cell))
	{
		if (Plot->Type == Field)
		{
			Min = Plot->Min;
			Max = Plot->Max;
		}
	}
	const float Half = Grid->CellSize * 0.5f;
	const FVector A = Grid->GridToWorldPosition(Min);
	const FVector B = Grid->GridToWorldPosition(Max);
	const FBox2D Area(FVector2D(FMath::Min(A.X, B.X) - Half, FMath::Min(A.Y, B.Y) - Half),
		FVector2D(FMath::Max(A.X, B.X) + Half, FMath::Max(A.Y, B.Y) + Half));
	return FlatGap(GetFootprint(), Area) <= AdjacentDistance;
}

UItemDataAsset* AFarmhandWorkstation::FindCropItem(ATileGrid* Grid, const FIntPoint Cell) const
{
	const FTileData* Tile = IsValid(Grid) ? Grid->GetTile(Cell) : nullptr;
	if (!Tile || !ItemCatalog) return nullptr;
	return ItemCatalog->FindItem(ATileGrid::CropItemFor(Tile->PlantType));
}

bool AFarmhandWorkstation::IsCropClaimed(const FIntPoint Cell) const
{
	const TWeakObjectPtr<AFarmhand>* Worker = CropClaims.Find(Cell);
	return Worker && Worker->IsValid();
}

bool AFarmhandWorkstation::ClaimCrop(AFarmhand* Worker, ATileGrid*& OutGrid, FIntPoint& OutCell)
{
	OutGrid = nullptr;
	UWorld* World = GetWorld();
	if (!World || !Worker) return false;
	PruneClaims();
	ReleaseWork(Worker);

	const FVector From = Worker->GetActorLocation();
	float BestDistance = TNumericLimits<float>::Max();
	for (TActorIterator<ATileGrid> It(World); It; ++It)
	{
		ATileGrid* Grid = *It;
		if (!IsValid(Grid)) continue;
		for (const FIntPoint& Cell : Grid->GetRipeCrops())
		{
			if (IsCropClaimed(Cell) || !IsCropNextTo(Grid, Cell) || !FindCropItem(Grid, Cell)) continue;
			const float Distance = FVector::DistSquared2D(From, Grid->GridToWorldPosition(Cell));
			if (Distance < BestDistance)
			{
				OutGrid = Grid;
				OutCell = Cell;
				BestDistance = Distance;
			}
		}
	}
	if (OutGrid) CropClaims.Add(OutCell, Worker);
	return OutGrid != nullptr;
}

FVector AFarmhandWorkstation::GetDropOffLocation() const
{
	return GetActorLocation() + GetActorForwardVector() * 110.0f;
}

void AFarmhandWorkstation::PruneClaims()
{
	for (auto It = Claims.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid() || !It->Value.IsValid()) It.RemoveCurrent();
	}
	for (auto It = CropClaims.CreateIterator(); It; ++It)
	{
		if (!It->Value.IsValid()) It.RemoveCurrent();
	}
}

bool AFarmhandWorkstation::IsClaimed(const AActor* Target) const
{
	const TWeakObjectPtr<AFarmhand>* Worker = Claims.Find(TWeakObjectPtr<AActor>(const_cast<AActor*>(Target)));
	return Worker && Worker->IsValid();
}

void AFarmhandWorkstation::ReleaseWork(AFarmhand* Worker)
{
	for (auto It = Claims.CreateIterator(); It; ++It)
	{
		if (It->Value.Get() == Worker) It.RemoveCurrent();
	}
	for (auto It = CropClaims.CreateIterator(); It; ++It)
	{
		if (It->Value.Get() == Worker) It.RemoveCurrent();
	}
}

AActor* AFarmhandWorkstation::ClaimWork(AFarmhand* Worker)
{
	UWorld* World = GetWorld();
	if (!World || !Worker) return nullptr;
	PruneClaims();
	ReleaseWork(Worker);

	const FVector From = Worker->GetActorLocation();
	AActor* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Candidate = *It;
		if (!IsValid(Candidate) || !Candidate->Implements<UFarmHarvestable>() || IsClaimed(Candidate)) continue;
		if (!IFarmHarvestable::Execute_IsReadyToHarvest(Candidate)) continue;
		if (!IsNextTo(IFarmHarvestable::Execute_GetHarvestPlot(Candidate))) continue;
		const float Distance = FVector::DistSquared2D(From, Candidate->GetActorLocation());
		if (Distance < BestDistance)
		{
			Best = Candidate;
			BestDistance = Distance;
		}
	}
	if (Best) Claims.Add(Best, Worker);
	return Best;
}
