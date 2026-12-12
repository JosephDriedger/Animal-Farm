#include "Buildings/FeedTrough.h"

#include "Animals/AnimalPen.h"
#include "Animals/FarmAnimal.h"
#include "Character/PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemDataAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "VFX/FarmEffectsSubsystem.h"

#define LOCTEXT_NAMESPACE "FeedTrough"

namespace
{
	// The trough's size on its 2x1 foundation: long, narrow and low.
	const FVector TroughSize(170.0f, 70.0f, 45.0f);

	float FlatGap(const FBox2D& A, const FBox2D& B)
	{
		const float GapX = FMath::Max3(0.0, A.Min.X - B.Max.X, B.Min.X - A.Max.X);
		const float GapY = FMath::Max3(0.0, A.Min.Y - B.Max.Y, B.Min.Y - A.Max.Y);
		return FMath::Sqrt(GapX * GapX + GapY * GapY);
	}
}

AFeedTrough::AFeedTrough()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Storage = CreateDefaultSubobject<UStorageComponent>(TEXT("Storage"));
	Storage->StorageName = LOCTEXT("Name", "Feed Trough");

	// The farm pack's crate, stretched into a trough (Stylized Farm Objects, CC BY 4.0).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Body->CanCharacterStepUpOn = ECB_No;
	if (UStaticMesh* Mesh = CrateMesh.Object)
	{
		Body->SetStaticMesh(Mesh);
		const FBox Bounds = Mesh->GetBoundingBox();
		const FVector MeshSize = Bounds.GetSize();
		const FVector Scale(TroughSize.X / FMath::Max(MeshSize.X, 1.0), TroughSize.Y / FMath::Max(MeshSize.Y, 1.0),
			TroughSize.Z / FMath::Max(MeshSize.Z, 1.0));
		const FVector Pivot(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);
		Body->SetRelativeScale3D(Scale);
		Body->SetRelativeLocation(-Pivot * Scale);
	}
}

void AFeedTrough::BeginPlay()
{
	Super::BeginPlay();
	GetWorldTimerManager().SetTimer(CheckTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { FeedAnimalsInRange(); }),
		CheckInterval, true, FMath::FRandRange(0.0f, CheckInterval));
}

void AFeedTrough::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Interactor)) Player->OpenStorage(Storage);
}

FBox2D AFeedTrough::GetFootprint() const
{
	const FVector2D Centre(GetActorLocation());
	const FVector2D Half(TroughSize.X * 0.5f, TroughSize.Y * 0.5f);
	// A trough turned a quarter turn lies along Y instead.
	const bool bTurned = FMath::Abs(FRotator::NormalizeAxis(GetActorRotation().Yaw)) > 45.0f
		&& FMath::Abs(FRotator::NormalizeAxis(GetActorRotation().Yaw)) < 135.0f;
	const FVector2D Extent = bTurned ? FVector2D(Half.Y, Half.X) : Half;
	return FBox2D(Centre - Extent, Centre + Extent);
}

bool AFeedTrough::IsNextTo(const AAnimalPen* Pen) const
{
	return Pen && FlatGap(GetFootprint(), Pen->GetArea()) <= AdjacentDistance;
}

int32 AFeedTrough::FeedAnimalsInRange()
{
	UWorld* World = GetWorld();
	if (!World || !Storage) return 0;
	int32 Fed = 0;
	for (TActorIterator<AAnimalPen> It(World); It; ++It)
	{
		if (!IsNextTo(*It)) continue;
		for (AFarmAnimal* Animal : It->GetAnimals())
		{
			if (!Animal || Animal->IsFedToday()) continue;
			const TArray<FInventoryStack>& Slots = Storage->GetSlots();
			for (int32 Index = 0; Index < Slots.Num(); ++Index)
			{
				UItemDataAsset* Food = Slots[Index].Item;
				if (!Food || Slots[Index].Quantity <= 0 || !Animal->CanEat(Food)) continue;
				if (!Animal->Feed(Food)) break;
				Storage->RemoveFromSlot(Index, 1);
				UFarmEffectsSubsystem::PlayAtLocation(this, EFarmEffect::Feed, Animal->GetActorLocation());
				++Fed;
				break;
			}
		}
	}
	return Fed;
}

#undef LOCTEXT_NAMESPACE
