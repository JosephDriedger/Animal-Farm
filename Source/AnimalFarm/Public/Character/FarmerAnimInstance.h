#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "FarmerAnimInstance.generated.h"

class UAnimSequenceBase;

// Animates the player and the farmhands in code, with no animation Blueprint.
//
// It blends between standing, walking and running by the owner's speed, and plays the walk and
// the run at the rate that keeps their feet planted at that speed. A held pose covers being in
// the air, and one-shot actions (hoeing, planting, picking) fade in on top and back out.
//
// The clips come from the owner (AFarmhand or APlayerCharacter). Run and fall are optional.
UCLASS(Transient, NotBlueprintable)
class ANIMALFARM_API UFarmerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

	friend struct FFarmerAnimInstanceProxy;

public:
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> WalkAnimation;

	// Used from RunAtSpeed up. Without it they walk at any speed. The walk and the run must start
	// on the same foot, because they blend in step.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> RunAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> FallAnimation;

	// How fast each clip's planted foot slides back at play rate 1, in cm/s. The clip plays at
	// Speed / StrideSpeed so the feet keep pace with the ground.
	float WalkStrideSpeed = 136.0f;
	float RunStrideSpeed = 304.0f;

	// The speed where walking turns into running (cm/s).
	float RunAtSpeed = 300.0f;

	// Seconds to fade between standing, walking, running and falling, and in and out of an action.
	float LocomotionBlendTime = 0.2f;
	float ActionBlendInTime = 0.1f;
	float ActionBlendOutTime = 0.15f;

	// Plays Clip once over the locomotion, Rate times faster than normal.
	void PlayAction(UAnimSequenceBase* Clip, float Rate = 1.0f);

	bool IsPlayingAction() const { return ActionAnimation != nullptr; }
	UAnimSequenceBase* GetActionAnimation() const { return ActionAnimation; }

	// 0 standing, 1 moving.
	float GetMoveWeight() const { return MoveWeight; }
	// Of the movement: 0 walking, 1 running.
	float GetRunWeight() const { return RunWeight; }
	// 0 on the ground, 1 in the air.
	float GetFallWeight() const { return FallWeight; }
	float GetWalkPlayRate() const { return WalkPlayRate; }
	float GetRunPlayRate() const { return RunPlayRate; }

	// Advances the clips as if DeltaSeconds passed with the owner moving at Speed cm/s. The
	// animation update calls it with the owner's movement; tests call it directly.
	void StepAnimation(float DeltaSeconds, float Speed, bool bFalling = false);

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> ActionAnimation;

	float IdleTime = 0.0f;
	float FallTime = 0.0f;
	// How far through a stride they are, 0 to 1. Walk and run share it so they blend in step.
	float StridePhase = 0.0f;
	float MoveWeight = 0.0f;
	float RunWeight = 0.0f;
	float FallWeight = 0.0f;
	float WalkPlayRate = 1.0f;
	float RunPlayRate = 1.0f;
	float ActionTime = 0.0f;
	float ActionRate = 1.0f;
	float ActionWeight = 0.0f;
};
