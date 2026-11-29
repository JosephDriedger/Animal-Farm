#include "Components/ProceduralMotionComponent.h"

#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"

UProceduralMotionComponent::UProceduralMotionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UProceduralMotionComponent::SetTarget(USceneComponent* InTarget)
{
	if (Target) Target->SetRelativeLocationAndRotation(RestLocation, RestRotation);
	Target = InTarget;
	if (Target)
	{
		RestLocation = Target->GetRelativeLocation();
		RestRotation = Target->GetRelativeRotation();
	}
}

void UProceduralMotionComponent::BeginPlay()
{
	Super::BeginPlay();
	// Start each owner at a different point so a pen of animals doesn't breathe in step.
	IdlePhase = FMath::FRand();
	if (Target) SetTarget(Target);
}

void UProceduralMotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AActor* Owner = GetOwner();
	StepMotion(DeltaTime, Owner ? Owner->GetVelocity().Size2D() : 0.0f);
}

void UProceduralMotionComponent::StepMotion(float DeltaTime, float Speed)
{
	if (!Target) return;
	if (!bAnimate)
	{
		Target->SetRelativeLocationAndRotation(RestLocation, RestRotation);
		return;
	}

	const float Goal = Speed > MoveThreshold ? 1.0f : 0.0f;
	MoveBlend = FMath::FInterpConstantTo(MoveBlend, Goal, DeltaTime, BlendRate);
	IdlePhase = FMath::Fmod(IdlePhase + DeltaTime * BreathRate, 1.0f);
	// One hop per stride; strides follow distance, so faster animals hop faster.
	StridePhase = FMath::Fmod(StridePhase + Speed * DeltaTime * 0.01f * HopsPerMetre, 1.0f);

	const float Breath = (FMath::Sin(IdlePhase * UE_TWO_PI) * 0.5f + 0.5f) * BreathHeight;
	const float Hop = FMath::Abs(FMath::Sin(StridePhase * UE_PI)) * HopHeight;
	const float Roll = FMath::Sin(StridePhase * UE_TWO_PI) * WaddleDegrees;

	const float Rise = FMath::Lerp(Breath, Hop, MoveBlend);
	Target->SetRelativeLocationAndRotation(RestLocation + FVector(0.0f, 0.0f, Rise),
		RestRotation + FRotator(0.0f, 0.0f, Roll * MoveBlend));
}
