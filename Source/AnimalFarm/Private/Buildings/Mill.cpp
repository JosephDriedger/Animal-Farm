#include "Buildings/Mill.h"

#include "Character/PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Environment/FarmDayCycleSubsystem.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Mill"

namespace
{
	// Scales the component's mesh to Size (in the mesh's own axes) and centres it on Centre,
	// turned by Rotation, as a relative transform.
	void FitMesh(UStaticMeshComponent* Component, const FVector& Size, const FVector& Centre, const FQuat& Rotation = FQuat::Identity)
	{
		const UStaticMesh* Mesh = Component ? Component->GetStaticMesh() : nullptr;
		if (!Mesh) return;
		const FBox Bounds = Mesh->GetBoundingBox();
		const FVector MeshSize = Bounds.GetSize();
		const FVector Scale(Size.X / FMath::Max(MeshSize.X, 1.0), Size.Y / FMath::Max(MeshSize.Y, 1.0), Size.Z / FMath::Max(MeshSize.Z, 1.0));
		Component->SetRelativeScale3D(Scale);
		Component->SetRelativeRotation(Rotation);
		Component->SetRelativeLocation(Centre - Rotation.RotateVector(Bounds.GetCenter() * Scale));
	}

	UStaticMeshComponent* MakePart(AActor* Owner, FName Name, USceneComponent* Parent, UStaticMesh* Mesh, bool bBlocks)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetCollisionProfileName(bBlocks ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Part->CanCharacterStepUpOn = ECB_No;
		if (Mesh) Part->SetStaticMesh(Mesh);
		return Part;
	}

	// The mill's shape on its 2x2 foundation.
	const float BaseHeight = 20.0f;
	const FVector HouseSize(110.0f, 110.0f, 170.0f);
	const float SailLength = 85.0f;
}

AMill::AMill()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Storage = CreateDefaultSubobject<UStorageComponent>(TEXT("Storage"));
	Storage->SetDefaultCapacity(8);
	Storage->StorageName = LOCTEXT("Name", "Mill");

	FMillRecipe Flour;
	Flour.InputID = TEXT("Wheat");
	Flour.InputCount = 2;
	Flour.OutputID = TEXT("Flour");
	Flour.OutputCount = 1;
	Recipes.Add(Flour);

	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) ItemCatalog = DefaultCatalog.Object;

	// The farm pack (Stylized Farm Objects, CC BY 4.0): a flat stone for the footing, a crate
	// stood up tall for the house, and long planks for the sails.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> StoneMesh(TEXT("/Game/_Main/Environment/FarmProps/Stone_flat.Stone_flat"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlankMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_plank_long.Fence_plank_long"));

	Base = MakePart(this, TEXT("Base"), RootComponent, StoneMesh.Object, true);
	FitMesh(Base, FVector(180.0f, 180.0f, BaseHeight), FVector(0.0f, 0.0f, BaseHeight * 0.5f));

	House = MakePart(this, TEXT("House"), RootComponent, CrateMesh.Object, true);
	FitMesh(House, HouseSize, FVector(0.0f, 0.0f, BaseHeight + HouseSize.Z * 0.5f));

	// The hub sits on the house's front, high up; the sails turn about the hub's X axis.
	SailHub = CreateDefaultSubobject<USceneComponent>(TEXT("SailHub"));
	SailHub->SetupAttachment(RootComponent);
	SailHub->SetRelativeLocation(FVector(HouseSize.X * 0.5f + 8.0f, 0.0f, BaseHeight + HouseSize.Z * 0.78f));
	const FQuat PlankUp(FRotator(90.0f, 0.0f, 0.0f)); // The plank's length (its X) pointing out from the hub.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FQuat Around(FVector::XAxisVector, FMath::DegreesToRadians(90.0f * Index));
		UStaticMeshComponent* Sail = MakePart(this, *FString::Printf(TEXT("Sail%d"), Index), SailHub, PlankMesh.Object, false);
		FitMesh(Sail, FVector(SailLength, 20.0f, 4.0f), Around.RotateVector(FVector(0.0f, 0.0f, SailLength * 0.5f + 6.0f)), Around * PlankUp);
		Sails.Add(Sail);
	}
}

void AMill::BeginPlay()
{
	Super::BeginPlay();
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this)) Cycle->OnNewDay.AddDynamic(this, &AMill::HandleNewDay);
}

void AMill::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UFarmDayCycleSubsystem* Cycle = UFarmDayCycleSubsystem::Get(this)) Cycle->OnNewDay.RemoveDynamic(this, &AMill::HandleNewDay);
	Super::EndPlay(Reason);
}

void AMill::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (SailHub && HasWork()) SailHub->AddLocalRotation(FRotator(0.0f, 0.0f, SailSpeed * DeltaSeconds));
}

void AMill::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(Interactor)) Player->OpenStorage(Storage);
}

UItemDataAsset* AMill::FindItem(FName ItemID) const
{
	return ItemCatalog ? ItemCatalog->FindItem(ItemID) : nullptr;
}

bool AMill::HasWork() const
{
	if (!Storage) return false;
	for (const FMillRecipe& Recipe : Recipes)
	{
		UItemDataAsset* Input = FindItem(Recipe.InputID);
		if (Input && FindItem(Recipe.OutputID) && Storage->GetQuantity(Input) >= FMath::Max(Recipe.InputCount, 1)) return true;
	}
	return false;
}

int32 AMill::Grind()
{
	if (!Storage) return 0;
	int32 Made = 0;
	for (const FMillRecipe& Recipe : Recipes)
	{
		UItemDataAsset* Input = FindItem(Recipe.InputID);
		UItemDataAsset* Output = FindItem(Recipe.OutputID);
		const int32 InputCount = FMath::Max(Recipe.InputCount, 1);
		const int32 OutputCount = FMath::Max(Recipe.OutputCount, 1);
		if (!Input || !Output) continue;
		while (Made + OutputCount <= MaxOutputPerDay && Storage->GetQuantity(Input) >= InputCount)
		{
			// Take the grain first, so the room it frees counts; put it back if the output won't fit.
			if (!Storage->RemoveItems(Input, InputCount)) break;
			if (Storage->GetAddableQuantity(Output) < OutputCount)
			{
				Storage->AddItems(Input, InputCount);
				break;
			}
			Storage->AddItems(Output, OutputCount);
			Made += OutputCount;
		}
	}
	return Made;
}

void AMill::HandleNewDay(int32 Day)
{
	Grind();
}

#undef LOCTEXT_NAMESPACE
