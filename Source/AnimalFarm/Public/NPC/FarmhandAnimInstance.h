#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "FarmhandAnimInstance.generated.h"

class UAnimSequenceBase;

// Animates a farmhand's Farmer mesh in code, with no animation Blueprint.
//
// The player's ABP_Farmer only reaches its full walk at 600 cm/s (the player's speed), so a
// farmhand walking at 220 got a mostly-idle blend and slid along the ground. This blends the
// Farmer pack's own idle and walk clips by whether the farmhand is moving, and plays the walk
// at the rate that keeps its feet planted at the farmhand's real speed. One-shot actions (the
// harvest grab) fade in on top and back out.
UCLASS(Transient, NotBlueprintable)
class ANIMALFARM_API UFarmhandAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

	friend struct FFarmhandAnimInstanceProxy;

public:
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> WalkAnimation;

	// How fast the walk clip's planted foot slides back at play rate 1, in cm/s. The walk is
	// played at Speed / WalkStrideSpeed so the feet keep pace with the ground.
	float WalkStrideSpeed = 137.0f;

	// Seconds to fade between idle and walk, and in and out of an action.
	float LocomotionBlendTime = 0.2f;
	float ActionBlendInTime = 0.1f;
	float ActionBlendOutTime = 0.15f;

	// Plays Clip once over the locomotion, Rate times faster than normal.
	void PlayAction(UAnimSequenceBase* Clip, float Rate = 1.0f);

	bool IsPlayingAction() const { return ActionAnimation != nullptr; }
	UAnimSequenceBase* GetActionAnimation() const { return ActionAnimation; }

	// 0 standing, 1 walking.
	float GetWalkWeight() const { return WalkWeight; }
	float GetWalkPlayRate() const { return WalkPlayRate; }

	// Advances the clips as if DeltaSeconds passed with the owner moving at Speed cm/s. The
	// animation update calls it with the owner's velocity; tests call it directly.
	void StepAnimation(float DeltaSeconds, float Speed);

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> ActionAnimation;

	float IdleTime = 0.0f;
	float WalkTime = 0.0f;
	float WalkWeight = 0.0f;
	float WalkPlayRate = 1.0f;
	float ActionTime = 0.0f;
	float ActionRate = 1.0f;
	float ActionWeight = 0.0f;
};
