#include "Buildings/FarmBuildingModel.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

FTransform FarmBuildingModels::FitTransform(const FFarmBuildingModel& Model, const FVector2D& Footprint)
{
	FBox Bounds(ForceInit);
	for (int32 Index = 0; Index < Model.Parts.Num(); ++Index)
	{
		if (const UStaticMesh* Part = Model.Parts[Index]) Bounds += Part->GetBoundingBox().ShiftBy(Model.OffsetOf(Index));
	}
	if (!Bounds.IsValid) return FTransform::Identity;

	// The model's size once turned, so a long barn turned sideways fits the right way round.
	const FQuat Turn(FRotator(0.0f, Model.Yaw, 0.0f));
	const FBox Turned = Bounds.TransformBy(FTransform(Turn));
	const FVector Size = Turned.GetSize();
	const float Scale = FMath::Min3<float>(Model.MaxScale, Footprint.X * Model.Fill / FMath::Max(Size.X, 1.0), Footprint.Y * Model.Fill / FMath::Max(Size.Y, 1.0));

	// Centred over the origin on the ground, lowest point on it.
	const FVector Middle = Turned.GetCenter();
	const FVector Offset(-Middle.X * Scale, -Middle.Y * Scale, -Turned.Min.Z * Scale);
	return FTransform(Turn, Offset, FVector(Scale));
}

TArray<UStaticMeshComponent*> FarmBuildingModels::Dress(AActor* Actor, const FFarmBuildingModel& Model, const FVector2D& Footprint)
{
	TArray<UStaticMeshComponent*> Made;
	if (!Actor || !Model.IsValid() || !Actor->GetRootComponent()) return Made;

	TArray<UStaticMeshComponent*> Placeholders;
	Actor->GetComponents<UStaticMeshComponent>(Placeholders);
	for (UStaticMeshComponent* Placeholder : Placeholders)
	{
		Placeholder->SetVisibility(false);
		Placeholder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Placeholder->SetCanEverAffectNavigation(false);
	}

	const FTransform Fit = FitTransform(Model, Footprint);
	for (int32 Index = 0; Index < Model.Parts.Num(); ++Index)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Actor, *FString::Printf(TEXT("ModelPart%d"), Index));
		Part->SetStaticMesh(Model.Parts[Index]);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(Actor->GetRootComponent());
		Part->SetRelativeTransform(FTransform(Model.OffsetOf(Index)) * Fit);
		Part->SetCollisionObjectType(ECC_WorldStatic);
		Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Part->SetCollisionResponseToAllChannels(ECR_Block);
		Part->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Part->CanCharacterStepUpOn = ECB_No;
		Part->RegisterComponent();
		Actor->AddInstanceComponent(Part);
		Made.Add(Part);
	}
	return Made;
}
