#pragma once

#include "CoreMinimal.h"
#include "Character/BaseCharacter.h"
#include "Farmhand.generated.h"

class AFarmhandWorkstation;
class ATileGrid;
class UAnimSequenceBase;
class UInventoryComponent;

// What a farmhand is doing right now (#20).
UENUM(BlueprintType)
enum class EFarmhandState : uint8
{
	// At the workstation, waiting for something to be ready.
	Idle,
	// Walking to a ready animal or crop.
	GoingToHarvest,
	// Picking it up (the grab animation plays).
	Harvesting,
	// Carrying the harvest back.
	Returning,
	// Back at the workstation but its storage is full, so still holding the harvest.
	WaitingForSpace
};

// A farmhand NPC (#20). Spawned by an AFarmhandWorkstation. It walks to whatever is ready on
// the plots next to its workstation (animal products first, then ripe crops), harvests it,
// and carries the harvest back into the workstation's storage for the player to collect.
//
// An AI controller walks them along the navmesh (UFarmNavigationSubsystem builds one over the
// farm at runtime), so they path around buildings. Where there is no navmesh, as in tests,
// they walk in a straight line.
UCLASS()
class ANIMALFARM_API AFarmhand : public ABaseCharacter
{
	GENERATED_BODY()

public:
	AFarmhand();

	virtual void Tick(float DeltaTime) override;

	// The workstation this farmhand works for. Set by the workstation when it spawns them.
	void SetWorkstation(AFarmhandWorkstation* InWorkstation);

	UFUNCTION(BlueprintPure, Category = "Farmhand")
	AFarmhandWorkstation* GetWorkstation() const { return Workstation.Get(); }

	UFUNCTION(BlueprintPure, Category = "Farmhand")
	EFarmhandState GetState() const { return State; }

	// The animal they are walking to or harvesting, if anything.
	UFUNCTION(BlueprintPure, Category = "Farmhand")
	AActor* GetTarget() const { return Target.Get(); }

	// Whether they are going for a crop rather than an animal, and which tile it grows on.
	bool HasCropTarget() const { return CropGrid.IsValid(); }
	FIntPoint GetCropCell() const { return CropCell; }

	// Runs the work for DeltaTime seconds: picks targets, harvests and delivers. Tick calls it;
	// tests call it directly. Moving is left to the character movement, so tests place the
	// farmhand instead.
	void StepWork(float DeltaTime);

	// What they are holding on the way back.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInventoryComponent> Carried;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand", meta = (ClampMin = "10"))
	float WalkSpeed = 220.0f;

	// How close they get to a target, measured flat, before harvesting it.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand", meta = (ClampMin = "10"))
	float HarvestReach = 110.0f;

	// How close to the workstation counts as back.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand", meta = (ClampMin = "10"))
	float DeliverReach = 150.0f;

	// Seconds spent picking something up.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand", meta = (ClampMin = "0"))
	float HarvestTime = 1.0f;

	// Seconds between looks for work while idle or waiting for space.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand", meta = (ClampMin = "0.05"))
	float LookInterval = 1.0f;

	// Gives up on a target they can't reach in this many seconds (it might be boxed in).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand", meta = (ClampMin = "1"))
	float GiveUpTime = 20.0f;

	// Played once when they harvest.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand|Animation")
	TObjectPtr<UAnimSequenceBase> HarvestAnimation;

	// Looped while standing and while walking (UFarmerAnimInstance blends them).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand|Animation")
	TObjectPtr<UAnimSequenceBase> WalkAnimation;

	// How fast WalkAnimation's planted foot moves at play rate 1 (cm/s). The walk plays at
	// WalkSpeed / WalkStrideSpeed so the feet don't slide. 125 is Anim_Walk's 136
	// at the mesh's 0.92 scale.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Farmhand|Animation", meta = (ClampMin = "10", Units = "cm/s"))
	float WalkStrideSpeed = 125.0f;

	// Whether their current walk follows a navmesh path (false: a straight line, or standing).
	UFUNCTION(BlueprintPure, Category = "Farmhand")
	bool IsFollowingPath() const;

protected:
	virtual void BeginPlay() override;

private:
	TWeakObjectPtr<AFarmhandWorkstation> Workstation;
	TWeakObjectPtr<AActor> Target;
	TWeakObjectPtr<ATileGrid> CropGrid;
	FIntPoint CropCell = FIntPoint::ZeroValue;
	EFarmhandState State = EFarmhandState::Idle;
	float StateTime = 0.0f;
	float LookCooldown = 0.0f;

	// The navmesh move in progress, if any.
	FVector MoveGoal = FVector::ZeroVector;
	bool bHasMoveGoal = false;
	// When pathing last failed (no navmesh yet, or no route). Retried after PathRetryDelay.
	double PathFailedTime = -1.0;

	void SetState(EFarmhandState NewState);
	void ReleaseTarget();
	bool IsCarrying() const;
	// Whether the animal or crop they claimed is still there to harvest, and where it is.
	bool IsTargetStillReady(const AFarmhandWorkstation& Station, FVector& OutLocation) const;
	void HarvestTarget(AFarmhandWorkstation& Station);
	bool TryDeliver();
	// Walks toward Location, along the navmesh when there is one. Reach: how close is close
	// enough, so the path ends before the target instead of pushing into it.
	void WalkTo(const FVector& Location, float Reach);
	void StopWalking();
	float FlatDistanceTo(const FVector& Location) const;
	void PlayHarvestAnimation();
};
