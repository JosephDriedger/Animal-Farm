#include "Character/FarmerAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "Character/PlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NPC/Farmhand.h"

namespace FarmerAnim
{
	// Below this they count as standing (cm/s).
	constexpr float MovingSpeed = 10.0f;
	// Keeps a very slow or very fast stride from looking broken.
	constexpr float MinRate = 0.5f;
	constexpr float MaxRate = 3.0f;

	float Length(const UAnimSequenceBase* Clip) { return Clip ? Clip->GetPlayLength() : 0.0f; }

	float Wrap(float Time, const UAnimSequenceBase* Clip)
	{
		const float ClipLength = Length(Clip);
		return ClipLength > 0.0f ? FMath::Fmod(Time, ClipLength) : 0.0f;
	}
}

// Evaluates the pose on the animation worker thread from a copy of the instance's state.
struct FFarmerAnimInstanceProxy : public FAnimInstanceProxy
{
	explicit FFarmerAnimInstanceProxy(UAnimInstance* InInstance) : FAnimInstanceProxy(InInstance) {}

	virtual void PreUpdate(UAnimInstance* InInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InInstance, DeltaSeconds);
		const UFarmerAnimInstance* Instance = CastChecked<UFarmerAnimInstance>(InInstance);
		Idle = Instance->IdleAnimation;
		Walk = Instance->WalkAnimation;
		Run = Instance->RunAnimation;
		Fall = Instance->FallAnimation;
		Action = Instance->ActionAnimation;
		IdleTime = Instance->IdleTime;
		FallTime = Instance->FallTime;
		StridePhase = Instance->StridePhase;
		MoveWeight = Instance->MoveWeight;
		RunWeight = Instance->RunWeight;
		FallWeight = Instance->FallWeight;
		ActionTime = Instance->ActionTime;
		ActionWeight = Instance->ActionWeight;
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		if (!Idle && !Walk && !Action) return false;

		// Each layer covers the ones before it, so the walk's weight makes up for the run on top:
		// in the end the run has MoveWeight * RunWeight and the walk the rest of MoveWeight.
		const float RunShare = Run ? MoveWeight * RunWeight : 0.0f;
		const float WalkShare = RunShare < 1.0f ? (MoveWeight - RunShare) / (1.0f - RunShare) : 0.0f;
		Output.ResetToRefPose();
		Layer(Output, Idle, IdleTime, 1.0f);
		Layer(Output, Walk, StridePhase * FarmerAnim::Length(Walk), Idle ? WalkShare : 1.0f);
		Layer(Output, Run, StridePhase * FarmerAnim::Length(Run), RunShare);
		Layer(Output, Fall, FallTime, FallWeight);
		Layer(Output, Action, ActionTime, ActionWeight);
		return true;
	}

private:
	TObjectPtr<const UAnimSequenceBase> Idle;
	TObjectPtr<const UAnimSequenceBase> Walk;
	TObjectPtr<const UAnimSequenceBase> Run;
	TObjectPtr<const UAnimSequenceBase> Fall;
	TObjectPtr<const UAnimSequenceBase> Action;
	float IdleTime = 0.0f;
	float FallTime = 0.0f;
	float StridePhase = 0.0f;
	float MoveWeight = 0.0f;
	float RunWeight = 0.0f;
	float FallWeight = 0.0f;
	float ActionTime = 0.0f;
	float ActionWeight = 0.0f;

	static void Sample(const UAnimSequenceBase* Clip, float Time, FPoseContext& Into)
	{
		FAnimationPoseData Data(Into);
		Clip->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(Time), false, {}, true));
	}

	// Blends Clip over the pose so far.
	void Layer(FPoseContext& Pose, const UAnimSequenceBase* Clip, float Time, float Weight)
	{
		if (!Clip || Weight <= 0.0f) return;
		if (Weight >= 1.0f)
		{
			Sample(Clip, Time, Pose);
			return;
		}
		FPoseContext Below(this);
		Below.Pose.CopyBonesFrom(Pose.Pose);
		Below.Curve.CopyFrom(Pose.Curve);
		FPoseContext Above(this);
		Sample(Clip, Time, Above);
		FAnimationPoseData AboveData(Above);
		FAnimationPoseData BelowData(Below);
		FAnimationPoseData OutData(Pose);
		FAnimationRuntime::BlendTwoPosesTogether(AboveData, BelowData, Weight, OutData);
	}
};

FAnimInstanceProxy* UFarmerAnimInstance::CreateAnimInstanceProxy()
{
	return new FFarmerAnimInstanceProxy(this);
}

void UFarmerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	if (const AFarmhand* Farmhand = Cast<AFarmhand>(GetOwningActor()))
	{
		IdleAnimation = Farmhand->IdleAnimation;
		WalkAnimation = Farmhand->WalkAnimation;
		if (Farmhand->WalkStrideSpeed > 0.0f) WalkStrideSpeed = Farmhand->WalkStrideSpeed;
	}
	else if (const APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningActor()))
	{
		IdleAnimation = Player->IdleAnimation;
		WalkAnimation = Player->WalkAnimation;
		RunAnimation = Player->RunAnimation;
		FallAnimation = Player->FallAnimation;
	}
}

void UFarmerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const AActor* Owner = GetOwningActor();
	const ACharacter* Character = Cast<ACharacter>(Owner);
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	StepAnimation(DeltaSeconds, Owner ? static_cast<float>(Owner->GetVelocity().Size2D()) : 0.0f,
		Movement && Movement->IsFalling());
}

void UFarmerAnimInstance::PlayAction(UAnimSequenceBase* Clip, float Rate)
{
	if (!Clip || Clip->GetPlayLength() <= 0.0f) return;
	ActionAnimation = Clip;
	ActionRate = FMath::Max(Rate, 0.01f);
	ActionTime = 0.0f;
	ActionWeight = 0.0f;
}

void UFarmerAnimInstance::StepAnimation(float DeltaSeconds, float Speed, bool bFalling)
{
	const bool bMoving = Speed > FarmerAnim::MovingSpeed;
	const bool bRunning = RunAnimation && Speed >= RunAtSpeed;

	// Fade between standing, walking, running and falling.
	const float FadeRate = LocomotionBlendTime > 0.0f ? 1.0f / LocomotionBlendTime : 1000.0f;
	const bool bWasStanding = MoveWeight <= 0.0f;
	MoveWeight = FMath::FInterpConstantTo(MoveWeight, bMoving ? 1.0f : 0.0f, DeltaSeconds, FadeRate);
	FallWeight = FMath::FInterpConstantTo(FallWeight, bFalling && FallAnimation ? 1.0f : 0.0f, DeltaSeconds, FadeRate);

	// Keep the last rates and gait while stopping so the stride doesn't snap.
	if (bMoving)
	{
		RunWeight = bWasStanding ? (bRunning ? 1.0f : 0.0f)
			: FMath::FInterpConstantTo(RunWeight, bRunning ? 1.0f : 0.0f, DeltaSeconds, FadeRate);
		if (WalkStrideSpeed > 0.0f) WalkPlayRate = FMath::Clamp(Speed / WalkStrideSpeed, FarmerAnim::MinRate, FarmerAnim::MaxRate);
		if (RunStrideSpeed > 0.0f) RunPlayRate = FMath::Clamp(Speed / RunStrideSpeed, FarmerAnim::MinRate, FarmerAnim::MaxRate);
	}
	const float WalkLength = FarmerAnim::Length(WalkAnimation);
	const float RunLength = FarmerAnim::Length(RunAnimation);
	const float WalkStrides = WalkLength > 0.0f ? WalkPlayRate / WalkLength : 0.0f;
	const float RunStrides = RunLength > 0.0f ? RunPlayRate / RunLength : WalkStrides;
	StridePhase = FMath::Frac(StridePhase + DeltaSeconds * FMath::Lerp(WalkStrides, RunStrides, RunWeight));
	IdleTime = FarmerAnim::Wrap(IdleTime + DeltaSeconds, IdleAnimation);
	FallTime = FarmerAnim::Wrap(FallTime + DeltaSeconds, FallAnimation);

	if (ActionAnimation)
	{
		ActionTime += DeltaSeconds * ActionRate;
		const float Length = ActionAnimation->GetPlayLength();
		if (ActionTime >= Length)
		{
			ActionAnimation = nullptr;
			ActionTime = 0.0f;
			ActionWeight = 0.0f;
		}
		else
		{
			// Blend times are in real seconds, so scale them to clip time.
			const float In = ActionBlendInTime * ActionRate;
			const float Out = ActionBlendOutTime * ActionRate;
			const float FadeIn = In > 0.0f ? ActionTime / In : 1.0f;
			const float FadeOut = Out > 0.0f ? (Length - ActionTime) / Out : 1.0f;
			ActionWeight = FMath::Clamp(FMath::Min(FadeIn, FadeOut), 0.0f, 1.0f);
		}
	}
}
