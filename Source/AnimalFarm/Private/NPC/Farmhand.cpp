#include "NPC/Farmhand.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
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
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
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
	// Standard License), bare-headed so farmhands read apart from them. It walks with the
	// player's locomotion Blueprint, which also has the slot the harvest animation plays on.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> FarmerMesh(TEXT("/Game/_Main/Character/Farmer/SKM_Farmer_male.SKM_Farmer_male"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> FarmerAnim(TEXT("/Game/_Main/Character/Farmer/Animations/Locomotion/ABP_Farmer"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> GrabAnim(TEXT("/Game/_Main/Character/Farmer/Animations/anim_Farmer_grab_low.anim_Farmer_grab_low"));
	if (FarmerMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(FarmerMesh.Object);
		GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -88.0f), FRotator(0.0f, -90.0f, 0.0f));
		GetMesh()->SetRelativeScale3D(FVector(0.92f));
	}
	if (FarmerAnim.Succeeded()) GetMesh()->SetAnimInstanceClass(FarmerAnim.Class);
	if (GrabAnim.Succeeded()) HarvestAnimation = GrabAnim.Object;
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
		}
		return;
	}
	AActor* Goal = Target.Get();
	if (Goal && IFarmHarvestable::Execute_IsReadyToHarvest(Goal)) IFarmHarvestable::Execute_HarvestInto(Goal, Carried);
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

void AFarmhand::WalkTo(const FVector& Location)
{
	const FVector Direction = FVector(Location.X - GetActorLocation().X, Location.Y - GetActorLocation().Y, 0.0f);
	if (!Direction.IsNearlyZero()) AddMovementInput(Direction.GetSafeNormal());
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
		if (FlatDistanceTo(Station->GetDropOffLocation()) > DeliverReach) WalkTo(Station->GetDropOffLocation());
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
			GetCharacterMovement()->StopMovementImmediately();
			const FVector Face = GoalLocation - GetActorLocation();
			if (!Face.IsNearlyZero()) SetActorRotation(FRotator(0.0f, Face.Rotation().Yaw, 0.0f));
			PlayHarvestAnimation();
			SetState(EFarmhandState::Harvesting);
		}
		else
		{
			WalkTo(GoalLocation);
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
			WalkTo(Station->GetDropOffLocation());
			break;
		}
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
