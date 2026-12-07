#include "Animals/AnimalPen.h"

#include "Animals/FarmAnimal.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Data/ItemDataAsset.h"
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

AAnimalPen::AAnimalPen()
{
	PrimaryActorTick.bCanEverTick = false;
	DefaultAnimalClass = AFarmAnimal::StaticClass();

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	FenceSegments = MakeFenceParts(this, RootComponent, TEXT("FenceSegments"));
	FencePosts = MakeFenceParts(this, RootComponent, TEXT("FencePosts"));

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

	if (FenceMesh)
	{
		// The panel runs along its X axis. Centre each panel on its slot whatever its pivot.
		const FBox Bounds = FenceMesh->GetBoundingBox();
		const float PanelLength = Bounds.GetSize().X;
		const FVector MeshPivot(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);

		struct FSide { FVector Start; FVector Dir; float Length; float Yaw; };
		const FSide Sides[] = {
			{FVector(-HalfSize.X, -HalfSize.Y, 0.0f), FVector::XAxisVector, HalfSize.X * 2.0f, 0.0f},
			{FVector(-HalfSize.X, HalfSize.Y, 0.0f), FVector::XAxisVector, HalfSize.X * 2.0f, 0.0f},
			{FVector(-HalfSize.X, -HalfSize.Y, 0.0f), FVector::YAxisVector, HalfSize.Y * 2.0f, 90.0f},
			{FVector(HalfSize.X, -HalfSize.Y, 0.0f), FVector::YAxisVector, HalfSize.Y * 2.0f, 90.0f}};
		for (const FSide& Side : Sides)
		{
			const int32 Count = PanelsFor(Side.Length, PanelLength);
			const float Stretch = Side.Length / (Count * PanelLength);
			const FVector Scale(Stretch, 1.0f, FenceHeightScale);
			const FRotator Rotation(0.0f, Side.Yaw, 0.0f);
			for (int32 Panel = 0; Panel < Count; ++Panel)
			{
				const FVector Centre = Side.Start + Side.Dir * (Side.Length * (Panel + 0.5f) / Count);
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
		for (const FVector2D Corner : {FVector2D(-1, -1), FVector2D(1, -1), FVector2D(-1, 1), FVector2D(1, 1)})
		{
			const FVector Location(Corner.X * HalfSize.X, Corner.Y * HalfSize.Y, 0.0f);
			FencePosts->AddInstance(FTransform(FRotator::ZeroRotator, Location - MeshPivot * Scale, Scale));
		}
	}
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
	UWorld* World = GetWorld();
	if (!World || !CanTakeCrate(Crate)) return nullptr;

	const TSubclassOf<AFarmAnimal>* Mapped = AnimalsByCrate.Find(Crate->GetItemData().ItemID);
	const TSubclassOf<AFarmAnimal> Class = Mapped && *Mapped ? *Mapped : DefaultAnimalClass;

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

	Animal->SetStage(EAnimalStage::Baby);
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
