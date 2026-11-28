#include "Animals/AnimalPen.h"

#include "Animals/FarmAnimal.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/ItemDataAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 FenceSides = 4;
	constexpr float RailHeight = 40.0f;
	constexpr float RailThickness = 10.0f;
}

AAnimalPen::AAnimalPen()
{
	PrimaryActorTick.bCanEverTick = false;
	DefaultAnimalClass = AFarmAnimal::StaticClass();

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> RailMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	for (int32 Side = 0; Side < FenceSides; ++Side)
	{
		UStaticMeshComponent* Rail = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Fence%d"), Side));
		Rail->SetupAttachment(RootComponent);
		Rail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Rail->SetGenerateOverlapEvents(false);
		Rail->CanCharacterStepUpOn = ECB_No;
		if (RailMesh.Succeeded()) Rail->SetStaticMesh(RailMesh.Object);
		Fences.Add(Rail);
	}
	LayoutFences();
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
	// The engine cube is 100 units across and centred on its origin.
	const float Z = RailHeight * 0.5f;
	const FVector Along(RailThickness / 100.0f, HalfSize.Y / 50.0f, RailHeight / 100.0f);
	const FVector Across(HalfSize.X / 50.0f, RailThickness / 100.0f, RailHeight / 100.0f);
	const FVector Locations[FenceSides] = {
		FVector(HalfSize.X, 0.0f, Z), FVector(-HalfSize.X, 0.0f, Z), FVector(0.0f, HalfSize.Y, Z), FVector(0.0f, -HalfSize.Y, Z)};
	for (int32 Side = 0; Side < Fences.Num() && Side < FenceSides; ++Side)
	{
		if (!Fences[Side]) continue;
		Fences[Side]->SetRelativeLocation(Locations[Side]);
		Fences[Side]->SetRelativeScale3D(Side < 2 ? Along : Across);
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
