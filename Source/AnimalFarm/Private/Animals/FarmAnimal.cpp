#include "Animals/FarmAnimal.h"

#include "Components/FarmMilestonesComponent.h"
#include "Animals/AnimalPen.h"
#include "Animation/AnimSequenceBase.h"
#include "Character/PlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/NeedIndicatorComponent.h"
#include "Components/ProceduralMotionComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/AnimalGrowthData.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/DataTable.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Close enough to a wander goal to stop.
	constexpr float GoalTolerance = 25.0f;
	// Give up on a goal after this long, in case something blocks the way.
	constexpr float MaxWalkTime = 8.0f;

	FBox2D Shrink(const FBox2D& Area, float Margin)
	{
		// A pen smaller than twice the margin collapses to its middle instead of turning inside out.
		const FVector2D Extent = Area.GetExtent();
		const FVector2D Inset(FMath::Min(Margin, Extent.X), FMath::Min(Margin, Extent.Y));
		return FBox2D(Area.Min + Inset, Area.Max - Inset);
	}

	FName ItemID(const UItemDataAsset* Item)
	{
		return Item ? Item->GetItemData().ItemID : NAME_None;
	}
}

FVector2D FarmAnimals::RandomPointInPen(const FBox2D& Area, float Margin, FRandomStream& Stream)
{
	const FBox2D Inner = Shrink(Area, Margin);
	return FVector2D(Stream.FRandRange(Inner.Min.X, Inner.Max.X), Stream.FRandRange(Inner.Min.Y, Inner.Max.Y));
}

FVector FarmAnimals::ClampToPen(const FVector& Location, const FBox2D& Area, float Margin)
{
	const FBox2D Inner = Shrink(Area, Margin);
	return FVector(FMath::Clamp(Location.X, Inner.Min.X, Inner.Max.X), FMath::Clamp(Location.Y, Inner.Min.Y, Inner.Max.Y),
		Location.Z);
}

AFarmAnimal::AFarmAnimal()
{
	PrimaryActorTick.bCanEverTick = true;

	// Animals walk by themselves, without an AI controller or a nav mesh.
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
	bUseControllerRotationYaw = false;

	GetCapsuleComponent()->InitCapsuleSize(40.0f, 45.0f);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0f, 240.0f, 0.0f);
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->bRunPhysicsWithNoController = true;

	NeedIndicator = CreateDefaultSubobject<UNeedIndicatorComponent>(TEXT("NeedIndicator"));
	Motion = CreateDefaultSubobject<UProceduralMotionComponent>(TEXT("Motion"));
	NeedIndicator->SetupAttachment(GetCapsuleComponent());
	NeedIndicator->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	NeedIndicator->bTracksWater = false;
	NeedIndicator->bTracksFood = true;

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(GetCapsuleComponent());
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderBody->SetGenerateOverlapEvents(false);
	PlaceholderBody->CanCharacterStepUpOn = ECB_No;
	PlaceholderBody->SetRelativeScale3D(FVector(0.8f, 0.5f, 0.6f));
	static ConstructorHelpers::FObjectFinder<UDataTable> DefaultGrowth(TEXT("/Game/_Main/Data/DT_AnimalGrowth.DT_AnimalGrowth"));
	if (DefaultGrowth.Succeeded()) GrowthTable = DefaultGrowth.Object;
	static ConstructorHelpers::FObjectFinder<UItemCatalog> DefaultCatalog(TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (DefaultCatalog.Succeeded()) Catalog = DefaultCatalog.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (BodyMesh.Succeeded()) PlaceholderBody->SetStaticMesh(BodyMesh.Object);
}

void AFarmAnimal::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	// Spread the first walks out so a pen of animals does not set off at once.
	IdleLeft = Stream().FRandRange(0.0f, IdleTime.Y);
	ApplyStageLook();
	RefreshNeeds();
	// An animal placed in the level joins the pen it starts in.
	if (!Pen.IsValid())
	{
		if (AAnimalPen* StartPen = AAnimalPen::FindPenAt(GetWorld(), GetActorLocation())) StartPen->AddAnimal(this);
	}
}

void AFarmAnimal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	TickWander(DeltaTime);
	UpdateAnimation(GetVelocity().Size2D());
}

void AFarmAnimal::UpdateAnimation(float Speed)
{
	USkeletalMeshComponent* Body = GetMesh();
	if (!Body || !Body->GetSkeletalMeshAsset()) return;
	UAnimSequenceBase* Wanted = Speed > 5.0f && MoveAnimation ? MoveAnimation.Get() : IdleAnimation.Get();
	if (!Wanted || Wanted == CurrentAnimation) return;
	CurrentAnimation = Wanted;
	Body->PlayAnimation(Wanted, true);
}

void AFarmAnimal::SetStage(EAnimalStage NewStage)
{
	const bool bChanged = Stage != NewStage;
	Stage = NewStage;
	ApplyStageLook();
	if (bChanged) OnStageChanged.Broadcast(this, Stage);
}

bool AFarmAnimal::CanEat(const UItemDataAsset* Food) const
{
	if (!Food) return false;
	if (AcceptedFood.IsEmpty()) return Food->GetItemData().ItemType == EItemType::Crop;
	const FName FoodID = ItemID(Food);
	for (const UItemDataAsset* Accepted : AcceptedFood)
	{
		if (Accepted == Food || (FoodID != NAME_None && ItemID(Accepted) == FoodID)) return true;
	}
	return false;
}

bool AFarmAnimal::Feed(UItemDataAsset* Food)
{
	if (bFedToday || !CanEat(Food)) return false;
	bFedToday = true;
	RefreshNeeds();
	OnFed.Broadcast(this, Food);
	return true;
}

void AFarmAnimal::AdvanceDay()
{
	// Growth only moves on a fed day (#36); a hungry day neither counts nor sets it back.
	if (bFedToday)
	{
		++DaysFed;
		if (Stage == EAnimalStage::Baby)
		{
			if (DaysFed >= GetMealsToGrow()) SetStage(EAnimalStage::Adult);
			else ApplyStageLook();
		}
		else if (!bProductReady && ++MealsTowardProduct >= GetMealsPerProduct())
		{
			// An uncollected product doesn't stack: the count waits until it's collected.
			bProductReady = true;
			MealsTowardProduct = 0;
		}
	}
	bFedToday = false;
	RefreshNeeds();
}

FName AFarmAnimal::GetGrowthRowName() const
{
	if (!GrowthRow.IsNone()) return GrowthRow;
	FString Kind = GetClass()->GetName();
	Kind.RemoveFromEnd(TEXT("_C"));
	Kind.RemoveFromStart(TEXT("BP_"));
	return FName(*Kind);
}

const FAnimalGrowthRow* AFarmAnimal::FindGrowth() const
{
	if (!GrowthTable) return nullptr;
	return GrowthTable->FindRow<FAnimalGrowthRow>(GetGrowthRowName(), TEXT("AFarmAnimal::FindGrowth"), false);
}

int32 AFarmAnimal::GetMealsToGrow() const
{
	const FAnimalGrowthRow* Row = FindGrowth();
	return FMath::Max(Row ? Row->MealsToGrow : DaysToGrow, 1);
}

float AFarmAnimal::GetBabyScaleForGrowth() const
{
	const FAnimalGrowthRow* Row = FindGrowth();
	return FMath::Clamp(Row ? Row->BabyScale : BabyScale, 0.1f, 1.0f);
}

int32 AFarmAnimal::GetMealsPerProduct() const
{
	const FAnimalGrowthRow* Row = FindGrowth();
	return FMath::Max(Row ? Row->MealsPerProduct : 1, 1);
}

float AFarmAnimal::GetGrowthProgress() const
{
	if (Stage == EAnimalStage::Adult) return 1.0f;
	return FMath::Clamp(static_cast<float>(DaysFed) / GetMealsToGrow(), 0.0f, 1.0f);
}

bool AFarmAnimal::CollectProduct(UInventoryComponent* Inventory)
{
	if (!Inventory || !HasProductReady()) return false;
	if (!Inventory->AddItem(ProductItem)) return false;
	bProductReady = false;
	RefreshNeeds();
	UFarmMilestonesComponent::Report(this, EFarmStat::AnimalProducts);
	return true;
}

UItemDataAsset* AFarmAnimal::GetGrownItem() const
{
	if (GrownItem) return GrownItem;
	if (!Catalog) return nullptr;
	UItemDataAsset* Found = Catalog->FindItem(GetGrowthRowName());
	return Found && Found->GetItemData().ItemType == EItemType::GrownAnimal ? Found : nullptr;
}

FName AFarmAnimal::GetGrownItemID() const
{
	return ItemID(GetGrownItem());
}

bool AFarmAnimal::CanBeTaken() const
{
	return Stage == EAnimalStage::Adult && !HasProductReady() && GetGrownItem() != nullptr;
}

bool AFarmAnimal::TakeInto(UInventoryComponent* Inventory)
{
	if (!Inventory || !CanBeTaken()) return false;
	if (!Inventory->AddItem(GetGrownItem())) return false;
	if (AAnimalPen* MyPen = Pen.Get()) MyPen->RemoveAnimal(this);
	Destroy();
	return true;
}

void AFarmAnimal::AdvanceDayForAll(UWorld* World)
{
	if (!World) return;
	for (TActorIterator<AFarmAnimal> It(World); It; ++It)
	{
		It->AdvanceDay();
	}
}

bool AFarmAnimal::ApplyFarmTool_Implementation(EFarmToolAction Action, APlayerCharacter* User, UItemDataAsset* Item)
{
	switch (Action)
	{
	case EFarmToolAction::Feed:
		return Feed(Item);
	case EFarmToolAction::Harvest:
		return User && CollectProduct(User->InventoryComponent);
	case EFarmToolAction::PlaceAnimal:
		// The crate is meant for the pen this animal stands in.
		if (AAnimalPen* MyPen = Pen.Get())
		{
			return IFarmToolTarget::Execute_ApplyFarmTool(MyPen, Action, User, Item);
		}
		return false;
	default:
		return false;
	}
}

void AFarmAnimal::AssignPen(AAnimalPen* InPen)
{
	Pen = InPen;
	bHasGoal = false;
	if (InPen)
	{
		const FVector Location = GetActorLocation();
		const FVector Inside = FarmAnimals::ClampToPen(Location, InPen->GetArea(), InPen->FenceMargin);
		if (!Inside.Equals(Location, 0.1f)) SetActorLocation(Inside);
	}
}

void AFarmAnimal::TickWander(float DeltaTime)
{
	AAnimalPen* MyPen = Pen.Get();
	if (!MyPen) return;
	const FBox2D Area = MyPen->GetArea();

	if (!bHasGoal)
	{
		IdleLeft -= DeltaTime;
		if (IdleLeft <= 0.0f)
		{
			const FVector2D Point = FarmAnimals::RandomPointInPen(Area, MyPen->FenceMargin, Stream());
			WanderGoal = FVector(Point, GetActorLocation().Z);
			bHasGoal = true;
			IdleLeft = MaxWalkTime;
		}
	}
	else
	{
		const FVector ToGoal = FVector(WanderGoal.X - GetActorLocation().X, WanderGoal.Y - GetActorLocation().Y, 0.0f);
		IdleLeft -= DeltaTime;
		if (ToGoal.Size() <= GoalTolerance || IdleLeft <= 0.0f)
		{
			bHasGoal = false;
			IdleLeft = Stream().FRandRange(IdleTime.X, FMath::Max(IdleTime.X, IdleTime.Y));
		}
		else
		{
			AddMovementInput(ToGoal.GetSafeNormal());
		}
	}

	// Whatever pushed it (the player, another animal), it never ends up outside the fence.
	const FVector Location = GetActorLocation();
	const FVector Inside = FarmAnimals::ClampToPen(Location, Area, MyPen->FenceMargin);
	if (!Inside.Equals(Location, 0.1f)) SetActorLocation(Inside);
}

void AFarmAnimal::ApplyStageLook()
{
	const bool bBaby = Stage == EAnimalStage::Baby;
	// A baby grows a little with every meal, from its newborn size towards an adult's.
	SetActorScale3D(FVector(bBaby ? FMath::Lerp(GetBabyScaleForGrowth(), 1.0f, GetGrowthProgress()) : 1.0f));

	USkeletalMeshComponent* Body = GetMesh();
	if (USkeletalMesh* StageMesh = bBaby ? BabyMesh.Get() : AdultMesh.Get())
	{
		if (Body) Body->SetSkeletalMeshAsset(StageMesh);
	}
	const bool bHasMesh = Body && Body->GetSkeletalMeshAsset() != nullptr;
	if (PlaceholderBody) PlaceholderBody->SetVisibility(!bHasMesh);

	// The placeholder and a mesh with no animations of its own get the procedural motion. A
	// mesh with an animation Blueprint or animation asset animates itself.
	if (bHasMesh && IdleAnimation)
	{
		CurrentAnimation = nullptr;
		UpdateAnimation(GetVelocity().Size2D());
	}
	if (Motion)
	{
		const bool bMeshAnimates = bHasMesh && (IdleAnimation != nullptr || Body->AnimClass != nullptr
			|| (Body->GetAnimationMode() == EAnimationMode::AnimationSingleNode && Body->AnimationData.AnimToPlay != nullptr));
		Motion->SetTarget(!bHasMesh ? static_cast<USceneComponent*>(PlaceholderBody) : bMeshAnimates ? nullptr : Body);
	}
}

void AFarmAnimal::RestoreState(EAnimalStage InStage, int32 InDaysFed, bool bInFedToday, bool bInProductReady, int32 InMealsTowardProduct)
{
	DaysFed = FMath::Max(InDaysFed, 0);
	MealsTowardProduct = InStage == EAnimalStage::Adult ? FMath::Max(InMealsTowardProduct, 0) : 0;
	bFedToday = bInFedToday;
	bProductReady = bInProductReady && InStage == EAnimalStage::Adult;
	SetStage(InStage);
	RefreshNeeds();
}

void AFarmAnimal::RefreshNeeds()
{
	if (!NeedIndicator) return;
	NeedIndicator->SetNeedsFood(!bFedToday);
	NeedIndicator->SetProductReady(HasProductReady(), ProductItem ? ProductItem->GetItemData().DisplayName : FText::GetEmpty());
}

FRandomStream& AFarmAnimal::Stream()
{
	if (!bStreamSeeded)
	{
		WanderStream.Initialize(WanderSeed != 0 ? WanderSeed : FMath::Rand());
		bStreamSeeded = true;
	}
	return WanderStream;
}

AActor* AFarmAnimal::GetHarvestPlot_Implementation() const
{
	return Pen.Get();
}
