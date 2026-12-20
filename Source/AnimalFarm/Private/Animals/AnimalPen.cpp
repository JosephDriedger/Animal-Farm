#include "Animals/AnimalPen.h"

#include "Animals/FarmAnimal.h"
#include "AI/NavigationSystemBase.h"
#include "Buildings/FarmBuildingParts.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Data/ItemDataAsset.h"
#include "Tilemap/TileGrid.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UInstancedStaticMeshComponent* MakeFenceParts(AActor* Owner, USceneComponent* Parent, const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Parts = Owner->CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Parts->SetupAttachment(Parent);
		Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parts->SetGenerateOverlapEvents(false);
		Parts->CanCharacterStepUpOn = ECB_No;
		return Parts;
	}

	// Number of panels of PanelLength that best fill Length.
	int32 PanelsFor(float Length, float PanelLength)
	{
		return FMath::Max(1, FMath::RoundToInt(Length / FMath::Max(PanelLength, 1.0f)));
	}
}

namespace PenFence
{
	// One wall for each whole side, and two for the gate side, either side of the gate.
	constexpr int32 WallCount = 5;
	constexpr float WallThickness = 20.0f;

	// A straight stretch of fence in the pen's local space.
	struct FRun { FVector Start; FVector Dir; float Length; float Yaw; };

	// The fence is laid out in the gate's frame, where the gate is in the middle of the -X side,
	// then turned by GateYaw into the pen's space. These are the pen's half sizes in that frame.
	FVector2D FrameHalf(const FVector2D& HalfSize, float GateYaw)
	{
		return FMath::IsNearlyEqual(FMath::Abs(GateYaw), 90.0f, 1.0f) ? FVector2D(HalfSize.Y, HalfSize.X) : HalfSize;
	}

	// A point in the gate's frame, in the pen's local space.
	FVector ToPen(float X, float Y, float GateYaw)
	{
		return FRotator(0.0f, GateYaw, 0.0f).RotateVector(FVector(X, Y, 0.0f));
	}

	// The gap the gate leaves, kept so each side of it still has some fence.
	float GateGap(float GateWidth, const FVector2D& Half)
	{
		return FMath::Clamp(GateWidth, 0.0f, FMath::Max(static_cast<float>(Half.Y) * 2.0f - 40.0f, 0.0f));
	}

	// The fence's runs: three whole sides, and the gate side split around the gate.
	TArray<FRun, TInlineAllocator<WallCount>> Runs(const FVector2D& HalfSize, float GateWidth, float GateYaw)
	{
		const FVector2D Half = FrameHalf(HalfSize, GateYaw);
		const float HX = static_cast<float>(Half.X);
		const float HY = static_cast<float>(Half.Y);
		const float Gap = GateGap(GateWidth, Half);
		const float GateSideRun = HY - Gap * 0.5f;
		TArray<FRun, TInlineAllocator<WallCount>> Result = {
			{FVector(-HX, -HY, 0.0f), FVector::XAxisVector, HX * 2.0f, 0.0f},
			{FVector(-HX, HY, 0.0f), FVector::XAxisVector, HX * 2.0f, 0.0f},
			{FVector(HX, -HY, 0.0f), FVector::YAxisVector, HY * 2.0f, 90.0f},
			{FVector(-HX, -HY, 0.0f), FVector::YAxisVector, GateSideRun, 90.0f},
			{FVector(-HX, Gap * 0.5f, 0.0f), FVector::YAxisVector, GateSideRun, 90.0f}};
		const FRotator Turn(0.0f, GateYaw, 0.0f);
		for (FRun& Run : Result)
		{
			Run.Start = Turn.RotateVector(Run.Start);
			Run.Dir = Turn.RotateVector(Run.Dir);
			Run.Yaw += GateYaw;
		}
		return Result;
	}
}

AAnimalPen::AAnimalPen()
{
	PrimaryActorTick.bCanEverTick = false;
	DefaultAnimalClass = AFarmAnimal::StaticClass();

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	FenceSegments = MakeFenceParts(this, RootComponent, TEXT("FenceSegments"));
	FencePosts = MakeFenceParts(this, RootComponent, TEXT("FencePosts"));

	GateLeaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GateLeaf"));
	GateLeaf->SetupAttachment(RootComponent);
	GateLeaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GateLeaf->SetGenerateOverlapEvents(false);
	GateLeaf->CanCharacterStepUpOn = ECB_No;

	// Walls block pawns (the player, animals, farmhands) and nothing else, so the cursor, the
	// camera and interaction still see through the fence.
	for (int32 Index = 0; Index < PenFence::WallCount; ++Index)
	{
		UBoxComponent* Wall = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("FenceWall%d"), Index));
		Wall->SetupAttachment(RootComponent);
		Wall->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Wall->SetCollisionObjectType(ECC_WorldStatic);
		Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
		Wall->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Wall->SetGenerateOverlapEvents(false);
		Wall->SetCanEverAffectNavigation(true);
		Wall->CanCharacterStepUpOn = ECB_No;
		Wall->SetHiddenInGame(true);
		FenceWalls.Add(Wall);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Panel(TEXT("/Game/_Main/Environment/FarmProps/Fence_spaces.Fence_spaces"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Post(TEXT("/Game/_Main/Environment/FarmProps/Fence_post.Fence_post"));
	if (Panel.Succeeded()) FenceMesh = Panel.Object;
	if (Post.Succeeded()) PostMesh = Post.Object;
	LayoutFences();
}

int32 AAnimalPen::GetFencePanelCount() const
{
	return FenceSegments ? FenceSegments->GetInstanceCount() : 0;
}

void AAnimalPen::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	LayoutFences();
}

void AAnimalPen::SetHalfSize(FVector2D InHalfSize)
{
	HalfSize = FVector2D(FMath::Max(InHalfSize.X, 50.0f), FMath::Max(InHalfSize.Y, 50.0f));
	LayoutFences();
	// Pull anyone now outside back in.
	for (AFarmAnimal* Animal : GetAnimals()) Animal->AssignPen(this);
}

void AAnimalPen::LayoutFences()
{
	if (!FenceSegments || !FencePosts) return;
	FenceSegments->ClearInstances();
	FencePosts->ClearInstances();
	FenceSegments->SetStaticMesh(FenceMesh);
	FencePosts->SetStaticMesh(PostMesh);
	const FVector2D Half = PenFence::FrameHalf(HalfSize, GateYaw);
	const float HX = static_cast<float>(Half.X);
	const float Gap = PenFence::GateGap(GateWidth, Half);

	if (FenceMesh)
	{
		// The panel runs along its X axis. Centre each panel on its slot whatever its pivot.
		const FBox Bounds = FenceMesh->GetBoundingBox();
		const float PanelLength = Bounds.GetSize().X;
		const FVector MeshPivot(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);

		for (const PenFence::FRun& Run : PenFence::Runs(HalfSize, GateWidth, GateYaw))
		{
			if (Run.Length < 1.0f) continue;
			const int32 Count = PanelsFor(Run.Length, PanelLength);
			const float Stretch = Run.Length / (Count * PanelLength);
			const FVector Scale(Stretch, 1.0f, FenceHeightScale);
			const FRotator Rotation(0.0f, Run.Yaw, 0.0f);
			for (int32 Panel = 0; Panel < Count; ++Panel)
			{
				const FVector Centre = Run.Start + Run.Dir * (Run.Length * (Panel + 0.5f) / Count);
				const FVector Location = Centre - Rotation.RotateVector(MeshPivot * Scale);
				FenceSegments->AddInstance(FTransform(Rotation, Location, Scale));
			}
		}
	}
	if (PostMesh)
	{
		const FBox Bounds = PostMesh->GetBoundingBox();
		const FVector MeshPivot(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);
		const FVector Scale(FenceHeightScale);
		const FVector Posts[] = {
			FVector(-HalfSize.X, -HalfSize.Y, 0.0f), FVector(HalfSize.X, -HalfSize.Y, 0.0f),
			FVector(-HalfSize.X, HalfSize.Y, 0.0f), FVector(HalfSize.X, HalfSize.Y, 0.0f),
			PenFence::ToPen(-HX, -Gap * 0.5f, GateYaw), PenFence::ToPen(-HX, Gap * 0.5f, GateYaw)};
		for (const FVector& Location : Posts)
		{
			FencePosts->AddInstance(FTransform(FRotator::ZeroRotator, Location - MeshPivot * Scale, Scale));
		}
	}
	if (GateLeaf)
	{
		// One panel the width of the gap, hinged on the gate's +Y post and swung out of the pen.
		GateLeaf->SetStaticMesh(FenceMesh);
		if (FenceMesh)
		{
			const FVector MeshSize = FenceMesh->GetBoundingBox().GetSize();
			const float LeafLength = Gap * 0.95f;
			GateLeaf->SetRelativeTransform(FarmBuildingParts::FitStanding(FenceMesh,
				FVector(LeafLength, MeshSize.Y, MeshSize.Z * FenceHeightScale),
				PenFence::ToPen(-HX - LeafLength * 0.5f, Gap * 0.5f, GateYaw), FQuat(FRotator(0.0f, GateYaw, 0.0f))));
		}
		GateLeaf->SetVisibility(FenceMesh && Gap > 1.0f);
	}
	LayoutWalls();
}

void AAnimalPen::LayoutWalls()
{
	const TArray<PenFence::FRun, TInlineAllocator<PenFence::WallCount>> Runs = PenFence::Runs(HalfSize, GateWidth, GateYaw);
	for (int32 Index = 0; Index < FenceWalls.Num() && Index < Runs.Num(); ++Index)
	{
		UBoxComponent* Wall = FenceWalls[Index];
		if (!Wall) continue;
		const PenFence::FRun& Run = Runs[Index];
		const bool bAlongX = FMath::Abs(Run.Dir.X) > 0.5f;
		const float HalfLength = FMath::Max(Run.Length * 0.5f, 1.0f);
		const float HalfThickness = PenFence::WallThickness * 0.5f;
		Wall->SetBoxExtent(FVector(bAlongX ? HalfLength : HalfThickness, bAlongX ? HalfThickness : HalfLength, FenceWallHeight * 0.5f));
		Wall->SetRelativeLocation(Run.Start + Run.Dir * (Run.Length * 0.5f) + FVector(0.0f, 0.0f, FenceWallHeight * 0.5f));
		Wall->SetCollisionEnabled(Run.Length >= 1.0f ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (!IsTemplate() && GetWorld()) FNavigationSystem::UpdateComponentData(*Wall);
	}
}

FVector AAnimalPen::GetGateLocation() const
{
	const FVector2D Half = PenFence::FrameHalf(HalfSize, GateYaw);
	return GetActorTransform().TransformPosition(PenFence::ToPen(-static_cast<float>(Half.X), 0.0f, GateYaw));
}

bool AAnimalPen::IsFenceAt(const FVector& Location) const
{
	for (const UBoxComponent* Wall : FenceWalls)
	{
		if (!Wall || !Wall->IsCollisionEnabled()) continue;
		const FVector Local = Wall->GetComponentTransform().InverseTransformPosition(Location);
		const FVector Extent = Wall->GetUnscaledBoxExtent();
		if (FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z) return true;
	}
	return false;
}

FBox2D AAnimalPen::GetArea() const
{
	const FVector2D Middle(GetActorLocation());
	return FBox2D(Middle - HalfSize, Middle + HalfSize);
}

bool AAnimalPen::ContainsPoint(const FVector& Location) const
{
	return GetArea().IsInside(FVector2D(Location));
}

void AAnimalPen::PruneAnimals()
{
	Animals.RemoveAll([](const TWeakObjectPtr<AFarmAnimal>& Animal) { return !Animal.IsValid(); });
}

TArray<AFarmAnimal*> AAnimalPen::GetAnimals() const
{
	TArray<AFarmAnimal*> Result;
	for (const TWeakObjectPtr<AFarmAnimal>& Animal : Animals)
	{
		if (AFarmAnimal* Live = Animal.Get()) Result.Add(Live);
	}
	return Result;
}

bool AAnimalPen::IsFull() const
{
	return GetAnimals().Num() >= Capacity;
}

bool AAnimalPen::CanTakeCrate(const UItemDataAsset* Crate) const
{
	if (!Crate || Crate->GetItemData().ItemType != EItemType::AnimalCrate || IsFull()) return false;
	const TSubclassOf<AFarmAnimal>* Mapped = AnimalsByCrate.Find(Crate->GetItemData().ItemID);
	return (Mapped && *Mapped) || DefaultAnimalClass;
}

AFarmAnimal* AAnimalPen::PlaceAnimalFromCrate(UItemDataAsset* Crate)
{
	if (!CanTakeCrate(Crate)) return nullptr;

	const TSubclassOf<AFarmAnimal>* Mapped = AnimalsByCrate.Find(Crate->GetItemData().ItemID);
	AFarmAnimal* Animal = SpawnAnimal(Mapped && *Mapped ? *Mapped : DefaultAnimalClass);
	if (Animal) Animal->SetStage(EAnimalStage::Baby);
	return Animal;
}

TSubclassOf<AFarmAnimal> AAnimalPen::AnimalClassForGrownItem(const UItemDataAsset* Item) const
{
	if (!Item || Item->GetItemData().ItemType != EItemType::GrownAnimal) return nullptr;
	const FName ID = Item->GetItemData().ItemID;
	if (ID.IsNone()) return nullptr;

	// The pen already lists every kind of animal it holds, by crate.
	TArray<TSubclassOf<AFarmAnimal>> Kinds;
	for (const TPair<FName, TSubclassOf<AFarmAnimal>>& Entry : AnimalsByCrate) Kinds.AddUnique(Entry.Value);
	Kinds.AddUnique(DefaultAnimalClass);
	for (const TSubclassOf<AFarmAnimal>& Kind : Kinds)
	{
		if (Kind && Kind->GetDefaultObject<AFarmAnimal>()->GetGrownItemID() == ID) return Kind;
	}
	return nullptr;
}

bool AAnimalPen::CanTakeGrownAnimal(const UItemDataAsset* Item) const
{
	return !IsFull() && AnimalClassForGrownItem(Item) != nullptr;
}

AFarmAnimal* AAnimalPen::PlaceGrownAnimal(UItemDataAsset* Item)
{
	if (!CanTakeGrownAnimal(Item)) return nullptr;
	AFarmAnimal* Animal = SpawnAnimal(AnimalClassForGrownItem(Item));
	// A grown adult that hasn't eaten today, with no product on the way yet.
	if (Animal) Animal->RestoreState(EAnimalStage::Adult, Animal->GetMealsToGrow(), false, false, 0);
	return Animal;
}

AFarmAnimal* AAnimalPen::SpawnAnimal(TSubclassOf<AFarmAnimal> Class)
{
	UWorld* World = GetWorld();
	if (!World || !Class) return nullptr;

	FRandomStream Stream(FMath::Rand());
	const FVector2D Point = FarmAnimals::RandomPointInPen(GetArea(), FenceMargin, Stream);
	const AFarmAnimal* Defaults = Class->GetDefaultObject<AFarmAnimal>();
	const float HalfHeight = Defaults->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Location(Point, GetActorLocation().Z + HalfHeight + 5.0f);
	const FRotator Facing(0.0f, Stream.FRandRange(0.0f, 360.0f), 0.0f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AFarmAnimal* Animal = World->SpawnActor<AFarmAnimal>(Class, Location, Facing, Params);
	if (!Animal) return nullptr;

	AddAnimal(Animal);
	return Animal;
}

bool AAnimalPen::AddAnimal(AFarmAnimal* Animal)
{
	if (!Animal) return false;
	PruneAnimals();
	if (Animals.Contains(Animal)) return true;
	if (IsFull()) return false;

	if (AAnimalPen* Previous = Animal->GetPen(); Previous && Previous != this) Previous->RemoveAnimal(Animal);
	Animals.Add(Animal);
	Animal->AssignPen(this);
	return true;
}

void AAnimalPen::RemoveAnimal(AFarmAnimal* Animal)
{
	Animals.Remove(Animal);
	if (Animal && Animal->GetPen() == this) Animal->AssignPen(nullptr);
}

AAnimalPen* AAnimalPen::FindPenAt(UWorld* World, const FVector& Location)
{
	if (!World) return nullptr;
	for (TActorIterator<AAnimalPen> It(World); It; ++It)
	{
		if (It->ContainsPoint(Location)) return *It;
	}
	return nullptr;
}

bool AAnimalPen::ApplyFarmTool_Implementation(EFarmToolAction Action, APlayerCharacter* User, UItemDataAsset* Item)
{
	switch (Action)
	{
	case EFarmToolAction::PlaceAnimal:
		if (Item && Item->GetItemData().ItemType == EItemType::GrownAnimal) return PlaceGrownAnimal(Item) != nullptr;
		return PlaceAnimalFromCrate(Item) != nullptr;
	case EFarmToolAction::Feed:
		for (AFarmAnimal* Animal : GetAnimals())
		{
			if (!Animal->IsFedToday() && Animal->CanEat(Item)) return Animal->Feed(Item);
		}
		return false;
	default:
		return false;
	}
}

FVector AAnimalPen::GetRouteWaypoint(const FVector& From, const FVector& Goal) const
{
	const bool bFromInside = ContainsPoint(From);
	if (bFromInside == ContainsPoint(Goal)) return Goal;

	// In the gate's frame the gate is at X = -Half.X. Waypoints stand a stride out from it on
	// either side; the corridor through it joins them.
	constexpr float Stride = 110.0f;
	const FTransform& Transform = GetActorTransform();
	const FVector Local = FRotator(0.0f, GateYaw, 0.0f).UnrotateVector(Transform.InverseTransformPosition(From));
	const FVector2D Half = PenFence::FrameHalf(HalfSize, GateYaw);
	const float HX = static_cast<float>(Half.X);
	const float HalfGap = PenFence::GateGap(GateWidth, Half) * 0.5f;
	const bool bInGateway = FMath::Abs(Local.X + HX) <= Stride + 20.0f && FMath::Abs(Local.Y) < FMath::Max(HalfGap - 10.0f, 1.0f);
	// Going in: reach the outside spot, then walk through. Going out: the reverse.
	const bool bUseOutsideSpot = bFromInside ? bInGateway : !bInGateway;
	FVector Waypoint = Transform.TransformPosition(PenFence::ToPen(-HX + (bUseOutsideSpot ? -Stride : Stride), 0.0f, GateYaw));
	Waypoint.Z = From.Z;
	return Waypoint;
}

void AAnimalPen::FaceGateToward(const FVector& Point)
{
	// The side whose outward direction is closest to the way to Point.
	const FVector Toward = GetActorTransform().InverseTransformVector(Point - GetActorLocation());
	float Yaw = 0.0f;
	if (FMath::Abs(Toward.X) >= FMath::Abs(Toward.Y)) Yaw = Toward.X >= 0.0f ? 180.0f : 0.0f;
	else Yaw = Toward.Y >= 0.0f ? -90.0f : 90.0f;
	if (FMath::IsNearlyEqual(Yaw, GateYaw)) return;
	GateYaw = Yaw;
	LayoutFences();
}

void AAnimalPen::BeginPlay()
{
	Super::BeginPlay();
	FaceGateTowardFarm();
}

void AAnimalPen::FaceGateTowardFarm()
{
	// The grid's cells run from its origin along +X and +Y.
	for (TActorIterator<ATileGrid> It(GetWorld()); It; ++It)
	{
		const FVector Middle(It->Width * It->CellSize * 0.5f, It->Length * It->CellSize * 0.5f, 0.0f);
		FaceGateToward(It->GetActorTransform().TransformPosition(Middle));
		return;
	}
}
