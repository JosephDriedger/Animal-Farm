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
// It walks in a straight line (pen fences have no collision), like the animals do.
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

	void SetState(EFarmhandState NewState);
	void ReleaseTarget();
	bool IsCarrying() const;
	// Whether the animal or crop they claimed is still there to harvest, and where it is.
	bool IsTargetStillReady(const AFarmhandWorkstation& Station, FVector& OutLocation) const;
	void HarvestTarget(AFarmhandWorkstation& Station);
	bool TryDeliver();
	void WalkTo(const FVector& Location);
	float FlatDistanceTo(const FVector& Location) const;
	void PlayHarvestAnimation();
};
