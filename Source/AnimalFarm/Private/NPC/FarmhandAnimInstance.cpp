#include "NPC/FarmhandAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "NPC/Farmhand.h"

namespace FarmhandAnim
{
	// Below this the farmhand counts as standing (cm/s).
	constexpr float MovingSpeed = 10.0f;
	// Keeps a very slow or very fast walk from looking broken.
	constexpr float MinWalkRate = 0.5f;
	constexpr float MaxWalkRate = 3.0f;

	float Wrap(float Time, const UAnimSequenceBase* Clip)
	{
		const float Length = Clip ? Clip->GetPlayLength() : 0.0f;
		return Length > 0.0f ? FMath::Fmod(Time, Length) : 0.0f;
	}
}

// Evaluates the pose on the animation worker thread from a copy of the instance's state.
struct FFarmhandAnimInstanceProxy : public FAnimInstanceProxy
{
	explicit FFarmhandAnimInstanceProxy(UAnimInstance* InInstance) : FAnimInstanceProxy(InInstance) {}

	virtual void PreUpdate(UAnimInstance* InInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InInstance, DeltaSeconds);
		const UFarmhandAnimInstance* Instance = CastChecked<UFarmhandAnimInstance>(InInstance);
		Idle = Instance->IdleAnimation;
		Walk = Instance->WalkAnimation;
		Action = Instance->ActionAnimation;
		IdleTime = Instance->IdleTime;
		WalkTime = Instance->WalkTime;
		WalkWeight = Instance->WalkWeight;
		ActionTime = Instance->ActionTime;
		ActionWeight = Instance->ActionWeight;
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		if (!Idle && !Walk && !Action) return false;

		FPoseContext Base(this);
		const UAnimSequenceBase* Primary = Walk && (WalkWeight >= 1.0f || !Idle) ? Walk.Get() : Idle.Get();
		const float PrimaryTime = Primary == Walk ? WalkTime : IdleTime;
		if (Primary && Walk && Idle && WalkWeight > 0.0f && WalkWeight < 1.0f)
		{
			FPoseContext WalkPose(this);
			FPoseContext IdlePose(this);
			Sample(Walk, WalkTime, WalkPose);
			Sample(Idle, IdleTime, IdlePose);
			FAnimationPoseData WalkData(WalkPose);
			FAnimationPoseData IdleData(IdlePose);
			FAnimationPoseData BaseData(Base);
			FAnimationRuntime::BlendTwoPosesTogether(WalkData, IdleData, WalkWeight, BaseData);
		}
		else if (Primary)
		{
			Sample(Primary, PrimaryTime, Base);
		}

		if (Action && ActionWeight > 0.0f)
		{
			FPoseContext ActionPose(this);
			Sample(Action, ActionTime, ActionPose);
			FAnimationPoseData ActionData(ActionPose);
			FAnimationPoseData BaseData(Base);
			FAnimationPoseData OutData(Output);
			FAnimationRuntime::BlendTwoPosesTogether(ActionData, BaseData, ActionWeight, OutData);
		}
		else
		{
			Output.Pose.CopyBonesFrom(Base.Pose);
			Output.Curve.CopyFrom(Base.Curve);
		}
		return true;
	}

private:
	TObjectPtr<const UAnimSequenceBase> Idle;
	TObjectPtr<const UAnimSequenceBase> Walk;
	TObjectPtr<const UAnimSequenceBase> Action;
	float IdleTime = 0.0f;
	float WalkTime = 0.0f;
	float WalkWeight = 0.0f;
	float ActionTime = 0.0f;
	float ActionWeight = 0.0f;

	static void Sample(const UAnimSequenceBase* Clip, float Time, FPoseContext& Into)
	{
		FAnimationPoseData Data(Into);
		Clip->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(Time), false, {}, true));
	}
};

FAnimInstanceProxy* UFarmhandAnimInstance::CreateAnimInstanceProxy()
{
	return new FFarmhandAnimInstanceProxy(this);
}

void UFarmhandAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	if (const AFarmhand* Farmhand = Cast<AFarmhand>(GetOwningActor()))
	{
		IdleAnimation = Farmhand->IdleAnimation;
		WalkAnimation = Farmhand->WalkAnimation;
		if (Farmhand->WalkStrideSpeed > 0.0f) WalkStrideSpeed = Farmhand->WalkStrideSpeed;
	}
}

void UFarmhandAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const AActor* Owner = GetOwningActor();
	StepAnimation(DeltaSeconds, Owner ? static_cast<float>(Owner->GetVelocity().Size2D()) : 0.0f);
}

void UFarmhandAnimInstance::PlayAction(UAnimSequenceBase* Clip, float Rate)
{
	if (!Clip || Clip->GetPlayLength() <= 0.0f) return;
	ActionAnimation = Clip;
	ActionRate = FMath::Max(Rate, 0.01f);
	ActionTime = 0.0f;
	ActionWeight = 0.0f;
}

void UFarmhandAnimInstance::StepAnimation(float DeltaSeconds, float Speed)
{
	const bool bMoving = Speed > FarmhandAnim::MovingSpeed;

	// Fade between standing and walking.
	const float FadeRate = LocomotionBlendTime > 0.0f ? 1.0f / LocomotionBlendTime : 1000.0f;
	WalkWeight = FMath::FInterpConstantTo(WalkWeight, bMoving ? 1.0f : 0.0f, DeltaSeconds, FadeRate);

	// Keep the last rate while stopping so the stride doesn't snap.
	if (bMoving && WalkStrideSpeed > 0.0f)
	{
		WalkPlayRate = FMath::Clamp(Speed / WalkStrideSpeed, FarmhandAnim::MinWalkRate, FarmhandAnim::MaxWalkRate);
	}
	WalkTime = FarmhandAnim::Wrap(WalkTime + DeltaSeconds * WalkPlayRate, WalkAnimation);
	IdleTime = FarmhandAnim::Wrap(IdleTime + DeltaSeconds, IdleAnimation);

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
