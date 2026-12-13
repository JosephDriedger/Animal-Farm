#include "NPC/Farmhand.h"

#include "AIController.h"
#include "Animals/AnimalPen.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Navigation/PathFollowingComponent.h"
#include "NPC/FarmhandAnimInstance.h"
#include "VFX/FarmEffectsSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StorageComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interactable/FarmHarvestable.h"
#include "NPC/FarmhandWorkstation.h"
#include "Tilemap/TileGrid.h"
#include "UObject/ConstructorHelpers.h"

AFarmhand::AFarmhand()
{
	PrimaryActorTick.bCanEverTick = true;
	// The AI controller follows navmesh paths. Without one (or a navmesh), movement input
	// still drives the character in a straight line.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(35.0f, 88.0f);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	// No controller: movement input still drives the character.
	Movement->bRunPhysicsWithNoController = true;
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	Movement->MaxWalkSpeed = WalkSpeed;

	Carried = CreateDefaultSubobject<UInventoryComponent>(TEXT("Carried"));

	// The same cubic Farmer as the player and the shopkeeper (Fab "Animated Farmer", Fab
	// Standard License), bare-headed so farmhands read apart from them. UFarmhandAnimInstance
	// plays the pack's own idle and walk, matched to their speed (see FarmhandAnimInstance.h).
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> FarmerMesh(TEXT("/Game/_Main/Character/Farmer/SKM_Farmer_male.SKM_Farmer_male"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> GrabAnim(TEXT("/Game/_Main/Character/Farmer/Animations/anim_Farmer_grab_low.anim_Farmer_grab_low"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> IdleAnim(TEXT("/Game/_Main/Character/Farmer/Animations/anim_Farmer_idle_basic_01.anim_Farmer_idle_basic_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> WalkAnim(TEXT("/Game/_Main/Character/Farmer/Animations/anim_Farmer_walk.anim_Farmer_walk"));
	if (FarmerMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(FarmerMesh.Object);
		GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -88.0f), FRotator(0.0f, -90.0f, 0.0f));
		GetMesh()->SetRelativeScale3D(FVector(0.92f));
	}
	GetMesh()->SetAnimInstanceClass(UFarmhandAnimInstance::StaticClass());
	if (GrabAnim.Succeeded()) HarvestAnimation = GrabAnim.Object;
	if (IdleAnim.Succeeded()) IdleAnimation = IdleAnim.Object;
	if (WalkAnim.Succeeded()) WalkAnimation = WalkAnim.Object;
}

void AFarmhand::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AFarmhand::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	StepWork(DeltaTime);
}

void AFarmhand::SetWorkstation(AFarmhandWorkstation* InWorkstation)
{
	ReleaseTarget();
	Workstation = InWorkstation;
	SetState(EFarmhandState::Idle);
}

void AFarmhand::SetState(EFarmhandState NewState)
{
	State = NewState;
	StateTime = 0.0f;
}

void AFarmhand::ReleaseTarget()
{
	if (AFarmhandWorkstation* Station = Workstation.Get()) Station->ReleaseWork(this);
	Target.Reset();
	CropGrid.Reset();
}

bool AFarmhand::IsTargetStillReady(const AFarmhandWorkstation& Station, FVector& OutLocation) const
{
	if (ATileGrid* Grid = CropGrid.Get())
	{
		OutLocation = Grid->GridToWorldPosition(CropCell);
		return Grid->IsCropRipe(CropCell) && Station.IsCropNextTo(Grid, CropCell);
	}
	AActor* Goal = Target.Get();
	if (!Goal) return false;
	OutLocation = Goal->GetActorLocation();
	return IFarmHarvestable::Execute_IsReadyToHarvest(Goal)
		&& Station.IsNextTo(IFarmHarvestable::Execute_GetHarvestPlot(Goal));
}

void AFarmhand::HarvestTarget(AFarmhandWorkstation& Station)
{
	if (ATileGrid* Grid = CropGrid.Get())
	{
		// Leave the crop in the ground if their hands are full.
		UItemDataAsset* Crop = Station.FindCropItem(Grid, CropCell);
		if (Crop && Carried && Grid->IsCropRipe(CropCell) && Carried->GetAddableQuantity(Crop) >= 1
			&& Grid->HarvestAt(CropCell) != NoPlant)
		{
			Carried->AddItems(Crop, 1);
			UFarmEffectsSubsystem::PlayAtLocation(this, EFarmEffect::Harvest, Grid->GridToWorldPosition(CropCell));
		}
		return;
	}
	AActor* Goal = Target.Get();
	if (Goal && IFarmHarvestable::Execute_IsReadyToHarvest(Goal) && IFarmHarvestable::Execute_HarvestInto(Goal, Carried))
	{
		UFarmEffectsSubsystem::PlayAtLocation(this, EFarmEffect::Harvest, Goal->GetActorLocation());
	}
}

bool AFarmhand::IsCarrying() const
{
	if (!Carried) return false;
	for (const FInventoryStack& Stack : Carried->GetSlots())
	{
		if (Stack.Item && Stack.Quantity > 0) return true;
	}
	return false;
}

float AFarmhand::FlatDistanceTo(const FVector& Location) const
{
	return FVector::Dist2D(GetActorLocation(), Location);
}

namespace FarmhandMove
{
	// A target that moves less than this (a sheep shuffling in its pen) keeps the current path.
	constexpr float RepathDistance = 50.0f;
	// Seconds before pathing is tried again after it failed (the navmesh may still be building).
	constexpr double PathRetryDelay = 1.0;
}

bool AFarmhand::IsFollowingPath() const
{
	const AAIController* AI = Cast<AAIController>(GetController());
	return bHasMoveGoal && AI && AI->GetMoveStatus() == EPathFollowingStatus::Moving;
}

void AFarmhand::WalkTo(const FVector& Goal, float GoalReach)
{
	// A pen fence between here and the goal: go round by the gate.
	const AAnimalPen* Pen = AAnimalPen::FindPenAt(GetWorld(), Goal);
	if (!Pen) Pen = AAnimalPen::FindPenAt(GetWorld(), GetActorLocation());
	const FVector Location = Pen ? Pen->GetRouteWaypoint(GetActorLocation(), Goal) : Goal;
	const float Reach = Location.Equals(Goal) ? GoalReach : 40.0f;

	AAIController* AI = Cast<AAIController>(GetController());
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (AI && (PathFailedTime < 0.0 || Now - PathFailedTime >= FarmhandMove::PathRetryDelay))
	{
		const bool bSameGoal = bHasMoveGoal && FVector::DistSquared2D(MoveGoal, Location) <= FMath::Square(FarmhandMove::RepathDistance);
		if (bSameGoal && AI->GetMoveStatus() != EPathFollowingStatus::Idle) return;

		// End the path a little inside Reach so the arrival check in StepWork passes.
		const EPathFollowingRequestResult::Type Result = AI->MoveToLocation(Location, FMath::Max(Reach * 0.6f, 10.0f),
			/*bStopOnOverlap*/ false, /*bUsePathfinding*/ true, /*bProjectDestinationToNavigation*/ true,
			/*bCanStrafe*/ false, /*FilterClass*/ nullptr, /*bAllowPartialPath*/ true);
		if (Result == EPathFollowingRequestResult::RequestSuccessful)
		{
			MoveGoal = Location;
			bHasMoveGoal = true;
			PathFailedTime = -1.0;
			return;
		}
		bHasMoveGoal = false;
		if (Result == EPathFollowingRequestResult::Failed) PathFailedTime = Now;
	}

	// No navmesh, no route yet, or already at the path's end: head straight for it.
	const FVector Direction = FVector(Location.X - GetActorLocation().X, Location.Y - GetActorLocation().Y, 0.0f);
	if (!Direction.IsNearlyZero()) AddMovementInput(Direction.GetSafeNormal());
}

void AFarmhand::StopWalking()
{
	if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
	bHasMoveGoal = false;
	GetCharacterMovement()->StopMovementImmediately();
}

bool AFarmhand::TryDeliver()
{
	AFarmhandWorkstation* Station = Workstation.Get();
	if (!Station || !Station->Storage || !Carried) return false;
	const TArray<FInventoryStack> Slots = Carried->GetSlots();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (Slots[Index].Item && Slots[Index].Quantity > 0) Carried->TransferTo(Station->Storage.Get(), Index, Slots[Index].Quantity);
	}
	return !IsCarrying();
}

void AFarmhand::PlayHarvestAnimation()
{
	UAnimInstance* Anim = HarvestAnimation && GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim) return;
	const float Rate = HarvestTime > 0.0f ? FMath::Max(HarvestAnimation->GetPlayLength() / HarvestTime, 0.5f) : 1.0f;
	if (UFarmhandAnimInstance* FarmhandAnim = Cast<UFarmhandAnimInstance>(Anim))
	{
		FarmhandAnim->PlayAction(HarvestAnimation, Rate);
		return;
	}
	// A Blueprint with an animation Blueprint of its own: play it on that Blueprint's slot.
	Anim->PlaySlotAnimationAsDynamicMontage(HarvestAnimation, TEXT("DefaultSlot"), 0.1f, 0.15f, Rate);
}

void AFarmhand::StepWork(float DeltaTime)
{
	StateTime += DeltaTime;
	AFarmhandWorkstation* Station = Workstation.Get();
	if (!Station)
	{
		Target.Reset();
		SetState(EFarmhandState::Idle);
		return;
	}

	switch (State)
	{
	case EFarmhandState::Idle:
	{
		// Stand by the workstation; look for work every LookInterval.
		if (FlatDistanceTo(Station->GetDropOffLocation()) > DeliverReach) WalkTo(Station->GetDropOffLocation(), DeliverReach);
		LookCooldown -= DeltaTime;
		if (LookCooldown > 0.0f) break;
		LookCooldown = LookInterval;
		// Animals first: their product waits a whole day, crops are quick to regrow.
		if (AActor* Work = Station->ClaimWork(this))
		{
			Target = Work;
			SetState(EFarmhandState::GoingToHarvest);
			break;
		}
		ATileGrid* Grid = nullptr;
		FIntPoint Cell;
		if (Station->ClaimCrop(this, Grid, Cell))
		{
			CropGrid = Grid;
			CropCell = Cell;
			SetState(EFarmhandState::GoingToHarvest);
		}
		break;
	}
	case EFarmhandState::GoingToHarvest:
	{
		// Someone else (the player) got there first, it left the plot, or it's out of reach.
		FVector GoalLocation;
		if (!IsTargetStillReady(*Station, GoalLocation) || StateTime > GiveUpTime)
		{
			ReleaseTarget();
			SetState(IsCarrying() ? EFarmhandState::Returning : EFarmhandState::Idle);
			break;
		}
		if (FlatDistanceTo(GoalLocation) <= HarvestReach)
		{
			StopWalking();
			const FVector Face = GoalLocation - GetActorLocation();
			if (!Face.IsNearlyZero()) SetActorRotation(FRotator(0.0f, Face.Rotation().Yaw, 0.0f));
			PlayHarvestAnimation();
			SetState(EFarmhandState::Harvesting);
		}
		else
		{
			WalkTo(GoalLocation, HarvestReach);
		}
		break;
	}
	case EFarmhandState::Harvesting:
	{
		if (StateTime < HarvestTime) break;
		HarvestTarget(*Station);
		ReleaseTarget();
		SetState(IsCarrying() ? EFarmhandState::Returning : EFarmhandState::Idle);
		break;
	}
	case EFarmhandState::Returning:
	{
		if (FlatDistanceTo(Station->GetDropOffLocation()) > DeliverReach)
		{
			WalkTo(Station->GetDropOffLocation(), DeliverReach);
			break;
		}
		StopWalking();
		SetState(TryDeliver() ? EFarmhandState::Idle : EFarmhandState::WaitingForSpace);
		LookCooldown = 0.0f;
		break;
	}
	case EFarmhandState::WaitingForSpace:
	{
		// The player emptying the storage frees room; keep trying.
		LookCooldown -= DeltaTime;
		if (LookCooldown > 0.0f) break;
		LookCooldown = LookInterval;
		if (TryDeliver()) SetState(EFarmhandState::Idle);
		break;
	}
	}
}
