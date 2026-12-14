#include "Buildings/Mill.h"

#include "Buildings/FarmBuildingParts.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Mill"

namespace MillShape
{
	// The mill's shape on its 2x2 foundation.
	const float BaseHeight = 20.0f;
	const FVector HouseSize(110.0f, 110.0f, 170.0f);
	const float SailLength = 85.0f;
}

AMill::AMill()
{
	using namespace MillShape;
	PrimaryActorTick.bCanEverTick = true;
	Storage->StorageName = LOCTEXT("Name", "Mill");

	FProcessingRecipe Flour;
	Flour.InputID = TEXT("Wheat");
	Flour.InputCount = 2;
	Flour.OutputID = TEXT("Flour");
	Flour.OutputCount = 1;
	Recipes.Add(Flour);

	// The farm pack (Stylized Farm Objects, CC BY 4.0): a flat stone for the footing, a crate
	// stood up tall for the house, and long planks for the sails.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> StoneMesh(TEXT("/Game/_Main/Environment/FarmProps/Stone_flat.Stone_flat"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlankMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_plank_long.Fence_plank_long"));

	Base = FarmBuildingParts::MakePart(this, TEXT("Base"), RootComponent, StoneMesh.Object, true);
	FarmBuildingParts::FitMesh(Base, FVector(180.0f, 180.0f, BaseHeight), FVector(0.0f, 0.0f, BaseHeight * 0.5f));

	House = FarmBuildingParts::MakePart(this, TEXT("House"), RootComponent, CrateMesh.Object, true);
	FarmBuildingParts::FitMesh(House, HouseSize, FVector(0.0f, 0.0f, BaseHeight + HouseSize.Z * 0.5f));

	// The hub sits on the house's front, high up; the sails turn about the hub's X axis.
	SailHub = CreateDefaultSubobject<USceneComponent>(TEXT("SailHub"));
	SailHub->SetupAttachment(RootComponent);
	SailHub->SetRelativeLocation(FVector(HouseSize.X * 0.5f + 8.0f, 0.0f, BaseHeight + HouseSize.Z * 0.78f));
	const FQuat PlankUp(FRotator(90.0f, 0.0f, 0.0f)); // The plank's length (its X) pointing out from the hub.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FQuat Around(FVector::XAxisVector, FMath::DegreesToRadians(90.0f * Index));
		UStaticMeshComponent* Sail = FarmBuildingParts::MakePart(this, *FString::Printf(TEXT("Sail%d"), Index), SailHub, PlankMesh.Object, false);
		FarmBuildingParts::FitMesh(Sail, FVector(SailLength, 20.0f, 4.0f), Around.RotateVector(FVector(0.0f, 0.0f, SailLength * 0.5f + 6.0f)), Around * PlankUp);
		Sails.Add(Sail);
	}
}

void AMill::UseBlades(UStaticMeshComponent* Blades, const FVector& Hub, const FVector& Axis)
{
	if (!Blades || !SailHub) return;
	for (UStaticMeshComponent* Sail : Sails)
	{
		if (Sail) Sail->SetVisibility(false);
	}
	// The hub turns about its own X, so point X along the blades' axle.
	const FTransform Was = Blades->GetRelativeTransform();
	SailHub->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromX(Axis).ToQuat(), Hub));
	Blades->AttachToComponent(SailHub, FAttachmentTransformRules::KeepRelativeTransform);
	Blades->SetRelativeTransform(Was * SailHub->GetRelativeTransform().Inverse());
}

void AMill::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (SailHub && HasWork()) SailHub->AddLocalRotation(FRotator(0.0f, 0.0f, SailSpeed * DeltaSeconds));
}

#undef LOCTEXT_NAMESPACE
