#include "Buildings/CheesePress.h"

#include "Buildings/FarmBuildingParts.h"
#include "Components/StaticMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "CheesePress"

namespace CheesePressShape
{
	// The press's shape on its single tile.
	const FVector VatSize(70.0f, 70.0f, 45.0f);
	const FVector WeightSize(56.0f, 56.0f, 12.0f);
	const FVector PostSize(12.0f, 12.0f, 115.0f);
	const float PostSpread = 42.0f; // Each upright's distance from the middle, along Y.
	const FVector BeamSize(100.0f, 14.0f, 8.0f);
	const float WeightGap = 4.0f; // Between the vat's top and the resting weight.
}

ACheesePress::ACheesePress()
{
	using namespace CheesePressShape;
	PrimaryActorTick.bCanEverTick = true;
	Storage->SetDefaultCapacity(6);
	Storage->StorageName = LOCTEXT("Name", "Cheese Press");
	MaxOutputPerDay = 5;

	FProcessingRecipe Cheese;
	Cheese.InputID = TEXT("Milk");
	Cheese.InputCount = 3;
	Cheese.OutputID = TEXT("Cheese");
	Cheese.OutputCount = 1;
	Recipes.Add(Cheese);

	// The farm pack (Stylized Farm Objects, CC BY 4.0): a crate for the vat, fence posts and a
	// plank for the frame, and a flat stone for the weight.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrateMesh(TEXT("/Game/_Main/Environment/FarmProps/Crate.Crate"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_post.Fence_post"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlankMesh(TEXT("/Game/_Main/Environment/FarmProps/Fence_plank.Fence_plank"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> StoneMesh(TEXT("/Game/_Main/Environment/FarmProps/Stone_flat.Stone_flat"));

	Vat = FarmBuildingParts::MakePart(this, TEXT("Vat"), RootComponent, CrateMesh.Object, true);
	FarmBuildingParts::FitMesh(Vat, VatSize, FVector(0.0f, 0.0f, VatSize.Z * 0.5f));

	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float Y = Side == 0 ? -PostSpread : PostSpread;
		UStaticMeshComponent* Post = FarmBuildingParts::MakePart(this, *FString::Printf(TEXT("Post%d"), Side), RootComponent, PostMesh.Object, true);
		FarmBuildingParts::FitMesh(Post, PostSize, FVector(0.0f, Y, PostSize.Z * 0.5f));
		Frame.Add(Post);
	}

	// The beam runs along Y, from one upright's top to the other's.
	UStaticMeshComponent* Beam = FarmBuildingParts::MakePart(this, TEXT("Beam"), RootComponent, PlankMesh.Object, false);
	FarmBuildingParts::FitMesh(Beam, BeamSize, FVector(0.0f, 0.0f, PostSize.Z - BeamSize.Z * 0.5f), FQuat(FRotator(0.0f, 90.0f, 0.0f)));
	Frame.Add(Beam);

	Weight = FarmBuildingParts::MakePart(this, TEXT("Weight"), RootComponent, StoneMesh.Object, false);
	FarmBuildingParts::FitMesh(Weight, WeightSize, FVector(0.0f, 0.0f, VatSize.Z + WeightGap + WeightSize.Z * 0.5f));
	WeightRest = Weight->GetRelativeLocation();
}

float ACheesePress::GetWeightLift() const
{
	return Weight ? FMath::Max(0.0, Weight->GetRelativeLocation().Z - WeightRest.Z) : 0.0f;
}

void ACheesePress::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Weight) return;
	if (HasWork())
	{
		// Lift and drop: up slowly, down on the curds, once every 1/PressRate seconds.
		PressTime += DeltaSeconds * PressRate;
		const float Phase = FMath::Frac(PressTime);
		Weight->SetRelativeLocation(WeightRest + FVector(0.0f, 0.0f, PressTravel * FMath::Sin(PI * Phase)));
	}
	else if (PressTime != 0.0f)
	{
		PressTime = 0.0f;
		Weight->SetRelativeLocation(WeightRest);
	}
}

#undef LOCTEXT_NAMESPACE
