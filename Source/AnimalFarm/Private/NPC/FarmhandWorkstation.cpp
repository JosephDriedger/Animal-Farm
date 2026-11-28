#include "NPC/FarmhandWorkstation.h"

#include "Animals/AnimalPen.h"
#include "Character/PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interactable/FarmHarvestable.h"
#include "NPC/Farmhand.h"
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

bool AFarmhandWorkstation::IsNextTo(const AActor* Plot) const
{
	if (!IsValid(Plot)) return false;
	FVector Origin;
	FVector Extent;
	GetActorBounds(false, Origin, Extent);
	if (Extent.IsNearlyZero()) Extent = FVector(50.0f);
	const FBox2D Mine(FVector2D(Origin - Extent), FVector2D(Origin + Extent));
	return FlatGap(Mine, PlotArea(Plot)) <= AdjacentDistance;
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
