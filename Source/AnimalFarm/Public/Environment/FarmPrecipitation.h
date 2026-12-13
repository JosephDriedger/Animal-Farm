#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FarmPrecipitation.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;

UENUM()
enum class EFarmPrecipitationKind : uint8
{
	None,
	Rain,
	Storm,
	Snow
};

// Rain or snow falling around the camera: thin streaks or flakes on one instanced mesh, kept in a
// box over the camera's view and moved down each frame, wrapping back to the top. Spawned and
// driven by the weather subsystem; it draws nothing when the kind is None.
UCLASS(NotPlaceable, Transient)
class ANIMALFARM_API AFarmPrecipitation : public AActor
{
	GENERATED_BODY()

public:
	AFarmPrecipitation();

	void SetKind(EFarmPrecipitationKind NewKind);
	EFarmPrecipitationKind GetKind() const { return Kind; }
	int32 GetDropCount() const;

	// How grey the day is, 0 to 1: dims, cools and desaturates the whole view. A post-process
	// rather than only dimmer lights, which auto exposure would brighten straight back.
	void SetOvercast(float Amount, float Flash);

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Drops;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPostProcessComponent> Grade;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	EFarmPrecipitationKind Kind = EFarmPrecipitationKind::None;
	// Each drop's place in the box (0-1 on each axis) and its own sway phase.
	TArray<FVector> Places;
	TArray<float> Phases;
	float Time = 0.0f;

	void Rebuild();
	void UpdateDrops(float DeltaTime);
	// Where the box goes: around the point the camera looks at.
	bool FindCentre(FVector& Centre, FRotator& View) const;
};
