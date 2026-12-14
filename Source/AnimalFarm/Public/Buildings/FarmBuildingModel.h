#pragma once

#include "CoreMinimal.h"
#include "FarmBuildingModel.generated.h"

class AActor;
class UStaticMesh;
class UStaticMeshComponent;

// A finished model for a placed building or decoration: one or more meshes that share the
// same space (a barn and its doors, a windmill and its blades), so they stack with one transform.
USTRUCT()
struct ANIMALFARM_API FFarmBuildingModel
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Parts;

	// Where each part sits in the model's own space, before it is turned and scaled (zero, or
	// missing, for parts modelled in place). Lets a loose prop sit on a table or beside it.
	UPROPERTY()
	TArray<FVector> Offsets;

	FVector OffsetOf(int32 Index) const { return Offsets.IsValidIndex(Index) ? Offsets[Index] : FVector::ZeroVector; }

	// Turn about Z, so the model's front faces the camera.
	UPROPERTY()
	float Yaw = 0.0f;

	// How much of the footprint the model may cover (it keeps its proportions).
	UPROPERTY()
	float Fill = 0.92f;

	// The most it may be scaled up, for props already modelled at life size.
	UPROPERTY()
	float MaxScale = 100.0f;

	bool IsValid() const { return Parts.Num() > 0 && Parts[0] != nullptr; }
};

namespace FarmBuildingModels
{
	// The transform that turns the model by Yaw, scales it evenly to fit Footprint (world
	// units) times Fill, and stands it centred on the actor's origin.
	ANIMALFARM_API FTransform FitTransform(const FFarmBuildingModel& Model, const FVector2D& Footprint);

	// Puts the model on Actor in place of its placeholder meshes. The placeholders are hidden
	// and stop colliding; the model's parts block pawns and take the interact check, but not
	// the camera. Returns the new parts in the same order as Model.Parts.
	ANIMALFARM_API TArray<UStaticMeshComponent*> Dress(AActor* Actor, const FFarmBuildingModel& Model, const FVector2D& Footprint);
}
