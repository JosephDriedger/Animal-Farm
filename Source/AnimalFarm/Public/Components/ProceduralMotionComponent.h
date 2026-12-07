#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProceduralMotionComponent.generated.h"

class USceneComponent;

// Simple idle and move motion for a mesh with no skeleton (#22): a slow breathing bob when the
// owner stands still and a hop with a side-to-side waddle when it moves. It only moves the
// Target component, so it does not affect collision or movement.
//
// Animals use it on their placeholder body. Once an animal has a skeletal mesh with its own
// animation Blueprint, turn this off (bAnimate = false) or point Target at something else.
UCLASS(ClassGroup = (Farm), meta = (BlueprintSpawnableComponent))
class ANIMALFARM_API UProceduralMotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProceduralMotionComponent();

	// The component to move. Its transform when the target is set is the rest pose.
	UFUNCTION(BlueprintCallable, Category = "Motion")
	void SetTarget(USceneComponent* InTarget);

	UFUNCTION(BlueprintPure, Category = "Motion")
	USceneComponent* GetTarget() const { return Target; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	bool bAnimate = true;

	// Above this speed (cm/s) the owner counts as moving.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0"))
	float MoveThreshold = 5.0f;

	// Idle: how far the body rises and falls (cm) and how many breaths a second.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion|Idle", meta = (ClampMin = "0"))
	float BreathHeight = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion|Idle", meta = (ClampMin = "0"))
	float BreathRate = 0.4f;

	// Moving: hop height (cm), hops per metre travelled, and waddle roll (degrees).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion|Move", meta = (ClampMin = "0"))
	float HopHeight = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion|Move", meta = (ClampMin = "0"))
	float HopsPerMetre = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion|Move", meta = (ClampMin = "0"))
	float WaddleDegrees = 6.0f;

	// How quickly the motion blends between idle and moving (per second).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0"))
	float BlendRate = 6.0f;

	// 0 standing still, 1 fully moving. Exposed for tests and Blueprints.
	UFUNCTION(BlueprintPure, Category = "Motion")
	float GetMoveBlend() const { return MoveBlend; }

	// Steps the motion by DeltaTime at Speed (cm/s) and applies it. Tick calls this with the
	// owner's speed; tests call it directly.
	void StepMotion(float DeltaTime, float Speed);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Target;

	FVector RestLocation = FVector::ZeroVector;
	FRotator RestRotation = FRotator::ZeroRotator;
	float MoveBlend = 0.0f;
	float IdlePhase = 0.0f;
	float StridePhase = 0.0f;
};
